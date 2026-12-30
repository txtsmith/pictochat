// flags: -O4,s
#include "include/wm_sp_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/wl_request_arm7.h"
#include "include/wm_work.h"

#pragma thumb off
#pragma always_inline on

extern WlConfirm *WlReq_MaKeyData(WlRequest *req, u16 length, u16 wmHeader, void *data);

static inline int MakeData(u16 *header, u32 *length, u16 child, u16 ready, u16 poll)
{
    BOOL hasBitmap;
    BOOL hasSeq;
    u32 portBitmap;
    BOOL isFirst;
    BOOL isParent;
    BOOL checkReady;
    u32 bitmap;
    u16 port;
    WMPortSendQueueData *entries;
    WMPortSendQueue *queue;
    WMPortSendQueue *sendQueue;
    u16 *link;
    u32 prev;
    u32 sending;
    WMStatus *status;
    u32 avail;
    int rest;
    u16 *buf;
    u32 total;
    u32 i;
    u32 index;
    WMPortSendQueueData *e;
    u32 n;
    status = wmspW.status;
    rest = status->mp_sendSize; buf = status->mp_sendBuf;
    if (status->mp_sendBufSize < ((status->mp_sendSize + 31) & ~31)) {
        return 1;
    }
    if (status->aid >= 16) {
        return 1;
    }
    if (status->state == WM_STATE_MP_PARENT) {
        isParent = TRUE;
    } else if (status->state == WM_STATE_MP_CHILD) {
        isParent = FALSE;
    } else {
        return 1;
    }
    *length = 0;
    total = 0;
    *header = 0;
    if (rest < 0) {
        return 1;
    }
    bitmap = ready;
    checkReady = TRUE;
    if (isParent) {
        if (status->mp_current_minPollBmpMode != 0) {
            bitmap = child;
            checkReady = FALSE;
        }
    } else {
        checkReady = FALSE;
    }
    ready &= poll;
    portBitmap = 0;
    isFirst = TRUE;
    FUN_037ca044(&status->sendQueueMutex);
    if (status->sendQueueInUse == TRUE) {
        FUN_037ca0c8(&status->sendQueueMutex);
        return 1;
    }
    status->sendQueueInUse = TRUE;
    entries = status->sendQueueData;
    for (i = 0; i < WM_PRIORITY_LEVEL && rest > 2; i++) {
        queue = &status->readyQueue[i];
        sendQueue = &status->sendQueue[i];
        index = queue->head;
        link = &queue->head;
        prev = WM_SEND_QUEUE_END;
        while (index != WM_SEND_QUEUE_END && rest > 2) {
            e = &entries[index];
            port = e->port;
            if (!(portBitmap & (1 << port))) {
                portBitmap |= 1 << port;
                sending = e->restBitmap & bitmap;
                if (!checkReady || !(sending & ~ready)) {
                    hasSeq = (port & 8) ? TRUE : FALSE;
                    hasBitmap = (isParent && (e->restBitmap | 1) != 0xffff) ? TRUE : FALSE;
                    if ((e->size & 1) == 1) {
                        e->size++;
                    }
                    if (e->size + (isFirst ? 0 : 2) + (hasSeq ? 2 : 0) + (hasBitmap ? 2 : 0) <= rest) {
                        if (!isFirst) {
                            header = buf;
                            *buf = 0;
                            buf++;
                            total += 2;
                            rest -= 2;
                        }
                        *header |= ((e->port << 8) & 0xf00) | (((u32)e->size >> 1) & 0xff);
                        FUN_037cb78c(e->data, buf, e->size);
                        n = e->size; total += n; buf = (u16 *)((u8 *)buf + (n & ~1));
                        rest -= n;
                        if (hasSeq == TRUE) {
                            if (e->seqNo & 1) {
                                n = status->portSeqNo[status->aid][e->port & 7]++;
                                e->seqNo = n << 1;
                            } else {
                                n = e->seqNo >> 1;
                            }
                            *buf = n & 0x7fff;
                            buf++;
                            total += 2;
                            rest -= 2;
                        }
                        if (hasBitmap == TRUE) {
                            *header |= 0x1000;
                            *buf = e->restBitmap;
                            buf++;
                            total += 2;
                            rest -= 2;
                        }
                        if (isFirst == TRUE) {
                            isFirst = FALSE;
                        }
                        if (queue->tail == index) {
                            queue->tail = prev;
                        }
                        *link = e->next;
                        e->next = WM_SEND_QUEUE_END;
                        if (sendQueue->tail == WM_SEND_QUEUE_END) {
                            sendQueue->head = index;
                        } else {
                            entries[sendQueue->tail].next = index;
                        }
                        sendQueue->tail = index;
                        portBitmap &= ~(1 << port);
                        index = prev;
                        e->sendingBitmap = sending;
                        if (status->mp_current_singlePacketMode == 1) {
                            goto end;
                        }
                    }
                }
            }
            prev = index;
            if (index != WM_SEND_QUEUE_END) {
                link = &entries[index].next;
            } else {
                link = &queue->head;
            }
            index = (index != WM_SEND_QUEUE_END) ? entries[index].next : queue->head;
        }
    }
end:
    *length = total;
    FUN_037ca0c8(&status->sendQueueMutex);
    return 0;
}

void WMSP_SendMaKeyData(void)
{
    u32 buffer[0x80];
    u16 header;
    u32 length;
    WMStatus *status;
    WlConfirm *r;
    if (wmspW.status->child_bitmap == 0) {
        return;
    }
    status = wmspW.status;
    status->mp_setDataFlag = 1;
    header = 0;
    if (MakeData(&header, &length, 1, 1, 1) == 1) {
        status->mp_setDataFlag = 0;
        return;
    }
    if (status->VSyncFlag == 1) {
        header |= 0x8000;
    }
    r = WlReq_MaKeyData((WlRequest *)buffer, length, header, status->mp_sendBuf);
    if (r->resultCode != 0 && r->resultCode != 8) {
        status->mp_setDataFlag = 0;
    }
}
