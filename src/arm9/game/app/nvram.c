// flags: -O4,p
#include "include/sys_sync.h"
#include "include/nvram.h"
#include "include/nitro/os/cache.h"
#include "include/nitro/os/systemCall.h"
#include "include/nitro/pxi/fifo.h"
#include "include/nitro/os/tick.h"
#include "include/os_tick.h"

#pragma push
#pragma thumb on

extern u8 G_023be420[0x100];      // both user info copies as read
#define nvramBuf G_023be420
int Nvram_RunCommand(int cmd, u32 offset, u32 size, void *dst);

int Nvram_ReadUserInfo(UserInfo *dst)
{
    int invalid = 0;
    NvramUserInfo *copies = (NvramUserInfo *)nvramBuf;

    PXI_SetFifoRecvCallback(NVRAM_PXI_TAG, (PXIFifoCallback)Nvram_OnPxiReply);
    while (Nvram_RunCommand(1, SYSSYNC_SHARED->nvramUserInfoOffset, sizeof(NvramUserInfo), &copies[0]) == 0)
        ;
    while (Nvram_RunCommand(1, SYSSYNC_SHARED->nvramUserInfoOffset + 0x100, sizeof(NvramUserInfo), &copies[1]) == 0)
        ;
    DC_InvalidateRange(copies, sizeof(NvramUserInfo) * 2);
    if (Nvram_SelectUserInfoCopy(copies)) {
        invalid = 1;
        nvramState.nextCount = 1;
    } else {
        NvramUserInfo *copy = &copies[nvramUserInfoIndex];
        nvramState.nextCount = (u8)((copy->saveCount + 1) & 0x7f);
        if (dst != NULL)
            SVC_CpuSet(copy, dst, sizeof(UserInfo) / 2);
    }
    return invalid;
}
#pragma pop

#pragma push
#pragma thumb on

int Nvram_CheckUserInfoFields(const UserInfo *info)
{
    if (info->flags.languageSet && info->flags.language >= 6)
        return 0;
    if (info->flags.birthdaySet && (info->birthMonth > 12 || info->birthDay > 31))
        return 0;
    if (info->flags.nicknameSet && info->nicknameLength > 10)
        return 0;
    if (info->commentLength > 26)
        return 0;
    if (info->alarmHour > 23 || info->alarmMinute > 59)
        return 0;
    return 1;
}
#pragma pop

#pragma push
#pragma thumb on

// Checks both NVRAM copies and selects the one to use. Returns 1 when
// neither copy is usable.
int Nvram_SelectUserInfoCopy(NvramUserInfo *copies)
{
    u16 valid = 0;
    u16 i;

    for (i = 0; i < 2; i++) {
        NvramUserInfo *copy = &copies[i];
        u16 crc = SVC_GetCRC16(0xffff, copy, sizeof(UserInfo));
        if (crc == copy->crc && copy->saveCount < 0x80 && copy->info.version == 5 &&
            Nvram_CheckUserInfoFields(&copy->info))
            valid |= 1 << i;
    }
    if (valid == 3) {
        if ((u8)((copies[0].saveCount + 1) & 0x7f) == copies[1].saveCount)
            nvramUserInfoIndex = 1;
        else
            nvramUserInfoIndex = 0;
    } else if (valid != 0) {
        for (nvramUserInfoIndex = 0; nvramUserInfoIndex < 2; nvramUserInfoIndex++) {
            if ((1 << nvramUserInfoIndex) & valid)
                break;
        }
    } else {
        return 1;
    }
    return 0;
}
#pragma pop

#pragma push
#pragma opt_loop_invariants off
#pragma opt_propagation off
#pragma opt_dead_assignments off
#pragma thumb on
#pragma always_inline on

extern u8 G_023be4a0;               // the flash chip's status byte, as the ARM7 reads it back

#define NVRAM_STATUS_BUSY       0x01
#define NVRAM_STATUS_WRITABLE   0x02
#define NVRAM_STATUS_ERROR      0x20
#define NVRAM_WRITE_TIMEOUT_MS  4000

typedef enum {
    NVRAM_READ = 1,
    NVRAM_WRITE_ENABLE,
    NVRAM_WRITE,
    NVRAM_CHECK_WRITABLE,
    NVRAM_WAIT_WRITE,
    NVRAM_RESET
} NvramCommand;

#define SEND(word)                                                  \
    if (PXI_SendWordByFifo(NVRAM_PXI_TAG, (word), 0) < 0) {         \
        return FALSE;                                               \
    }

static inline BOOL SendRead(u32 offset, u32 size, void *dst)
{
    SEND(0x2002300 | (u8)(offset >> 16));
    SEND(0x10000 | (u16)offset);
    SEND(0x20000 | size >> 16);
    SEND(0x30000 | (u16)size);
    SEND(0x40000 | (u32)dst >> 16);
    SEND(0x1050000 | (u16)(u32)dst);
    return TRUE;
}

static inline BOOL SendWrite(u32 offset, u32 size, const void *src)
{
    SEND(0x2002500 | (u8)(offset >> 16));
    SEND(0x10000 | (u16)offset);
    SEND(0x20000 | size);
    SEND(0x30000 | (u32)src >> 16);
    SEND(0x1040000 | (u16)(u32)src);
    return TRUE;
}

static inline BOOL SendReadStatus(u8 *dst)
{
    SEND(0x2002200 | (u32)dst >> 24);
    SEND(0x10000 | (u16)((u32)dst >> 8));
    SEND(0x1020000 | (((u32)dst << 8) & 0xff00));
    return TRUE;
}

typedef enum { SEND_NG, SEND_OK } SendResult;

static inline SendResult SendShort(u32 word)
{
    if (PXI_SendWordByFifo(NVRAM_PXI_TAG, word, 0) < 0) {
        return SEND_NG;
    }
    return SEND_OK;
}

// OS_TicksToMilliSeconds; the 64 has to stay a variable for the multiply to be a call.
static inline u64 TicksToMilliSeconds(u64 ticks)
{
    u64 divider = 64;

    return ticks * divider / 33514;
}

// Sends a command and works through what it leads to: a write turns into write enable, check, write, wait.
// Returns TRUE when it all went through.
int Nvram_RunCommand(int cmd, u32 offset, u32 size, void *dst)
{
    BOOL sent;
    OSTick start;

    sent = FALSE;
    while (TRUE) {
        if (!sent) {
            nvramState.done = FALSE;
            switch (cmd) {
            case NVRAM_READ:
                sent = SendRead(offset, size, dst);
                break;
            case NVRAM_WRITE_ENABLE:
                sent = SendShort(0x3002000);
                break;
            case NVRAM_WRITE:
                sent = SendWrite(offset, size, dst);
                start = OS_GetTick();
                break;
            case NVRAM_CHECK_WRITABLE:
            case NVRAM_WAIT_WRITE:
                sent = SendReadStatus(&G_023be4a0);
                break;
            case NVRAM_RESET:
                sent = SendShort(0x3002d00);
                break;
            }

        } else {
            if (nvramState.done == TRUE) {
                sent = FALSE;
                if (nvramState.result != 0) {
                    break;
                }
                switch (cmd) {
                case NVRAM_READ:
                    return TRUE;
                case NVRAM_WRITE_ENABLE:
                    cmd = NVRAM_CHECK_WRITABLE;
                    break;
                case NVRAM_WRITE:
                    cmd = NVRAM_WAIT_WRITE;
                    break;
                case NVRAM_CHECK_WRITABLE:
                case NVRAM_WAIT_WRITE:
                    DC_InvalidateRange(&G_023be4a0, 1);
                    if (cmd == NVRAM_CHECK_WRITABLE) {
                        if (G_023be4a0 & NVRAM_STATUS_WRITABLE) {
                            cmd = NVRAM_WRITE;
                        } else {
                            return FALSE;
                        }
                    } else {
                        if (!(G_023be4a0 & NVRAM_STATUS_BUSY)) {
                            return TRUE;
                        }
                        if ((G_023be4a0 & NVRAM_STATUS_ERROR) || TicksToMilliSeconds(OS_GetTick() - start) > NVRAM_WRITE_TIMEOUT_MS) {
                            cmd = NVRAM_RESET;
                        } else {
                            SVC_WaitByLoop(0x4000);
                        }
                    }
                    break;
                case NVRAM_RESET:
                    return FALSE;
                }
            }
        }
    }
    return sent;
}
#pragma pop

#pragma push
#pragma thumb on

// PXI tag 4 callback: records the reply and wakes the command loop. It hands the
// result back in r0 although PXIFifoCallback returns nothing (the bytes reload it),
// so Nvram_ReadUserInfo registers it through a cast.
u16 Nvram_OnPxiReply(int tag, u32 data, BOOL err)
{
    nvramState.result = (u8)data;
    nvramState.done = TRUE;
    if (err)
        nvramState.result = 0xff;
    return nvramState.result;
}
#pragma pop
