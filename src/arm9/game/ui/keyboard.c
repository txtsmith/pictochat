// flags: -O4,p
#include "include/repeat_timer.h"
#include "include/sound.h"
#include "include/input.h"
#include "include/font_access.h"
#include "include/font.h"
#include "include/keyboard.h"
#include "include/game_common.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/cache.h"
#include "include/owner_info.h"
#include "include/draw_canvas.h"
#include "include/kana.h"
#include "include/msl_string.h"
#include "include/nds/types.h"

#pragma push
#pragma dont_inline on
#pragma optimize_for_size on

const KeyRect *Keyboard_FindKeyAt(KeyboardPanel *panel, int x, int y)
{
    const KeyRect *keys = panel->layout->keys;
    int count = panel->layout->count;
    int originY = G_0238ef0c.y;
    int originX = G_0238ef0c.x;
    int i;

    for (i = 0; i < count; i++) {
        const KeyRect *key = &keys[i];

        if (originY + key->y > y)
            continue;
        if (y >= originY + (key->y + key->height))
            continue;
        if (originX + key->x > x)
            continue;
        if (x >= originX + (key->x + key->width))
            continue;
        if (!panel->unk_34 || key->type != 2)
            return key;
    }

    if (panel->unk_34) {
        u32 j;

        for (j = 0; j < 2; j++) {
            const KeyRect *key = &G_0233af1c[j];

            if (originY + key->y > y)
                continue;
            if (y >= originY + (key->y + key->height))
                continue;
            if (originX + key->x > x)
                continue;
            if (x >= originX + (key->x + key->width))
                continue;
            return key;
        }
    }
    return NULL;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

extern u16 G_023956d0[];

static inline int Layout_FindFirstKey(const KeyLayout *layout)
{
    u16 i;

    for (i = 0; i < layout->count; i++) {
        if (layout->unk_c + 1 == layout->keys[i].type) {
            return i;
        }
    }
    return 0;
}

void Keyboard_DrawKeyChars(KeyboardPanel *panel)
{
    int width;
    int i;
    int x;
    const KeyRect *key;
    const KeyLayout *layout;
    int first;
    FontTarget target;
    u16 ch;
    int glyphHeight = Font_GetCanvasFont()->size.height;
    int half;
    layout = panel->layout;
    MIi_CpuCopyFast(*((const void **) (&layout->unk_4)), G_023956d0, 0x2280);
    FontCanvas_Init(&target, G_023956d0, 200, 88, 0, Font_GetTable());
    first = Layout_FindFirstKey(panel->layout);
    half = glyphHeight / 2;
    for (i = 0; i < (layout->count - first); i++) {
        key = &layout->keys[first + i];
        ch = panel->keyChars[i];
        width = Font_GetCharAdvance(Font_GetCanvasFont(), ch);
        x = ((key->x + (key->width / 2)) - (width / 2)) - Font_GetCharLeft(Font_GetCanvasFont(), ch);
        Font_DrawChar(Font_GetCanvasFont(), &target.canvas, x, (key->y + (key->height / 2)) - (glyphHeight / 2), ch, 7);
    }
}
#pragma pop

#pragma push
#pragma dont_inline on
#pragma thumb on
#pragma optimize_for_size on

extern u8 G_02393450[];
extern void TiledBitmap_ShadeRect(void *pixels, int width, int amount, int x0, int y0, int x1, int y1);
typedef struct KeyRectLink { u16 x : 8; u16 y : 8; u16 width : 8; u16 height : 8; s16 next; u16 type; } KeyRectLink;

#define SHADE(r, x0, y0, x1, y1) TiledBitmap_ShadeRect(G_02393450, 200, 8, x0, y0, x1, y1)

void Keyboard_DrawKeyStates(KeyboardPanel *panel)
{
    const KeyLayout *layout = panel->layout;
    const KeyRectLink *key;
    const KeyRectLink *pressed;
    const KeyRectLink *current;

    MIi_CpuCopyFast(G_023956d0, G_02393450, 0x2280);
    if (panel->unk_26 != 0) {
        key = (const KeyRectLink *)&layout->keys[panel->unk_26 - 1];
        SHADE(key, key->x, key->y, key->x + key->width, key->y + key->height);
    }
    pressed = *(const KeyRectLink **)&panel->unk_0;
    if (pressed == NULL || (current = *(const KeyRectLink **)&panel->unk_4) == NULL || current->type == panel->unk_26) {
    } else if (pressed->type == panel->unk_26 || pressed->type == 0) {
    } else if (pressed->type == current->type) {
        key = pressed;
        do {
            SHADE(key, key->x, key->y, key->x + key->width, key->y + key->height);
            key += key->next;
        } while (key != *(const KeyRectLink **)&panel->unk_0);
    } else {
        key = pressed;
        do {
            SHADE(key, key->x, key->y, key->x + key->width, key->y + 1);
            SHADE(key, key->x, key->y + key->height - 1, key->x + key->width, key->y + key->height);
            SHADE(key, key->x, key->y + 1, key->x + 1, key->y + key->height - 1);
            SHADE(key, key->x + key->width - 1, key->y + 1, key->x + key->width, key->y + key->height - 1);
            key += key->next;
        } while (key != *(const KeyRectLink **)&panel->unk_0);
    }
}
#pragma pop

#pragma push
#pragma optimize_for_size on

void Keyboard_SetCallback(KeyboardCallback callback, void *arg)
{
    G_0238ef0c.panel.callback = callback;
    G_0238ef0c.panel.callbackArg = arg;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

#define KEYBOARD_COLUMNS 25
#define KEYBOARD_ROWS 11
#define SCREEN_WIDTH_TILES 32
#define KEYBOARD_BLANK_TILE 0x113

void Keyboard_BuildScreenMap(u16 *screen, int palette, int firstTile)
{
    int col;
    int row;

    MIi_CpuClear16(KEYBOARD_BLANK_TILE, screen, 0x800);
    for (row = 0; row < KEYBOARD_ROWS; row++) {
        for (col = 0; col < KEYBOARD_COLUMNS; col++)
            screen[row * SCREEN_WIDTH_TILES + col] = (palette << 12) | (firstTile + row * KEYBOARD_COLUMNS + col);
    }
    DC_StoreRange(screen, 0x800);
}
#pragma pop

#pragma push
#pragma optimize_for_size on

u16 Keyboard_GetDragChar(void)
{
    return G_0238ef0c.panel.unk_24;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

void Keyboard_CancelPress(void)
{
    G_0238ef0c.panel.unk_24 = 0;
    G_0238ef0c.panel.unk_0 = 0;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

#define TILE_BYTES 32

void Keyboard_BuildCharacters(u8 *dest, const u8 *tiles, const u8 *map)
{
    u16 row;
    u16 col;

    for (row = 0; row < KEYBOARD_ROWS; row++) {
        for (col = 0; col < KEYBOARD_COLUMNS; col++) {
            MIi_CpuCopy32(tiles + *map * TILE_BYTES, dest, TILE_BYTES);
            dest += TILE_BYTES;
            map++;
        }
    }
    MIi_CpuClear32(0, dest, TILE_BYTES);
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

extern u8 G_0238ef50[], G_02399bd0[], G_02397950[], G_023911d0[];
extern const u8 G_02343d44[], G_0233b15c[], G_0233b270[], G_0233b384[];
extern u8 G_023494e4[], G_02349674[], G_0234984c[], G_02349a1c[];
extern u8 keyRects1_02349674[], keyRects2_0234984c[];   /* the ends of one table and starts of the next */
extern KeyLayout G_0233af6c;    /* G_0233af2c[4] */

#define SHADE2(k) TiledBitmap_ShadeRect(G_023911d0, 200, 2, (k)->x, (k)->y, (k)->x + (k)->width, (k)->y + (k)->height + 1)

void Keyboard_Init(int x, int y, BOOL unk)
{
    const KeyRect *key;
    u16 count;

    G_0238ef0c.x = (u16)x;
    G_0238ef0c.y = (u16)y;
    G_0238ef0c.panel.keyTouched = FALSE;
    G_0238ef0c.panel.unk_34 = unk;
    if (G_0238ef0c.unk_0 == 0) {
        G_0233aef4.handakuten[0] = G_0233aef4.plain;
        G_0233aef4.dakuten[0] = G_0233aef4.plain;
        G_0233aef4.small[0] = G_0233aef4.plain;
        G_0233aef4.small[1] = G_0233aef4.smallForms;
        G_0233aef4.dakuten[1] = G_0233aef4.dakutenForms;
        G_0233aef4.handakuten[1] = G_0233aef4.handakutenForms;
        G_0233af2c[0].count = (u32)(G_02349674 - G_023494e4) / 8;
        G_0233af2c[1].count = (u32)(G_0234984c - keyRects1_02349674) / 8;
        G_0233af2c[2].count = (u32)(G_02349a1c - keyRects2_0234984c) / 8 - 3;
        count = (u32)(G_02349a1c - keyRects2_0234984c) / 8;
        *(vu16 *)&G_0233af2c[3].count = count;
        *(vu16 *)&G_0233af6c.count = count;
        Keyboard_BuildCharacters(G_0238ef50, G_02343d44, G_0233b15c);
        Keyboard_BuildCharacters(G_02399bd0, G_02343d44, G_0233b270);
        Keyboard_BuildCharacters(G_02397950, G_02343d44, G_0233b384);
        MIi_CpuCopy32(G_02397950, G_023911d0, 0x2280);
        key = &G_0233af2c[3].keys[0x37];
        SHADE2(&key[0]);
        SHADE2(&key[1]);
        SHADE2(&key[2]);
        G_0238ef0c.panel.callback = NULL;
        G_0238ef0c.panel.callbackArg = NULL;
    }
    if (G_0238ef0c.panel.unk_34 || G_0238ef0c.unk_0 == 0) {
        if (USER_INFO_FLAGS->language == LANGUAGE_JAPANESE) {
            G_0238ef0c.panel.touchedKey = &G_0233af2c[1].keys[G_0233af2c[1].unk_c];
            Keyboard_LoadPage(KEYBOARD_PAGE_1);
        } else {
            G_0238ef0c.panel.touchedKey = &G_0233af2c[0].keys[G_0233af2c[0].unk_c];
            Keyboard_LoadPage(KEYBOARD_PAGE_0);
        }
        G_0238ef0c.unk_0 = 1;
    }
}
#pragma pop

#pragma push
#pragma dont_inline on
#pragma optimize_for_size on

void Keyboard_LoadPage(s32 page)
{
    Keyboard *keyboard = &G_0238ef0c;

    keyboard->panel.page = page;
    keyboard->panel.unk_0 = 0;
    keyboard->panel.unk_4 = 0;
    keyboard->panel.action = 0;
    keyboard->panel.unk_22 = 0;
    keyboard->panel.unk_26 = 0;
    keyboard->panel.unk_24 = 0;
    RepeatTimer_Init(&G_0238ef0c.panel.repeat, 40, 5);

    /* keyChars skips the count word at the start of each table. */
    switch (page) {
    case KEYBOARD_PAGE_0:
        G_0238ef0c.panel.layout = &G_0233af2c[0];
        G_0238ef0c.panel.keyChars = (const u16 *)&G_0233fc8c + 1;
        break;
    case KEYBOARD_PAGE_1:
        G_0238ef0c.panel.layout = &G_0233af2c[1];
        G_0238ef0c.panel.keyChars = (const u16 *)&G_0233fdb4 + 1;
        G_0238ef0c.panel.unk_26 = 4;
        break;
    case KEYBOARD_PAGE_2:
        G_0238ef0c.panel.layout = &G_0233af2c[2];
        G_0238ef0c.panel.keyChars = (const u16 *)&G_0233fd44 + 1;
        break;
    case KEYBOARD_PAGE_3:
        G_0238ef0c.panel.layout = &G_0233af2c[3];
        G_0238ef0c.panel.keyChars = (const u16 *)&G_0233fef4 + 1;
        break;
    case KEYBOARD_PAGE_4:
        G_0238ef0c.panel.layout = &G_0233af2c[4];
        G_0238ef0c.panel.keyChars = (const u16 *)&G_0233fe84 + 1;
        break;
    }
    Keyboard_DrawKeyChars(&G_0238ef0c.panel);
    Keyboard_DrawKeyStates(&G_0238ef0c.panel);
    Keyboard_RefindTouchedKey(&G_0238ef0c.panel);
}
#pragma pop

#pragma push
#pragma optimize_for_size on

void Keyboard_SelectPage(int index)
{
    s32 pages[5] = { KEYBOARD_PAGE_0, KEYBOARD_PAGE_2, KEYBOARD_PAGE_1, KEYBOARD_PAGE_3, KEYBOARD_PAGE_4 };

    if (USER_INFO_FLAGS->language == LANGUAGE_JAPANESE) {
        pages[0] = KEYBOARD_PAGE_1;
        pages[1] = KEYBOARD_PAGE_0;
        pages[2] = KEYBOARD_PAGE_2;
    }
    Keyboard_LoadPage(pages[index]);
    Sound_PlaySeq(0x14);
}
#pragma pop

#pragma push
#pragma optimize_for_size on

void Keyboard_NextPage(void)
{
    s32 nextPage[2][5] = {
        { KEYBOARD_PAGE_2, KEYBOARD_PAGE_0, KEYBOARD_PAGE_3, KEYBOARD_PAGE_4, KEYBOARD_PAGE_1 },
        { KEYBOARD_PAGE_2, KEYBOARD_PAGE_3, KEYBOARD_PAGE_1, KEYBOARD_PAGE_4, KEYBOARD_PAGE_0 },
    };

    if (USER_INFO_FLAGS->language == LANGUAGE_JAPANESE)
        Keyboard_LoadPage(nextPage[0][G_0238ef0c.panel.page]);
    else
        Keyboard_LoadPage(nextPage[1][G_0238ef0c.panel.page]);
    Sound_PlaySeq(0x14);
}
#pragma pop

#pragma push
#pragma optimize_for_size on

s32 Keyboard_GetPage(void)
{
    return G_0238ef0c.panel.page;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

static inline int Key_GetCenterX(const KeyRect *key)
{
    return G_0238ef0c.x + ((key->x << 1) + key->width) / 2;
}

static inline int Key_GetCenterY(const KeyRect *key)
{
    return G_0238ef0c.y + ((key->y << 1) + key->height) / 2;
}

extern int Keyboard_IsDeleteSoundOn(void);
extern u16 Keyboard_GetKeyChar(KeyboardPanel *panel, u16 key);
extern const KeyRect *Keyboard_FindKeyInDirection(int dir, const KeyRect *key, const KeyRect *keys);
extern RepeatTimer G_0238ef30;

extern KeyboardPanel G_0238ef18;    /* G_0238ef0c.panel */

#define PANEL (&G_0238ef18)
#define PRESSED (*(const KeyRect **)&G_0238ef0c.panel.unk_0)
#define CURRENT (*(const KeyRect **)&G_0238ef0c.panel.unk_4)

static inline void PlayPressSound(u16 type)
{
    if (type == 1) {
        if (G_0238ef0c.panel.unk_34 && !Keyboard_IsDeleteSoundOn()) {
            return;
        }
        Sound_PlaySeq(8);
    } else if (type == 2) {
        if (!G_0238ef0c.panel.unk_34) {
            Sound_PlaySeq(10);
        }
    } else if (type != 0 && type <= G_0238ef0c.panel.layout->unk_c) {
        Sound_PlaySeq(6);
    } else if (type != 0) {
        Sound_PlaySeq(6);
    }
}

static inline void PlayReleaseSound(u16 type)
{
    if (type == 1) {
        if (G_0238ef0c.panel.unk_34 && !Keyboard_IsDeleteSoundOn()) {
            return;
        }
        Sound_PlaySeq(9);
    } else if (type == 2) {
        if (!G_0238ef0c.panel.unk_34) {
            Sound_PlaySeq(11);
        }
    } else if (type != 0 && type <= G_0238ef0c.panel.layout->unk_c) {
        Sound_PlaySeq(7);
    } else if (type != 0) {
        Sound_PlaySeq(7);
    }
}

static inline void PlayPadSound(u16 type)
{
    if (type == 1) {
        if (G_0238ef0c.panel.unk_34 && !Keyboard_IsDeleteSoundOn()) {
            return;
        }
        Sound_PlaySeq(8);
    } else if (type == 2) {
        if (G_0238ef0c.panel.unk_34) {
            Sound_PlaySeq(15);
        } else {
            Sound_PlaySeq(10);
        }
    } else if (type != 0 && type <= G_0238ef0c.panel.layout->unk_c) {
        Sound_PlaySeq(6);
    } else if (type != 0) {
        Sound_PlaySeq(6);
    }
}

static inline const KeyRect *SearchKey(int y, int x)
{
    if (x - G_0238ef0c.x < 0) {
        x += 200;
    } else if (x - G_0238ef0c.x > 200) {
        x -= 200;
    }
    if (y - G_0238ef0c.y < 0) {
        y += 106;
    } else if (y - G_0238ef0c.y > 106) {
        y -= 106;
    }
    return Keyboard_FindKeyAt(PANEL, x, y);
}

static inline const KeyRect *TouchedKey(void)
{
    return Keyboard_FindKeyAt(PANEL, Input_GetTouchX(), Input_GetTouchY());
}

static inline const KeyRect *MoveUp(const KeyRect *key)
{
    int x;
    int y;
    int x0;
    int x1;
    int y1;
    const KeyRect *found;

    Sound_PlaySeq(0x28);
    x0 = Key_GetCenterX(key);
    x1 = x0 - 16;
    y = G_0238ef0c.y + key->y;
    y1 = y - 80;
    for (; y != y1; y -= 8) {
        for (x = x0; x != x1; x -= 8) {
            found = SearchKey(y, x);
            if (found != NULL && found != key) {
                return found;
            }
        }
    }
    return key;
}

static inline BOOL IsHeldOnKey(void)
{
    return PRESSED != NULL && CURRENT != NULL;
}

static inline BOOL IsHeldOnSameKey(void)
{
    return IsHeldOnKey() && CURRENT->type == PRESSED->type;
}

void Keyboard_Update(void)
{
    const KeyRect *key;
    u16 ch;

    G_0238ef0c.panel.action = 0;
    G_0238ef0c.panel.unk_22 = 0;
    if (G_0238ef0c.panel.keyTouched) {
        G_0238ef0c.panel.keyTouched = FALSE;
        G_0238ef0c.panel.action = G_0238ef0c.panel.touchedKey->type;
        if (G_0238ef0c.panel.touchedKey->type != 0) {
            PlayPadSound(G_0238ef0c.panel.action);
        }
    } else if (Input_GetPressedOrRepeated() & 2) {
        G_0238ef0c.panel.action = 1;
        if (G_0238ef0c.panel.unk_34 == 0 || Keyboard_IsDeleteSoundOn()) {
            Sound_PlaySeq(8);
        }
    } else if (Input_GetPressedOrRepeated() & 0x400) {
        if (G_0238ef0c.panel.page == 0) {
            if (G_0238ef0c.panel.unk_26 == 0) {
                G_0238ef0c.panel.action = 4;
            } else if (G_0238ef0c.panel.unk_26 == 4) {
                G_0238ef0c.panel.action = 5;
            } else if (G_0238ef0c.panel.unk_26 == 5) {
                G_0238ef0c.panel.action = 5;
            }
        }
        Sound_PlaySeq(6);
    } else if (Input_GetPressedOrRepeated() & 0x40) {
        G_0238ef0c.panel.touchedKey = MoveUp(G_0238ef0c.panel.touchedKey);
    } else if (Input_GetPressedOrRepeated() & 0x80) {
        G_0238ef0c.panel.touchedKey = Keyboard_FindKeyInDirection(0x80, G_0238ef0c.panel.touchedKey, G_0238ef0c.panel.layout->keys);
    } else if (Input_GetPressedOrRepeated() & 0x20) {
        G_0238ef0c.panel.touchedKey = Keyboard_FindKeyInDirection(0x20, G_0238ef0c.panel.touchedKey, G_0238ef0c.panel.layout->keys);
    } else if (Input_GetPressedOrRepeated() & 0x10) {
        G_0238ef0c.panel.touchedKey = Keyboard_FindKeyInDirection(0x10, G_0238ef0c.panel.touchedKey, G_0238ef0c.panel.layout->keys);
    } else if (Input_GetTrigger(8) && G_0238ef0c.panel.unk_34) {
        G_0238ef0c.panel.touchedKey = &G_0233af1c[0];
    }
    if (Input_IsTouching()) {
        CURRENT = TouchedKey();
    }
    if (Input_GetTouchState() == TOUCH_STATE_PRESSED) {
        PRESSED = TouchedKey();
        if (PRESSED != NULL) {
            PlayPressSound(PRESSED->type);
        }
    } else if (Input_GetTouchState() == TOUCH_STATE_RELEASED) {
        if (PRESSED != NULL && !RepeatTimer_HasFired(&G_0238ef30)) {
            key = TouchedKey();
            if (key != NULL && key->type == PRESSED->type) {
                G_0238ef0c.panel.action = PRESSED->type;
                PlayReleaseSound(PRESSED->type);
            }
        }
        if (G_0238ef0c.panel.callback && G_0238ef0c.panel.unk_24) {
            G_0238ef0c.panel.callback(G_0238ef0c.panel.callbackArg, G_0238ef0c.panel.unk_24, Input_GetTouchX(), Input_GetTouchY());
        }
        G_0238ef0c.panel.unk_24 = 0;
        PRESSED = NULL;
    }
    if (IsHeldOnSameKey()) {
        RepeatTimer_Step(&G_0238ef30);
        if (RepeatTimer_IsDue(&G_0238ef30)) {
            G_0238ef0c.panel.action = PRESSED->type;
            PlayPressSound(PRESSED->type);
        }
    } else {
        RepeatTimer_Reset(&G_0238ef30);
    }
    key = TouchedKey();
    if (PRESSED != NULL && (key == NULL || PRESSED != key)) {
        ch = Keyboard_GetKeyChar(PANEL, PRESSED->type);
        if (ch >= 0x20) {
            G_0238ef0c.panel.unk_24 = ch;
        }
    }
    G_0238ef0c.panel.unk_22 = Keyboard_GetKeyChar(PANEL, G_0238ef0c.panel.action);
    if (G_0238ef0c.panel.action != 0) {
        (*(void (**)(KeyboardPanel *))((u8 *)G_0238ef0c.panel.layout + 8))(PANEL);
    }
    Keyboard_DrawKeyStates(PANEL);
}
#pragma pop

#pragma push
#pragma optimize_for_size on

u16 Keyboard_GetEnteredKey(void)
{
    return G_0238ef0c.panel.unk_22;
}
#pragma pop

#pragma push
#pragma dont_inline on
#pragma optimize_for_size on

#define CHAR_BACKSPACE 8
#define CHAR_NEWLINE 10
#define CHAR_SPACE 0x20
#define CHAR_WIDE_SPACE 0x3000

u16 Keyboard_GetKeyChar(KeyboardPanel *panel, u16 key)
{
    u16 numSpecial;
    u16 ch;

    if (key == 0)
        return 0;

    numSpecial = panel->layout->unk_c;
    if (key <= numSpecial) {
        switch (key) {
        case 1:
            return CHAR_BACKSPACE;
        case 2:
            return CHAR_NEWLINE;
        case 3:
            if (panel->page == KEYBOARD_PAGE_1)
                return CHAR_WIDE_SPACE;
            return CHAR_SPACE;
        case 6:
            if (panel->page == KEYBOARD_PAGE_1)
                return 7;
            break;
        case 7:
            if (panel->page == KEYBOARD_PAGE_1)
                return 9;
            break;
        case 8:
            if (panel->page == KEYBOARD_PAGE_1)
                return 11;
            break;
        default:
            return 0;
        }
    } else {
        ch = panel->keyChars[key - numSpecial - 1];
        if (ch <= CHAR_SPACE)
            return 0;
        return ch;
    }
    return 0;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

BOOL Keyboard_IsKeyPressed(void)
{
    return G_0238ef0c.panel.unk_0 != 0;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

#define KEYBOARD_OBJ_DATA_SIZE 0x2280

extern u8 G_02393450[KEYBOARD_OBJ_DATA_SIZE];

u8 *Keyboard_GetObjCharData(void)
{
    DC_StoreRange(G_02393450, KEYBOARD_OBJ_DATA_SIZE);
    return G_02393450;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

u32 Keyboard_GetObjCharDataSize(void)
{
    return KEYBOARD_OBJ_DATA_SIZE;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

/* Writes the four corners of the touched key as (x, y) pairs:
   top left, top right, bottom left, bottom right. */
void Keyboard_GetTouchedKeyCorners(s16 *corners)
{
    Keyboard *keyboard = &G_0238ef0c;

    corners[0] = keyboard->x + keyboard->panel.touchedKey->x;
    corners[1] = keyboard->y + keyboard->panel.touchedKey->y;
    corners[2] = keyboard->x + (keyboard->panel.touchedKey->x + keyboard->panel.touchedKey->width);
    corners[3] = keyboard->y + keyboard->panel.touchedKey->y;
    corners[4] = keyboard->x + keyboard->panel.touchedKey->x;
    corners[5] = keyboard->y + (keyboard->panel.touchedKey->y + keyboard->panel.touchedKey->height);
    corners[6] = keyboard->x + (keyboard->panel.touchedKey->x + keyboard->panel.touchedKey->width);
    corners[7] = keyboard->y + (keyboard->panel.touchedKey->y + keyboard->panel.touchedKey->height);
}
#pragma pop

#pragma push
#pragma optimize_for_size on

static inline BOOL Kana_Contains(const u16 *string, u16 ch)
{
    return wcschr(string, ch) != NULL ? TRUE : FALSE;
}

u16 Kana_ToggleSmall(u16 ch)
{
    u16 base;
    u16 result;

    if (ch == KANA_NONE)
        return ch;

    if (Kana_Contains(G_0233aef4.dakuten[1], ch)) {
        base = Kana_ToggleDakuten(ch);
        result = Kana_SwapInPair(G_0233aef4.small, base);
        if (result != base)
            return result;
        return ch;
    }
    if (Kana_Contains(G_0233aef4.handakuten[1], ch)) {
        base = Kana_ToggleHandakuten(ch);
        result = Kana_SwapInPair(G_0233aef4.small, base);
        if (result != base)
            return result;
        return ch;
    }
    return Kana_SwapInPair(G_0233aef4.small, ch);
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma dont_inline on

extern KanaPair kanaDakuten_0233aef4;    /* G_0233aef4.dakuten */

u16 Kana_ToggleDakuten(u16 ch)
{
    u16 big;
    u16 swapped;

    if (ch == 0x3000) {
        return ch;
    }
    if (wcschr(G_0233aef4.small[1], ch) ? TRUE : FALSE) {
        big = Kana_ToggleSmall(ch);
        swapped = Kana_SwapInPair(kanaDakuten_0233aef4, big);
        if (swapped != big) {
            return swapped;
        }
        return ch;
    }
    return Kana_SwapInPair(kanaDakuten_0233aef4, ch);
}
#pragma pop

#pragma push
#pragma optimize_for_size on

u16 Kana_ToggleHandakuten(u16 ch)
{
    u16 base;
    u16 result;

    if (ch == KANA_NONE)
        return ch;

    if (Kana_Contains(G_0233aef4.small[1], ch)) {
        base = Kana_ToggleSmall(ch);
        result = Kana_SwapInPair(G_0233aef4.handakuten, base);
        if (result != base)
            return result;
        return ch;
    }
    return Kana_SwapInPair(G_0233aef4.handakuten, ch);
}
#pragma pop

#pragma push
#pragma optimize_for_size on

#define KANA_VARIANT_TABLES 4

u16 Kana_CycleVariant(u16 ch)
{
    int table;
    int index;
    int step;

    if (ch == KANA_NONE)
        return ch;

    for (table = 0; table < KANA_VARIANT_TABLES; table++) {
        const u16 *found = wcschr(G_0233af0c[table], ch);

        if (found != NULL) {
            index = found - G_0233af0c[table];
            break;
        }
    }
    if (table < KANA_VARIANT_TABLES) {
        for (step = 1; step < KANA_VARIANT_TABLES; step++) {
            const u16 *variants = G_0233af0c[(table + step) % KANA_VARIANT_TABLES];

            if (variants[index] != KANA_NONE)
                return variants[index];
        }
    } else {
        return ch;
    }
    return ch;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

void Keyboard_SetKeyTouched(void)
{
    G_0238ef0c.panel.keyTouched = TRUE;
}
#pragma pop

#pragma push
#pragma dont_inline on
#pragma thumb on
#pragma optimize_for_size on

void TiledBitmap_ShadeRect(void *pixels, int width, int amount, int x0, int y0, int x1, int y1)
{
    int startX;
    int endX;
    int endY;
    int tileX;
    int tileY;
    int stride;
    int left;
    int right;
    int top;
    int bottom;
    int i;
    int row;
    u32 pattern;
    u32 add;
    u32 word;
    u32 *tile;

    if (x0 >= x1 || y0 >= y1) {
        return;
    }
    startX = x0 >> 3;
    endX = ((x1 - 1) >> 3) + 1;
    endY = ((y1 - 1) >> 3) + 1;
    for (tileY = y0 >> 3; tileY < endY; tileY++) {
        for (tileX = startX; tileX < endX; tileX++) {
            left = x0 - tileX * 8 < 0 ? 0 : x0 - tileX * 8;
            top = y0 - tileY * 8 < 0 ? 0 : y0 - tileY * 8;
            right = x1 - tileX * 8 > 8 ? 8 : x1 - tileX * 8;
            bottom = y1 - tileY * 8 > 8 ? 8 : y1 - tileY * 8;
            tile = (u32 *)((u8 *)pixels + (tileX + tileY * (width >> 3)) * 32);
            pattern = 0;
            for (i = 0; i < right - left; i++) {
                pattern |= amount << (i * 4);
            }
            pattern <<= left * 4;
            for (row = top; row < bottom; row++) {
                add = pattern;
                word = tile[row];
                if (!(word & 0xf0000000)) {
                    add &= 0x0fffffff;
                }
                if (!(word & 0x0f000000)) {
                    add &= 0xf0ffffff;
                }
                if (!(word & 0x00f00000)) {
                    add &= 0xff0fffff;
                }
                if (!(word & 0x000f0000)) {
                    add &= 0xfff0ffff;
                }
                if (!(word & 0x0000f000)) {
                    add &= 0xffff0fff;
                }
                if (!(word & 0x00000f00)) {
                    add &= 0xfffff0ff;
                }
                if (!(word & 0x000000f0)) {
                    add &= 0xffffff0f;
                }
                if (!(word & 0x0000000f)) {
                    add &= 0xfffffff0;
                }
                tile[row] += add;
            }
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

void Keyboard_RefindTouchedKey(KeyboardPanel *panel)
{
    const KeyRect *key = panel->touchedKey;

    const KeyRect *found = Keyboard_FindKeyAt(panel, Key_GetCenterX(key) + 3, Key_GetCenterY(key) - 3);

    if (found) {
        panel->touchedKey = found;
    } else {
        panel->touchedKey = &panel->layout->keys[panel->layout->unk_c];
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

const KeyRect *Keyboard_FindKeyInDirection(int dir, const KeyRect *key, const KeyRect *keys)
{
    int x;
    int y;
    int x0;
    int x1;
    int y1;
    int dx;
    int dy;
    const KeyRect *found;

    Sound_PlaySeq(0x28);
    if (dir & 0x40) {
        dx = -8;
        dy = -8;
        x1 = x0 = Key_GetCenterX(key);
        x1 -= 16;
        y1 = y = G_0238ef0c.y + key->y;
        y1 -= 80;
    } else if (dir & 0x80) {
        dx = 8;
        dy = 8;
        x1 = x0 = Key_GetCenterX(key);
        x1 += 16;
        y1 = y = G_0238ef0c.y + (key->y + key->height);
        y1 += 80;
    } else if (dir & 0x20) {
        dx = -8;
        dy = 8;
        x1 = x0 = G_0238ef0c.x + key->x;
        x1 -= 80;
        y1 = y = Key_GetCenterY(key);
        y1 += 16;
    } else if (dir & 0x10) {
        dx = 8;
        dy = 8;
        x1 = x0 = G_0238ef0c.x + (key->x + key->width);
        x1 += 80;
        y1 = y = Key_GetCenterY(key);
        y1 += 16;
    }
    for (; y != y1; y += dy) {
        for (x = x0; x != x1; x += dx) {
            found = SearchKey(y, x);
            if (found != NULL && found != key) {
                return found;
            }
        }
    }
    return key;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

extern const KeyCharTable G_0233fe1c;

void Keyboard_ApplyModeKeyPage1(KeyboardPanel *panel)
{
    if (panel->action >= 4 && panel->action <= 5) {
        switch (panel->action) {
        case 4:
            panel->keyChars = (const u16 *)&G_0233fdb4 + 1;
            panel->unk_26 = 4;
            break;
        case 5:
            panel->keyChars = (const u16 *)&G_0233fe1c + 1;
            panel->unk_26 = 5;
            break;
        }
        Keyboard_DrawKeyChars(panel);
    }
}
#pragma pop

#pragma push
#pragma optimize_for_size on

/* The three character sets of the first page: plain, after mode key 4, after mode key 5. */
typedef struct {
    const KeyCharTable *sets[3];
} KeyCharSets;

extern const KeyCharSets G_0233a044;

void Keyboard_ApplyModeKeyPage0(KeyboardPanel *panel)
{
    KeyCharSets charSets = G_0233a044;

    switch (panel->unk_26) {
    case 0:
        if (panel->action == 4) {
            panel->unk_26 = 4;
        } else if (panel->action == 5) {
            panel->unk_26 = 5;
        }
        break;
    case 4:
        if (panel->action == 4) {
            panel->unk_26 = 0;
        } else if (panel->action == 5) {
            panel->unk_26 = 5;
        } else {
            panel->unk_26 = 0;
        }
        break;
    case 5:
        if (panel->action == 4) {
            panel->unk_26 = 4;
        } else if (panel->action == 5) {
            panel->unk_26 = 0;
        }
        break;
    }

    switch (panel->unk_26) {
    case 0:
        panel->keyChars = charSets.sets[0]->chars;
        break;
    case 4:
        panel->keyChars = charSets.sets[1]->chars;
        break;
    case 5:
        panel->keyChars = charSets.sets[2]->chars;
        break;
    }
    Keyboard_DrawKeyChars(panel);
}
#pragma pop

void Keyboard_ApplyModeKeyPage2(KeyboardPanel *panel)
{
}

void Keyboard_ApplyModeKeyNone(KeyboardPanel *panel)
{
}

#pragma push
#pragma dont_inline on
#pragma optimize_for_size on

u16 Kana_SwapInPair(KanaPair pair, u16 ch)
{
    int i;

    for (i = 0; i < 2; i++) {
        const u16 *found = wcschr(pair[i], ch);

        if (found != NULL) {
            u16 other = pair[1 - i][found - pair[i]];

            if (other != KANA_NONE)
                return other;
            return ch;
        }
    }
    return ch;
}
#pragma pop
