#ifndef ROOM_SELECT_H
#define ROOM_SELECT_H

#include "include/game_common.h"

typedef enum {
    ROOM_SELECT_STATE_0,
    ROOM_SELECT_STATE_1,
    ROOM_SELECT_STATE_FULL,
    ROOM_SELECT_STATE_FAILED,
    ROOM_SELECT_STATE_REJECTED
} RoomSelectState;

/* Room list screen state (0x0239be54). */
typedef struct {
    s32 shoulderScroll;     /* 0x00: L/R hold-to-scroll state, 0 when idle */
    s32 scrollDelay;        /* 0x04: counts to 10 between held L/R scroll steps */
    s32 unk_8;
    s32 slideStep;          /* 0x0c: fade and slide progress, 0 to 16 */
    s32 unk_10;             /* 0x10: y offset of the room rows */
    s32 fadeStep;           /* 0x14 */
    s32 unk_18;             /* 0x18: y offset of the title */
    BOOL joinRequested;     /* 0x1c: enter selectedRoom as soon as the link is up */
    s32 selectedRoom;       /* 0x20 */
    s32 unk_24;
    s32 scanRoom;           /* 0x28: room whose channel is scanned next */
    s32 state;              /* 0x2c: ROOM_SELECT_STATE_* */
    u32 unk_30;             /* 0x30: cursor target y, fx20.12 */
    s32 unk_34;             /* 0x34: cursor y, fx20.12 */
} RoomSelect;

extern RoomSelect G_0239be54;

#endif
