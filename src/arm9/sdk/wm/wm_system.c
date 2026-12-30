// flags: -O4,p
#include "include/wm_system.h"
#include "include/nitro/wm/wm.h"
#include "include/nitro/mi/dma.h"
#include "include/nitro/os/cache.h"
#include "include/nitro/os/interrupt.h"
#include "include/nitro/os/message.h"
#include "include/nitro/pxi/fifo.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/system.h"
#include "include/wm_work.h"

#pragma push
#pragma thumb on

int WM_Init(void *sysBuf, u16 dmaNo)
{
    int result = WMi_InitCore(sysBuf, dmaNo, 0xf00);

    if (result == WM_ERRCODE_SUCCESS) {
        G_023bd8a0.wm9buf->scanOnlyFlag = FALSE;
    }
    return result;
}
#pragma pop

#pragma push
#pragma thumb on
/* The loops below keep their per-pass index arithmetic and entry jump in the ROM. */
#pragma opt_strength_reduction off
#pragma opt_rotateloops off
#pragma opt_common_subs off

#define WM_SYSTEM_PORT_COUNT    16
#define WM_ARM7_CMD_BUF_COUNT   10

extern OSMessage G_023bd8d8[WM_ARM7_CMD_BUF_COUNT];   /* message slots for the free-buffer queue */
extern u16 G_023bd960[WM_ARM7_CMD_BUF_COUNT][WM_APIFIFO_BUF_SIZE / 2];

int WMi_InitCore(void *sysBuf, u16 dmaNo, u32 bufSize)
{
    u32 saved = OS_DisableInterrupts();
    int i;
    int port;

    if (G_023bd8a0.initialized) {
        OS_RestoreInterrupts(saved);
        return WM_ERRCODE_ILLEGAL_STATE;
    }
    if (sysBuf == NULL) {
        OS_RestoreInterrupts(saved);
        return WM_ERRCODE_INVALID_PARAM;
    }
    if (dmaNo > 3) {
        OS_RestoreInterrupts(saved);
        return WM_ERRCODE_INVALID_PARAM;
    }
    if ((u32)sysBuf & 0x1f) {
        OS_RestoreInterrupts(saved);
        return WM_ERRCODE_INVALID_PARAM;
    }

    PXI_Init();
    if (!PXI_IsCallbackReady(PXI_FIFO_TAG_WM, 1)) {
        OS_RestoreInterrupts(saved);
        return WM_ERRCODE_WM_DISABLE;
    }

    DC_InvalidateRange(sysBuf, bufSize);
    MIi_DmaFill32(dmaNo, sysBuf, 0, bufSize, 1);

    G_023bd8a0.wm9buf = (WMArm9Buf *)sysBuf;
    ((WMArm9Buf *)sysBuf)->WM7 = (u8 *)sysBuf + 0x200;
    G_023bd8a0.wm9buf->status = (WMStatus *)((u8 *)G_023bd8a0.wm9buf->WM7 + 0x300);
    G_023bd8a0.wm9buf->fifo9to7 = (u8 *)G_023bd8a0.wm9buf->status + 0x800;
    G_023bd8a0.wm9buf->fifo7to9 = (u8 *)G_023bd8a0.wm9buf->fifo9to7 + WM_APIFIFO_BUF_SIZE;
    WmClearFifoRecvFlag();

    G_023bd8a0.wm9buf->dmaNo = dmaNo;
    G_023bd8a0.wm9buf->connectedAidBitmap = 0;
    G_023bd8a0.wm9buf->myAid = 0;
    for (port = 0; port < WM_SYSTEM_PORT_COUNT; port++) {
        G_023bd8a0.wm9buf->portCallbackTable[port] = NULL;
        G_023bd8a0.wm9buf->portCallbackArgument[port] = NULL;
    }

    OS_InitMessageQueue(&G_023bd8b8, G_023bd8d8, WM_ARM7_CMD_BUF_COUNT);
    for (i = 0; i < WM_ARM7_CMD_BUF_COUNT; i++) {
        G_023bd960[i][0] = 0x8000;
        DC_StoreRange(G_023bd960[i], 2);
        OS_SendMessage(&G_023bd8b8, G_023bd960[i], OS_MESSAGE_BLOCK);
    }

    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_WM, WmReceiveFifo);
    G_023bd8a0.initialized = TRUE;
    OS_RestoreInterrupts(saved);
    return WM_ERRCODE_SUCCESS;
}
#pragma pop

#pragma push
#pragma thumb on

int WM_Finish(void)
{
    u32 saved = OS_DisableInterrupts();
    int result;

    if (WMi_CheckInitialized() != WM_ERRCODE_SUCCESS) {
        OS_RestoreInterrupts(saved);
        return WM_ERRCODE_ILLEGAL_STATE;
    }
    /* The SDK's WM_CHECK_RESULT returns here without restoring interrupts. */
    result = WMi_CheckStateEx(1, WM_STATE_READY);
    if (result != WM_ERRCODE_SUCCESS) {
        return result;
    }
    WmClearFifoRecvFlag();
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_WM, NULL);
    G_023bd8a0.wm9buf = NULL;
    G_023bd8a0.initialized = 0;
    OS_RestoreInterrupts(saved);
    return WM_ERRCODE_SUCCESS;
}
#pragma pop

void WMi_SetCallbackTable(int apiId, WMCallbackFunc callback)
{
    G_023bd8a0.wm9buf->callbackTable[apiId] = callback;
}

#pragma push
#pragma thumb on

#define WM_BUF_BUSY        0x8000

u16 *WmGetCommandBuffer4Arm7(void)
{
    u16 *buffer;

    if (!OS_ReceiveMessage(&G_023bd8b8, (OSMessage *)&buffer, OS_MESSAGE_NOBLOCK)) {
        return NULL;
    }
    DC_InvalidateRange(buffer, 2);
    if ((*buffer & WM_BUF_BUSY) == 0) {
        OS_JamMessage(&G_023bd8b8, buffer, OS_MESSAGE_BLOCK);
        return NULL;
    }
    return buffer;
}
#pragma pop

#pragma push
#pragma thumb on

int WMi_SendCommand(int command, u16 paramNum, ...)
{
    va_list args;
    s32 i;
    int result;
    u16 *buffer;

    buffer = WmGetCommandBuffer4Arm7();
    if (buffer == NULL) {
        return WM_ERRCODE_FIFO_ERROR;
    }
    buffer[0] = command;
    va_start(args, paramNum);
    for (i = 0; i < paramNum; i++) {
        ((u32 *)buffer)[i + 1] = va_arg(args, u32);
    }
    va_end(args);
    DC_StoreRange(buffer, WM_APIFIFO_BUF_SIZE);
    result = PXI_SendWordByFifo(PXI_FIFO_TAG_WM, (u32)buffer, FALSE);
    OS_SendMessage(&G_023bd8b8, buffer, OS_MESSAGE_BLOCK);
    if (result < 0) {
        return WM_ERRCODE_FIFO_ERROR;
    }
    return WM_ERRCODE_OPERATING;
}
#pragma pop

#pragma push
#pragma thumb on

int WMi_SendCommandDirect(const void *data, u32 length)
{
    u16 *buffer;
    int result;

    buffer = WmGetCommandBuffer4Arm7();
    if (buffer == NULL) {
        return WM_ERRCODE_FIFO_ERROR;
    }
    MI_CpuCopy8(data, buffer, length);
    DC_StoreRange(buffer, length);
    result = PXI_SendWordByFifo(PXI_FIFO_TAG_WM, (u32)buffer, FALSE);
    OS_SendMessage(&G_023bd8b8, buffer, OS_MESSAGE_BLOCK);
    if (result < 0) {
        return WM_ERRCODE_FIFO_ERROR;
    }
    return WM_ERRCODE_OPERATING;
}
#pragma pop

WMArm9Buf *WMi_GetSystemWork(void)
{
    return G_023bd8a0.wm9buf;
}

int WMi_CheckInitialized(void)
{
    if (G_023bd8a0.initialized) {
        return WM_ERRCODE_SUCCESS;
    }
    return WM_ERRCODE_ILLEGAL_STATE;
}

#pragma push
#pragma thumb on

int WMi_CheckIdle(void)
{
    int result;

    result = WMi_CheckInitialized();
    if (result != WM_ERRCODE_SUCCESS) {
        return result;
    }
    DC_InvalidateRange(&G_023bd8a0.wm9buf->status->state, 2);
    if (G_023bd8a0.wm9buf->status->state <= WM_STATE_STOP) {
        return WM_ERRCODE_ILLEGAL_STATE;
    }
    return WM_ERRCODE_SUCCESS;
}
#pragma pop

#pragma push
#pragma thumb on

int WMi_CheckStateEx(s32 paramNum, ...)
{
    int result;
    u16 now;
    u32 state;
    va_list args;

    result = WMi_CheckInitialized();
    if (result != WM_ERRCODE_SUCCESS) {
        return result;
    }
    DC_InvalidateRange(&G_023bd8a0.wm9buf->status->state, 2);
    now = G_023bd8a0.wm9buf->status->state;
    result = WM_ERRCODE_ILLEGAL_STATE;
    va_start(args, paramNum);
    for (; paramNum; paramNum--) {
        state = va_arg(args, u32);
        if (state == now) {
            result = WM_ERRCODE_SUCCESS;
        }
    }
    va_end(args);
    return result;
}
#pragma pop

#pragma push
#pragma thumb on

extern WMPortRecvCallback G_023bd900;
// The static callback record, reached through whatever address is near.
extern u8 G_023bd8e0[], G_023bd914[], G_023bd920[], G_023bd924[];

#define U16_AT(base, offset) (*(u16 *)((u8 *)(base) + (offset)))
#define PTR_AT(base, offset) (*(void **)((u8 *)(base) + (offset)))

typedef struct { u16 apiid; u16 errcode; u16 wlCmdID; u16 wlResult; u16 state; u16 arg[1]; } WMAnyCallback;
typedef struct { u16 apiid; u16 errcode; u16 unk_04; u16 port; void *data; u8 unk_0c[0x10]; void *arg; u16 unk_20; u16 connectedAidBitmap; } WMPortCallback;

typedef struct {
    u16 apiid; u16 errcode; u16 wlCmdID; u16 wlResult; u16 state;
    u8 macAddress[6]; u16 aid; u16 reason; u8 ssid[24]; u16 parentSize; u16 childSize;
} WMParentIndication;

typedef struct {
    u16 apiid; u16 errcode; u16 wlCmdID; u16 wlResult; u16 state;
    u16 aid; u16 reason; u16 unk_0e; u8 macAddress[6]; u16 parentSize; u16 childSize;
} WMChildIndication;

typedef struct { u16 apiid; u16 errcode; u16 unk_04; u16 unk_06; u8 unk_08[0x14]; void (*callback)(void *); } WMSendCallback;
typedef struct { u16 apiid; u16 errcode; u16 state; u16 unk_06; void *recvBuf; } WMMPCallback;

#define RECV_BUF_SIZE(status) (*(u16 *)((u8 *)(status) + 0x72))
#define cbPort G_023bd900

//PRAG
void WmReceiveFifo(int tag, u32 data, BOOL err)
{
    WMArm9Buf *work = G_023bd8a0.wm9buf;
    WMAnyCallback *cb = (WMAnyCallback *)data;
    WMCallbackFunc callback;

    if (err) {
        return;
    }
    DC_InvalidateRange(work->fifo7to9, WM_APIFIFO_BUF_SIZE);
    if (!work->scanOnlyFlag) {
        DC_InvalidateRange(work->status, 0x800);
    }
    if (cb != work->fifo7to9) {
        DC_InvalidateRange(cb, WM_APIFIFO_BUF_SIZE);
    }
    if (cb->apiid >= 0x2c) {
        if (cb->apiid == 0x80) {
            if (cb->errcode == 0x13) {
                OSi_TerminateAfterExitHook();
            }
            if (work->callbackTable[44] != NULL) {
                work->callbackTable[44](cb);
            }
        } else if (cb->apiid == 0x82) {
            WMPortCallback *port = (WMPortCallback *)cb;

            if (work->portCallbackTable[port->port] != NULL) {
                port->arg = work->portCallbackArgument[port->port];
                port->connectedAidBitmap = work->connectedAidBitmap;
                DC_InvalidateRange(port->data, RECV_BUF_SIZE(work->status));
                work->portCallbackTable[port->port](port);
            }
        } else if (cb->apiid == 0x81) {
            WMSendCallback *send = (WMSendCallback *)cb;

            send->apiid = 0xf;
            if (send->callback != NULL) {
                send->callback(send);
            }
        }
    } else {
        if (cb->apiid == 0xe) {
            WMMPCallback *mp = (WMMPCallback *)cb;

            if ((mp->state == 11 || mp->state == 12) && mp->errcode == 0) {
                DC_InvalidateRange(mp->recvBuf, RECV_BUF_SIZE(work->status));
            }
        }
        if (((cb->apiid == 4 || cb->apiid == 2) && cb->errcode == 0) || ((cb->apiid == 3 || cb->apiid == 0) && cb->errcode != 0)) {
            WMi_UnregisterExitCallback();
        }
        if (cb->apiid == 2 && cb->errcode == 0) {
            callback = work->callbackTable[cb->apiid];
            WM_Finish();
            if (callback != NULL) {
                callback(cb);
            }
            return;
        }
        if (work->callbackTable[cb->apiid] != NULL) {
            work->callbackTable[cb->apiid](cb);
            if (!G_023bd8a0.initialized) {
                return;
            }
        }
        if (cb->apiid == 8 || cb->apiid == 0xc) {
            u16 state;
            u16 aid;
            u16 myAid;
            u16 reason;
            u8 *macAddress;
            u8 *ssid;
            u16 parentSize;
            u16 childSize;
            u16 port;

            if (cb->apiid == 8) {
                WMParentIndication *p = (WMParentIndication *)cb;

                state = p->state;
                aid = p->aid;
                myAid = 0;
                macAddress = p->macAddress;
                ssid = p->ssid;
                reason = p->reason;
                parentSize = p->parentSize;
                childSize = p->childSize;
            } else if (cb->apiid == 0xc) {
                WMChildIndication *c = (WMChildIndication *)cb;

                state = c->state;
                aid = 0;
                myAid = c->aid;
                macAddress = c->macAddress;
                ssid = NULL;
                reason = c->reason;
                parentSize = c->parentSize;
                childSize = c->childSize;
            }
            if (state == 7 || state == 9 || state == 26) {
                if (state == 7) {
                    work->connectedAidBitmap |= 1 << aid;
                } else {
                    work->connectedAidBitmap &= ~(1 << aid);
                }
                work->myAid = myAid;
                MI_CpuFill8(&cbPort, 0, 0x44);
                U16_AT(G_023bd8e0, 0x20) = 0x82;
                U16_AT(G_023bd8e0, 0x22) = 0;
                U16_AT(G_023bd8e0, 0x24) = state;
                PTR_AT(&G_023bd8a0, 0x68) = NULL;
                PTR_AT(&G_023bd8a0, 0x6c) = NULL;
                U16_AT(G_023bd8e0, 0x30) = 0;
                U16_AT(G_023bd8e0, 0x32) = aid;
                U16_AT(G_023bd920, 0) = myAid;
                U16_AT(G_023bd920, 2) = work->connectedAidBitmap;
                U16_AT(G_023bd8e0, 0x3a) = 0xffff;
                U16_AT(G_023bd920, 0x1c) = reason;
                MI_CpuCopy8(macAddress, G_023bd914, 6);
                if (ssid != NULL) {
                    MIi_CpuCopy16(ssid, G_023bd924, 24);
                } else {
                    MIi_CpuClear16(0, G_023bd924, 24);
                }
                U16_AT(G_023bd920, 0x20) = myAid == 0 ? parentSize : childSize;
                U16_AT(G_023bd920, 0x22) = myAid == 0 ? childSize : parentSize;
                for (port = 0; port < 16; port++) {
                    U16_AT(G_023bd8e0, 0x26) = port;
                    if (work->portCallbackTable[port] != NULL) {
                        PTR_AT(&G_023bd8a0, 0x7c) = work->portCallbackArgument[port];
                        work->portCallbackTable[port](&cbPort);
                    }
                }
            }
        }
    }
    DC_InvalidateRange(work->fifo7to9, WM_APIFIFO_BUF_SIZE);
    WmClearFifoRecvFlag();
    if (cb != work->fifo7to9) {
        cb->apiid |= 0x8000;
        DC_StoreRange(cb, WM_APIFIFO_BUF_SIZE);
    }
}
#pragma pop

#pragma push
// Clears bit 0 of the halfword at 0x02ffff96 if it is set. The register is read
// once and the loaded value reused for the write-back, not re-read.

#pragma thumb on
void WmClearFifoRecvFlag(void)
{
    unsigned short v = *(volatile unsigned short *)0x02ffff96;
    if (v & 1) *(volatile unsigned short *)0x02ffff96 = v & ~1;
}
#pragma pop

#pragma push
#pragma thumb on

u16 WM_GetAID(void)
{
    u32 saved = OS_DisableInterrupts();
    u16 value;

    if (G_023bd8a0.wm9buf != NULL) {
        value = G_023bd8a0.wm9buf->myAid;
    } else {
        value = 0;
    }
    OS_RestoreInterrupts(saved);
    return value;
}
#pragma pop

#pragma push
#pragma thumb on

u16 WM_GetConnectedAIDs(void)
{
    u32 saved = OS_DisableInterrupts();
    u32 value;

    if (G_023bd8a0.wm9buf != NULL) {
        value = G_023bd8a0.wm9buf->connectedAidBitmap;
    } else {
        value = 0;
    }
    OS_RestoreInterrupts(saved);
    return value;
}
#pragma pop
