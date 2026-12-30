// flags: -O4,s -noThumb
#include "include/os_wram_arm7.h"
#include "include/nitro/wm/wm_sp.h"

// Drops the stations in the request bitmap and, when that worked, tells the
// ARM9 which were asked for and which were dropped.

typedef struct Msg {
    unsigned short f0;
    unsigned short f2;
    int f4;
    unsigned short f8;
    unsigned short fa;
} Msg;


void WMSP_Disconnect(WMDisconnectReq *req)
{
    unsigned short out;
    unsigned short id = (unsigned short)req->bitmap;

    if (WMSP_DisconnectCore(req, 0, &out) == 1) {
        Msg *m = (Msg *)FUN_037d14bc();
        m->f0 = 0xd;
        m->f2 = 0;
        m->f8 = id;
        m->fa = out;
        FUN_037d1464(m);
    }
}
