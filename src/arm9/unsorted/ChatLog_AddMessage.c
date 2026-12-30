// flags: -O4,p
#include "include/chat_scene.h"
#include "include/message_table.h"
#include "include/sound.h"
#include "include/name_tag_cache.h"
#include "include/msl_string.h"
#include "include/font_access.h"
#include "include/nitro/mi/memory.h"
#include "include/draw_canvas.h"
#include "include/font.h"

#pragma push
#pragma opt_common_subs off
#pragma opt_loop_invariants off
#pragma thumb on
#pragma optimize_for_size on

extern u8 G_0239c95c[];
extern void ChatLog_AddDrawing(u8 *image, int size, int kind, u16 *nickname);

#define MESSAGE_CANVAS_SIZE 0x2800

void ChatLog_AddMessage(u16 *text, int kind)
{
    MessageEntry pos;
    FontTarget target;
    MessageEntry line;
    int bands;
    int color;
    int i;
    int x;
    u16 *mark;

    switch (kind) {
    case 0x10:
        color = 8;
        Sound_PlaySeq(0x16);
        break;
    case 0x11:
        color = 11;
        Sound_PlaySeq(0x15);
        break;
    case 0x12:
        color = 1;
        Sound_PlaySeq(0x17);
        break;
    case 0x13:
        color = 2;
        break;
    default:
        color = 8;
        break;
    }
    pos = *MessageTable_GetEntry((MessageTable *)G_0233b99c, 0);
    pos.y.pos -= 4;
    pos.spacingY = 4;
    MIi_CpuClearFast(0, G_0239c95c, MESSAGE_CANVAS_SIZE);
    FontCanvas_Init(&target, (u16 *)G_0239c95c, 0x100, 0x50, 0, Font_GetTable());
    if (kind == 0x12) {
        x = pos.x.pos;
        for (i = 0; text[i] != '\n' && text[i] != 0; i++) {
            Font_DrawChar(Font_GetCanvasFont(), &target.canvas, x - Font_GetCharLeft(Font_GetCanvasFont(), text[i]), pos.y.pos, text[i], i % 13 + 3);
            x += pos.spacingX + Font_GetCharAdvance(Font_GetCanvasFont(), text[i]);
        }
        if (text[i] == '\n') {
            line = pos;
            line.y.pos += 16;
            Font_DrawString(Font_GetCanvasFont(), &target.canvas, line.x, line.y, line.spacingX, line.spacingY, &text[i + 1], color);
        }
    } else if (kind == 0x13) {
        Font_DrawString(Font_GetCanvasFont(), &target.canvas, pos.x, pos.y, pos.spacingX, pos.spacingY, text, color);
    } else {
        Font_DrawString(Font_GetCanvasFont(), &target.canvas, pos.x, pos.y, pos.spacingX, pos.spacingY, text, 2);
        for (i = 0; i < 4; i++) {
            mark = wcschr(text, (u16)(i + 0xe029));
            if (mark != NULL) {
                mark[1] = 0;
                Font_DrawString(Font_GetCanvasFont(), &target.canvas, pos.x, pos.y, pos.spacingX, pos.spacingY, text, color);
                break;
            }
        }
    }
    DrawCanvas_FindUsedBands((u8 *)target.canvas.pixels, &bands, FALSE);
    ChatLog_AddDrawing((u8 *)target.canvas.pixels, bands * 0x800, kind, NULL);
}
#pragma pop
