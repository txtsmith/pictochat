// flags: -O4,p
#include "include/system_state.h"

#pragma push
#pragma optimize_for_size on

extern void Sleep_Update(void);
extern void Sound_Update(void);

void System_UpdateFrame(void)
{
    Sleep_Update();
    Sound_Update();
    System_GetState()->frameCount++;
}
#pragma pop
