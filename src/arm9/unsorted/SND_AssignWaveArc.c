// flags: -O4,p
#include "include/nitro/os/cache.h"
#include "include/nns_sndarc.h"
#include "include/nitro/snd/common/bank.h"
#include "include/nitro/snd/snd.h"

#pragma push
#pragma thumb on

void SND_AssignWaveArc(SNDBankData *bank, int index, SNDWaveArc *arc)
{
    SNDWaveArcLink *link;
    SNDWaveArcLink *it;

    SNDi_LockMutex();
    if (bank->waveArcLink[index].waveArc != NULL) {
        if (arc == bank->waveArcLink[index].waveArc) {
            SNDi_UnlockMutex();
            return;
        }
        if (&bank->waveArcLink[index] == bank->waveArcLink[index].waveArc->topLink) {
            bank->waveArcLink[index].waveArc->topLink = bank->waveArcLink[index].next;
            DC_StoreRange(bank->waveArcLink[index].waveArc, sizeof(SNDWaveArc));
        } else {
            for (it = bank->waveArcLink[index].waveArc->topLink; it != NULL; it = it->next) {
                if (&bank->waveArcLink[index] == it->next) {
                    break;
                }
            }
            it->next = bank->waveArcLink[index].next;
            DC_StoreRange(it, sizeof(SNDWaveArcLink));
        }
    }
    link = arc->topLink;
    arc->topLink = &bank->waveArcLink[index];
    bank->waveArcLink[index].next = link;
    bank->waveArcLink[index].waveArc = arc;
    SNDi_UnlockMutex();
    DC_StoreRange(bank, sizeof(SNDBankData));
    DC_StoreRange(arc, sizeof(SNDWaveArc));
}
#pragma pop
