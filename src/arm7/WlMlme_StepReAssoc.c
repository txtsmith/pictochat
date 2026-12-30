// flags: -O4,s -noThumb
//
// Worker for a reassociate request (task (2,4), started by WlMlme_ReAssoc).
// State 0x60 sends the reassociation request frame and waits on the alarm
// (0x61); state 0x63 finishes and completes the request.
#include "include/os_wram_arm7.h"

typedef struct Req {
    char pad0[0x10];
    unsigned short macAdrs[3];      /* +0x10 */
    unsigned short listenInterval;  /* +0x16 */
    unsigned short timeout;         /* +0x18 */
} Req;

typedef struct Rep {
    char pad0[4];
    unsigned short resultCode;      /* +0x04 */
} Rep;

typedef struct Job {
    unsigned short state;           /* +0x404 */
    char pad2[0x18 - 0x2];
    Req *req;                       /* +0x41c */
    Rep *rep;                       /* +0x420 */
} Job;

typedef struct Base {
    char pad000[0x404];
    Job job;                        /* +0x404 */
} Base;

extern void *WlTx_BuildReassocReq(unsigned short *macAdrs);
extern void WlTx_SendMgmt(void *frame);
extern void WlWork_SetAlarm(unsigned int ms, void *handler);
extern void WlTask_CompleteRequest(void);
extern void WlTx_AbortSlot(int a);
extern void WlTx_FlushList(unsigned int queue, int unlink);
extern void FUN_0230eae8(void);

void WlMlme_StepReAssoc(void)
{
    Job *job = &(*(Base **)0x0380fff4)->job;
    void *frame;

    switch (job->state) {
    case 0x60:
        frame = WlTx_BuildReassocReq(job->req->macAdrs);
        if (frame == 0) {
            job->rep->resultCode = 8;
            job->state = 0x63;
            FUN_037c5628(2, 4);
            break;
        }
        job->state = 0x61;
        WlTx_SendMgmt(frame);
        WlWork_SetAlarm(job->req->timeout, FUN_0230eae8);
        break;
    case 0x63:
        WlTx_AbortSlot(1);
        WlTx_FlushList(1, 0);
        job->state = 0;
        WlTask_CompleteRequest();
        break;
    }
}
