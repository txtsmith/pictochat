// flags: -O4,s
#include "include/wm_sp_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/wl_request_arm7.h"
#include "include/nitro/wm/wm_sp.h"
#include "include/wm_work.h"

#pragma thumb off
#pragma always_inline on

extern int FUN_022d5310(int bits);
extern void WlReq_MaMp(void *buf, int kind, int a, int b, int c, int d, int e, int f, int g, void *h);

static inline WMStatus *GetStatus(void)
{
    return wmspW.status;
}

static inline void FlushQueue(int timeout, u16 pollBitmap)
{
    u16 childSize;
    WMStatus *status;
    WMPortSendQueueData *entries;
    u16 firstKept;
    u16 lastKept;
    BOOL isParent;
    WMPortSendCallback *cb;
    u16 parentSize;
    WMPortSendQueue *queue;
    u32 index;
    int i;
    WMPortSendQueueData *e;
    u16 childBitmap;
    int enabled;
    status = GetStatus();
    entries = status->sendQueueData;
    if (status->state == WM_STATE_MP_PARENT) {
        isParent = TRUE;
    } else if (status->state == WM_STATE_MP_CHILD) {
        isParent = FALSE;
    } else {
        return;
    }

    FUN_037ca044(&status->sendQueueMutex);
    if (!status->sendQueueInUse) {
        FUN_037ca0c8(&status->sendQueueMutex);
        return;
    }
    if (!isParent) {
        childBitmap = 1;
    } else {
        enabled = FUN_037cb520();
        childBitmap = status->child_bitmap;
        FUN_037cb534(enabled);
    }

    for (i = 0; i < WM_PRIORITY_LEVEL; i++) {
        queue = &status->sendQueue[i];
        index = queue->head;
        lastKept = WM_SEND_QUEUE_END;
        firstKept = WM_SEND_QUEUE_END;

        while (index != WM_SEND_QUEUE_END) {
            e = &entries[index];
            if (timeout == 0) {
                e->sentBitmap |= e->sendingBitmap & ~pollBitmap;
                e->restBitmap &= ~e->sentBitmap;
            }
            e->restBitmap &= childBitmap;
            e->sendingBitmap = 0;

            if (e->restBitmap != 0 && ((e->port & 8) || e->retryCount != 0)) {
                if (e->retryCount != 0) {
                    e->retryCount--;
                }
                if (e->next == WM_SEND_QUEUE_END) {
                    queue->tail = WM_SEND_QUEUE_END;
                }
                queue->head = e->next;
                e->next = WM_SEND_QUEUE_END;
                if (lastKept == WM_SEND_QUEUE_END) {
                    firstKept = index;
                } else {
                    entries[lastKept].next = index;
                }
                lastKept = index;
            } else {
                cb = FUN_037d14bc();
                cb->apiid = 0x81;
                cb->errcode = (e->restBitmap == 0) ? 0 : 0xf;
                cb->state = 0x14;
                cb->port = e->port;
                cb->destBitmap = e->destBitmap;
                cb->restBitmap = e->restBitmap;
                cb->sentBitmap = e->sentBitmap;
                cb->length = e->size;
                cb->data = e->data;
                cb->callback = e->callback;
                cb->arg = e->arg;
                cb->seqNo = e->seqNo;
                parentSize = status->mp_parentSize;
                childSize = status->mp_childSize;
                cb->maxSendDataSize = (status->aid == 0) ? parentSize : childSize;
                cb->maxRecvDataSize = (status->aid == 0) ? childSize : parentSize;
                FUN_037d1464(cb);

                if (e->next == WM_SEND_QUEUE_END) {
                    queue->tail = WM_SEND_QUEUE_END;
                }
                queue->head = e->next;
                e->next = WM_SEND_QUEUE_END;
                if (status->sendQueueFreeList.tail == WM_SEND_QUEUE_END) {
                    status->sendQueueFreeList.head = index;
                } else {
                    entries[status->sendQueueFreeList.tail].next = index;
                }
                status->sendQueueFreeList.tail = index;
            }
            index = queue->head;
        }

        if (lastKept != WM_SEND_QUEUE_END) {
            entries[lastKept].next = status->readyQueue[i].head;
            if (status->readyQueue[i].tail == WM_SEND_QUEUE_END) {
                status->readyQueue[i].tail = lastKept;
            }
            status->readyQueue[i].head = firstKept;
        }
    }

    status->sendQueueInUse = 0;
    FUN_037ca0c8(&status->sendQueueMutex);
}

static inline int MakeData(u16 *header, int *destBitmap, u32 *length, u32 child, u16 ready, u16 poll)
{
    u32 portBitmap;
    BOOL hasBitmap;
    u16 *buf;
    int bits;
    BOOL isFirst;
    BOOL isParent;
    BOOL checkReady;
    u32 bitmap;
    WMPortSendQueueData *entries;
    u32 i;
    WMPortSendQueue *queue;
    int rest;
    BOOL hasSeq;
    u16 port;
    WMStatus *status;
    WMPortSendQueue *sendQueue;
    u16 *link;
    u32 prev;
    u32 index;
    u32 total;
    WMPortSendQueueData *e;
    u32 n;
    u32 sending;
    status = GetStatus();
    rest = status->mp_sendSize;
    buf = status->mp_sendBuf;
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
    *destBitmap = 0;
    bits = 0;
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
                        n = e->size;
                        total += n;
                        buf = (u16 *)((u8 *)buf + (n & ~1));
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
                        e->sendingBitmap = sending;
                        bits |= e->destBitmap;
                        index = prev;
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
    *destBitmap = bits;
    *length = total;
    FUN_037ca0c8(&status->sendQueueMutex);
    return 0;
}
// Starts the next multi-poll round as a parent: collects the queued port packets that are
// ready into the send buffer, works out the TXOP and the time until the poll, and sends
// the MP command. A pending ping goes out as an empty frame instead.
void WMSP_SendMaMP(u16 pollBitmap)
{
    u32 length;
    u32 txop;
    u16 header;
    WMStatus *status;
    u32 child;
    int tmptt;
    int dest;
    u16 ready;
    u16 recvSize;
    u32 buffer[0x80];
    u32 enabled;

    status = GetStatus();
    enabled = FUN_037cb520();
    child = status->child_bitmap;
    ready = status->mp_readyBitmap;
    FUN_037cb534(enabled);
    header = 0;
    if (status->mp_newFrameFlag == 1) {
        pollBitmap = 0xffff;
        status->mp_newFrameFlag = 0;
    }
    if (status->mp_pingFlag == 0) {
        int dd;

        recvSize = status->mp_recvSize;
        if (MakeData(&header, &dd, &length, child, ready, pollBitmap) == 1) {
            status->mp_count = 0;
            status->mp_limitCount = 0;
            return;
        }
        txop = recvSize + 2;
        if (status->mp_current_minPollBmpMode == 1) {
            dest = dd;
        } else {
            dest = pollBitmap;
        }
        dest &= child;
        if (status->mp_recvBufSize < (((recvSize + 12) * FUN_022d5310(dest) + 41) & ~31)) {
            FlushQueue(FALSE, dest);
            status->mp_count = 0;
            status->mp_limitCount = 0;
            return;
        }
        if (status->mp_count == 1 || status->mp_limitCount == 1) {
            tmptt = WMSP_CalcPollDelay(length, txop, dest, status->mp_parentVCount);
            header |= 0x8000;
        } else {
            tmptt = 0;
        }
    } else {
        tmptt = 0;
        status->mp_pingFlag = 0;
        header &= ~0x8000;
        dest = child;
        length = 0;
        txop = 0x80d6;
        enabled = FUN_037cb520();
        status->mp_count++;
        status->mp_limitCount++;
        FUN_037cb534(enabled);
    }
    WlReq_MaMp(buffer, 0, 0, (u16)txop, (u16)dest, tmptt, *(volatile u16 *)0x048080f8, (u16)length, header, status->mp_sendBuf);
    status->mp_prevPollBitmap = dest;
    status->mp_prevWmHeader = header;
    status->mp_prevTxop = txop;
    status->mp_prevDataLength = length;
}
