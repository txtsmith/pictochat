// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern u32 WlMem_ReadByte(const void *addr);
extern void WlMem_WriteByte(void *dst, u32 value);
typedef struct WlMsg { u8 unk_00[0xe]; u16 length; u16 body[1]; } WlMsg;
typedef struct WlReply { u16 unk_00; u16 length; u16 result; u16 body[1]; } WlReply;

int WlParam_HandleGetGameInfo(WlMsg *req, WlReply *reply)
{
    u8 *src;
    u8 *dst;
    u32 i;

    if (reply->length > 1) {
        reply->body[0] = *(u16 *)((u8 *)WL_WORK + 0x3e4);
    }
    if (*(u16 *)((u8 *)WL_WORK + 0x3e4) > (reply->length - 2) * 2) {
        return 4;
    }
    if (reply->body[0]) {
        if (*(u16 *)((u8 *)WL_WORK + 0x3e6) & 1) {
            dst = (u8 *)&reply->body[1];
            src = *(u8 **)((u8 *)WL_WORK + 0x3e0) + 1;
            for (i = 0; i < reply->body[0]; i++) {
                WlMem_WriteByte(dst, WlMem_ReadByte(src));
                dst++;
                src++;
            }
        } else {
            FUN_037cb78c(*(u8 **)((u8 *)WL_WORK + 0x3e0), &reply->body[1], reply->body[0] + 1);
        }
    }
    reply->length = (reply->body[0] + 1) / 2 + 2;
    return 0;
}
