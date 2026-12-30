// flags: -O4,p
#include "include/owner_info.h"
#include "include/string_table.h"
#include "include/game_common.h"

typedef struct {
    const u32 *info;    /* INF1 entries: offset of each string in data */
    const u8 *data;     /* DAT1 payload, UTF-8 */
} StringTableFile;

extern StringTableFile G_0238dbf8[];

/* A BMG message file: a header, then blocks. */
typedef struct {
    u8 unk_0[0xc];
    int blockCount;         /* 0x0c */
    u8 unk_10[0x10];
    u8 blocks[1];           /* 0x20 */
} MessageFile;

typedef struct {
    u32 kind;               /* MESSAGE_BLOCK_* */
    u32 size;               /* bytes to the next block */
    u32 data[1];
} MessageBlock;

#define MESSAGE_BLOCK_INFO 0x31464e49   /* "INF1" */
#define MESSAGE_BLOCK_DATA 0x31544144   /* "DAT1" */
#define LANGUAGE_COUNT 6

typedef struct {
    MessageFile *file[LANGUAGE_COUNT];
} MessageFiles;

extern const MessageFiles G_02339fe8;

#pragma push
#pragma thumb on
#pragma optimize_for_size on

/* Finds the blocks of every language and starts in the console's own. */
void StringTable_Init(void)
{
    MessageFiles files = G_02339fe8;
    int i;
    MessageBlock *block;
    int count;
    int j;

    for (i = 0; i < LANGUAGE_COUNT; i++) {
        MessageFile *f = files.file[i];
        count = f->blockCount;
        G_0238dbf8[i].info = NULL;
        block = (MessageBlock *)f->blocks;
        G_0238dbf8[i].data = NULL;
        for (j = 0; j < count; j++) {
            switch (block->kind) {
            case MESSAGE_BLOCK_INFO:
                G_0238dbf8[i].info = (const u32 *)((u8 *)block + 16);
                break;
            case MESSAGE_BLOCK_DATA:
                G_0238dbf8[i].data = (const u8 *)block + 8;
                break;
            }
            block = (MessageBlock *)((u8 *)block + block->size);
        }
    }
    G_0238dbf4 = USER_INFO_FLAGS->language;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

void StringTable_SetLanguage(int language)
{
    G_0238dbf4 = language;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

const u16 *StringTable_GetString(int id)
{
    return StringTable_GetStringForLanguage(id, G_0238dbf4);
}
#pragma pop

#pragma push
#pragma optimize_for_size on

extern const u16 G_0233ad2c[];

int StringTable_GetMessageId(int stringId)
{
    return G_0233ad2c[stringId];
}
#pragma pop

#pragma push
#pragma optimize_for_size on

extern u16 G_0238dc28[];

const u16 *StringTable_GetStringForLanguage(int id, int language)
{
    const u8 *src = G_0238dbf8[language].data + G_0238dbf8[language].info[(u16)id];
    u16 *dest = G_0238dc28;
    u8 c;

    while (*src != 0) {
        c = *src;
        if (c < 0x80) {
            *dest = c;
            src++;
        } else if (c >= 0xe0) {
            *dest = (((c & 0xf) << 4 | (src[1] >> 2 & 0xf)) << 8) | ((src[1] & 3) << 6 | (src[2] & 0x3f));
            src += 3;
        } else if ((c & 0xe0) == 0xc0) {
            *dest = (u16)((c & 3) << 6) | (u16)(src[1] & 0x3f) | ((u16)((c & 0x1c) >> 2) << 8);
            src += 2;
        }
        dest++;
    }
    *dest = 0;
    return G_0238dc28;
}
#pragma pop
