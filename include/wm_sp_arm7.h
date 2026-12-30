// File-local data of the ARM7 wireless manager (NitroSDK wm_sp), by address.
#ifndef WM_SP_ARM7_H
#define WM_SP_ARM7_H

#include "include/nitro/wm/wm_sp.h"
#include "include/os_valarm.h"
#include "include/os_wram_arm7.h"

#ifdef __cplusplus
extern "C" {
#endif

extern WMSPWork G_023180dc;
#define wmspW G_023180dc

// The V-alarm WMSP_SetVAlarm arms for the MP exchanges.
extern OSVAlarm G_03807230;
#define wmspVAlarm G_03807230

// HW_WM_RSSI_POOL: a halfword in the shared main-memory area (0x027fff98,
// reached through its 0x02ffff98 mirror) that every RSSI sample is folded
// into; the ARM9 uses it as a random seed.
#define WM_RSSI_POOL (*(u16 *)0x02ffff98)

// wm_sp helpers that still go by address.
void WMSP_SetThreadPriorityLow(void);            // restores the normal thread priorities
void WMSP_SetThreadPriorityHigh(void);            // raises the thread priorities for MP
WMRequestSlot *WMSP_GetInternalRequestBuf(void);  // takes a free request slot, NULL if none
void WMSP_ResetSizeVars(void);            // clears the MP packet sizes
void WMSP_FreeIndication(void *msg);       // frees a WL message to wmspW's heap
void WMSP_RequestResumeMP(void);            // queues request 0x2d (resume MP for mp_prevPollBitmap); reports 0x16 to the ARM9 if it cannot
void WMSP_InitAlarm(void);            // creates the two wm_sp alarms

// The RSSI history in wmspW.
void WlRssi_Push(u32 rssi);
void WlRssi_Fill(u8 rssi);
int WlRssi_GetAverage(void);
u32 WlRssi_ToLinkLevel(u32 rssi);
void FUN_022d0f8c(int arg);
void WMSP_SendMaKeyData(void);
void WMSP_SendMaMP(u16 pollBitmap);  // sends the parent's multi-poll frame

#ifdef __cplusplus
}
#endif

#endif // WM_SP_ARM7_H
