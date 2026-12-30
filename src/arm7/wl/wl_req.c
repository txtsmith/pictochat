// flags: -O4,s -noThumb
#include "include/wm_sp_arm7.h"
#include "include/wl_request_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/os_message.h"
#include "include/os_thread.h"

// What the caller fills in for the WL driver; the queues and the rest go in here.
typedef struct WlInitParam {
    void *unk_00;
    void *unk_04;
    u32 unk_08;
    u32 priority;                   // 0x0c
    OSMessageQueue *requestQ;       // 0x10
    OSMessageQueue *indicationQ;    // 0x14
    u32 unk_18;
    u32 unk_1c;
    u32 unk_20;
    u32 arenaId;                    // 0x24
    void *heapHandle;               // 0x28
} WlInitParam;

typedef struct WMSPInitParam {
    u32 unk_00;
    u32 indicatePriority;           // 0x04
    u32 indicateMpPriority;         // 0x08: while MP runs
    u32 requestPriority;            // 0x0c
    u32 requestMpPriority;          // 0x10
    u32 wlPriority;                 // 0x14
    u32 wlMpPriority;               // 0x18
} WMSPInitParam;

extern void FUN_037c9e68(OSMessageQueue *mq, void *msgArray, s32 count);   // OS_InitMessageQueue
extern BOOL FUN_037cafb8(void);
extern void FUN_037caf6c(void);
extern void FUN_037ca1dc(void);
extern void FUN_037cb668(int tag, void *callback);                         // PXI_SetFifoRecvCallback
extern void WlWork_Init(WlInitParam *param);
extern OSThread G_03807134, G_03807090;
extern u8 G_02319604[], G_02319204[];
extern void FUN_02301b60(void), FUN_02302fac(void), FUN_0230150c(void);

void WM_sp_init(WlInitParam *wl, WMSPInitParam *param)
{
    int i;

    *(u32 *)((u8 *)&wmspW + 0x1540) = param->unk_00;
    wmspW.arenaId = wl->arenaId;
    wmspW.heapHandle = (OSHeapHandle)wl->heapHandle;
    wmspW.wm7buf = NULL;
    wmspW.status = NULL;
    FUN_037c9e68(&wmspW.wlRequestQ, wmspW.unk_0020, 2);
    FUN_037c9e68(&wmspW.wlIndicationQ, wmspW.unk_0048, 4);
    FUN_037c9e68(&wmspW.wlConfirmQ, wmspW.unk_0078, 4);
    FUN_037c9e68(&wmspW.requestQ, wmspW.unk_00a8, 32);
    wl->requestQ = &wmspW.wlRequestQ;
    wl->indicationQ = &wmspW.wlIndicationQ;
    wmspW.mpPriority[0] = param->indicateMpPriority;
    wmspW.mpPriority[1] = param->wlMpPriority;
    wmspW.mpPriority[2] = param->requestMpPriority;
    wmspW.normalPriority[0] = param->indicatePriority;
    wmspW.normalPriority[1] = param->wlPriority;
    wmspW.normalPriority[2] = param->requestPriority;
    FUN_037ca02c((OSMutex *)G_02319604);
    FUN_037c9818(&G_03807134, FUN_02301b60, 0, (int)G_02319604, 0x400, param->indicatePriority);
    FUN_037c9b30(&G_03807134);
    FUN_037c9818(&G_03807090, FUN_02302fac, 0, (int)G_02319204, 0x1000, param->requestPriority);
    FUN_037c9b30(&G_03807090);
    for (i = 0; i < 32; i++) {
        wmspW.rssiHistory[i] = 0;
    }
    wmspW.rssiIndex = 0;
    if (!FUN_037cafb8()) {
        FUN_037caf6c();
    }
    FUN_037ca1dc();
    FUN_037cb668(10, FUN_0230150c);
    wl->unk_18 = 2;
    wl->priority = param->wlPriority;
    WlWork_Init(wl);
}

extern void FUN_022ce250(void);

// Hands a request block to the WL driver thread (wmspW.wlRequestQ) and waits
// for it to come back on wmspW.wlConfirmQ with the confirm appended. A
// confirm result of 0xe is fatal: the ARM9 gets (0x80, 0x13, 0x18) and the
// ARM7 stops.
WlRequest *WlReq_Send(WlRequest *req)
{
    WlRequest *p;

    FUN_037c9e90(&wmspW.wlRequestQ, req, 1);
    FUN_037c9f1c(&wmspW.wlConfirmQ, &p, 1);

    if (WL_REQ_CONFIRM(p)->resultCode == 0xe) {
        u16 *m = FUN_037d14bc();
        m[0] = 0x80;
        m[1] = 0x13;
        m[2] = 0x18;
        FUN_037d1464(m);
        FUN_022ce250();
        FUN_037cb674();
    }

    return p;
}

// Posts a request to the WM request queue when the caller's status word is
// clear, and if the post fails while the ARM9 buffer is set up, sends the
// ARM9 a reply (id = the request's api id, length 8) instead.
void WMSP_PxiCallback(void *unused, u16 *msg, int status)
{
    u16 *ind;

    if (status == 0) {
        if (FUN_037c9e90(&wmspW.requestQ, msg, 0) == 0) {
            if (wmspW.wm7buf != NULL) {
                ind = FUN_037d14bc();
                ind[0] = msg[0];
                ind[1] = 8;
                ind[2] = 0;
                ind[3] = 0;
                FUN_037d1464(ind);
            }
        }
    }
}
