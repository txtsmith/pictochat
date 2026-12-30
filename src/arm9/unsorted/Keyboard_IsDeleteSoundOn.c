// flags: -O4,p
#include "include/nds/types.h"

// Returns the word at +0x34 of the block at 0x0238edf8 (it sits between the
// colour-cycle state 0x0238ede0 and the melody queue 0x0238ee3c). No other
// matched code touches the block and the only caller, Keyboard_Update (the
// keyboard step), plays the delete sound when it is
// set. Nothing in the matched code writes the word.

typedef struct Block0238edf8 {
    u8 unknown[0x34];
    int word34;
} Block0238edf8;

extern Block0238edf8 G_0238edf8;

int Keyboard_IsDeleteSoundOn(void)
{
    return G_0238edf8.word34;
}
