// flags: -O4,p
#include "include/game_common.h"
#include "include/chat_scene.h"
#include "include/screen_transition.h"
#include "include/TextLayoutEngine.h"
#include "include/sound.h"
#include "include/comm_state.h"
#include "include/dialog.h"
#include "include/owner_info.h"
#include "include/chat_log.h"

#pragma push
#pragma optimize_for_size on

#define SEQ_DIALOG_CLOSE 0x28

extern void Dialog_Draw(void);
extern void ChatComm_Update(void);

BOOL ChatScreen_Update(void)
{
    u16 text[128];

    Dialog_Update();
    Dialog_Draw();
    ChatComm_Update();
    ChatScene_Update();
    ChatLog_Update();
    if (ChatScene_IsLeaving()) {
        u32 *format = App_GetRoom();

        TextLayout_DrawGlyph(text, *format, Owner_LoadNickname());
        ChatLog_AddMessage(text, 0x11);
        Comm_ResetPeers(1);
        G_0239be50 = 0;
        Sound_PlaySeq(SEQ_DIALOG_CLOSE);
        return TRUE;
    }
    return FALSE;
}
#pragma pop

#pragma push
#pragma thumb on
void ChatScreen_UploadVram(void) { ChatScene_UploadCanvasAndKeys(); ChatLog_LoadVisibleRows(); }
#pragma pop
