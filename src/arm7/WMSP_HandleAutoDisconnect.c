// flags: -O4,s -noThumb
//
// Forwards its argument to a routine outside this module (0x023057fc) with
// the extra arguments 1 and 0. Nothing in arm7 calls it directly.

extern void FUN_023057fc(void *arg, int a, int b);

void WMSP_HandleAutoDisconnect(void *arg)
{
    FUN_023057fc(arg, 1, 0);
}
