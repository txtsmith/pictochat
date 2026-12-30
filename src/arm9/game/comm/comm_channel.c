// flags: -O4,p
#include "include/comm_channel.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/alarm.h"
#include "include/nitro/os/cache.h"
#include "include/nitro/os/interrupt.h"
#include "include/comm_state.h"
#include "include/wm_work.h"

void CommChannel_Init(CommChannel *channel, int id, int capacity)
{
    u32 size;
    int i;

    channel->id = id;
    channel->hostCount = 0;
    channel->capacity = capacity;
    channel->onHostExpired = NULL;
    if (CommAlloc_023bd5fc != NULL) {
        size = capacity * sizeof(CommHost);
        channel->hosts = (CommHost *)CommAlloc_023bd5fc(size, 0x20);
        channel->alarms = CommAlloc_023bd5fc(capacity * sizeof(OSAlarm), 0x20);
        MIi_CpuClearFast(0, channel->hosts, size);
        DC_StoreRange(channel->hosts, size);
        for (i = 0; i < capacity; i++) {
            OS_CreateAlarm(&channel->alarms[i]);
        }
    }
}

void CommChannel_Release(CommChannel *channel)
{
    channel->hostCount = 0;
    channel->capacity = 0;
    OS_CancelAlarms(channel->id + COMM_ALARM_TAG_BASE);
    if (CommFree_023bd5ec != NULL) {
        CommFree_023bd5ec(channel->hosts);
        CommFree_023bd5ec(channel->alarms);
    }
}

#pragma push
#pragma thumb on

#define MacFromBytes(dst, src) \
    do { \
        (dst).half[0] = ((src)[0] << 8) | (src)[1]; \
        (dst).half[1] = ((src)[2] << 8) | (src)[3]; \
        (dst).half[2] = ((src)[4] << 8) | (src)[5]; \
    } while (0)

#define HOST_SAMPLE_COUNT 6
#define MsToTicks(ms) (((u64)(ms) * 33514) >> 6)

BOOL CommChannel_AddHost(CommChannel *channel, u16 lifetime, const u8 *macAddress, u16 tag, u16 linkLevel, void *bssDesc)
{
    volatile CommMacAddr mac;
    u8 sample;
    int i;
    int j;
    int sum;
    u8 index;
    u32 saved;
    u32 saved2;

    MacFromBytes(mac, macAddress);
    sample = linkLevel > 0xff ? 0xff : linkLevel;
    if (channel->hostCount != 0) {
        for (i = 0; i < channel->capacity; i++) {
            if (channel->hosts[i].length == COMM_HOST_SLOT_USED && mac.half[0] == channel->hosts[i].unk_2 && mac.half[1] == channel->hosts[i].orderHi && mac.half[2] == channel->hosts[i].orderLo) {
                OS_CancelAlarm(&channel->alarms[i]);
                saved = OS_DisableInterrupts();
                sum = 0;
                channel->hosts[i].tag = tag;
                index = channel->hosts[i].sampleIndex + 1;
                index %= HOST_SAMPLE_COUNT;
                channel->hosts[i].sampleIndex = index;
                channel->hosts[i].linkSamples[index] = sample;
                for (j = 0; j < HOST_SAMPLE_COUNT; j++) {
                    sum += channel->hosts[i].linkSamples[j];
                }
                channel->hosts[i].linkLevel = sum / HOST_SAMPLE_COUNT;
                MIi_CpuCopyFast(bssDesc, &channel->hosts[i].bssDesc, sizeof(WMBssDesc));
                DC_StoreRange(&channel->hosts[i].bssDesc, sizeof(WMBssDesc));
                OS_RestoreInterrupts(saved);
                OS_SetAlarm(&channel->alarms[i], MsToTicks((u32)lifetime), CommChannel_OnHostExpired, &channel->hosts[i]);
                OS_SetAlarmTag(&channel->alarms[i], channel->id + COMM_ALARM_TAG_BASE);
                return TRUE;
            }
        }
    }
    for (i = 0; i < channel->capacity; i++) {
        if (channel->hosts[i].length == 0) {
            saved2 = OS_DisableInterrupts();
            channel->hostCount++;
            channel->hosts[i].length = COMM_HOST_SLOT_USED;
            channel->hosts[i].unk_2 = mac.half[0];
            channel->hosts[i].orderHi = mac.half[1];
            channel->hosts[i].orderLo = mac.half[2];
            channel->hosts[i].tag = tag;
            channel->hosts[i].channel = channel;
            channel->hosts[i].sampleIndex = 0;
            for (j = 0; j < HOST_SAMPLE_COUNT; j++) {
                channel->hosts[i].linkSamples[j] = sample;
            }
            channel->hosts[i].linkLevel = sample;
            MIi_CpuCopyFast(bssDesc, &channel->hosts[i].bssDesc, sizeof(WMBssDesc));
            DC_StoreRange(&channel->hosts[i].bssDesc, sizeof(WMBssDesc));
            OS_RestoreInterrupts(saved2);
            OS_CancelAlarm(&channel->alarms[i]);
            OS_SetAlarm(&channel->alarms[i], MsToTicks((u32)lifetime), CommChannel_OnHostExpired, &channel->hosts[i]);
            OS_SetAlarmTag(&channel->alarms[i], channel->id + COMM_ALARM_TAG_BASE);
            if (channel->onHostExpired != NULL) {
                channel->onHostExpired(&channel->hosts[i]);
            }
            return TRUE;
        }
    }
    return FALSE;
}
#pragma pop

/* A host alarm ran out: the host stopped beaconing, so free its slot. */
void CommChannel_OnHostExpired(void *arg)
{
    CommHost *host = arg;
    CommChannel *channel = host->channel;

    if (host->length == COMM_HOST_SLOT_USED) {
        channel->hostCount--;
        host->length = 0;
        if (channel->onHostExpired != NULL) {
            channel->onHostExpired(host);
        }
    }
}

int CommChannel_GetHostCount(CommChannel *channel)
{
    return channel->hostCount;
}

/* NULL past the end; note the test lets index == capacity through. */
CommHost *CommChannel_GetHost(CommChannel *channel, u32 index)
{
    if (index > channel->capacity) {
        return NULL;
    }
    return &channel->hosts[index];
}

void CommChannel_CancelAlarms(CommChannel *channel)
{
    OS_CancelAlarms(channel->id + COMM_ALARM_TAG_BASE);
}

void CommChannel_Clear(CommChannel *channel)
{
    u32 size;

    CommChannel_CancelAlarms(channel);
    channel->hostCount = 0;
    size = channel->capacity * sizeof(CommHost);
    MIi_CpuClearFast(0, channel->hosts, size);
    DC_StoreRange(channel->hosts, channel->capacity * sizeof(CommHost));
}

#define MS_TO_TICKS(ms)      (((u64)(ms) * 0x82ea) >> 6)

void CommChannel_ArmHostAlarms(CommChannel *channel, u32 timeoutMs)
{
    int i;

    for (i = 0; i < channel->capacity; i++) {
        if (channel->hosts[i].length == COMM_HOST_SLOT_USED) {
            OS_CancelAlarm(&channel->alarms[i]);
            OS_SetAlarm(&channel->alarms[i], MS_TO_TICKS(timeoutMs), CommChannel_OnHostExpired, &channel->hosts[i]);
            OS_SetAlarmTag(&channel->alarms[i], channel->id + COMM_ALARM_TAG_BASE);
        }
    }
}
