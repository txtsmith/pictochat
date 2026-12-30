// flags: -O4,s
#include "include/snd_seq_player_arm7.h"
#include "include/nds/types.h"
#include "include/nitro/snd/snd.h"
#include "include/snd_main_arm7.h"
#include "include/nitro/snd/common/seq.h"
#include "include/snd_sp_arm7.h"

#pragma push
// Marks every player and track free and numbers the players.

#pragma thumb on
#pragma opt_strength_reduction off

void SND_SeqInit(void)
{
    int i;

    for (i = 0; i < SND_PLAYER_NUM; i++) {
        G_03805d7c[i].activeFlag = FALSE;
        G_03805d7c[i].myNo = (u8)i;
    }
    for (i = 0; i < SND_TRACK_NUM; i++) {
        G_03805fbc[i].activeFlag = FALSE;
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma always_inline on

extern int SndSeq_StepPlayer(SNDPlayer *player, int play);

static inline void PlayerTempoMain(SNDPlayer *player)
{
    int n;
    int i;

    n = 0;
    while (player->tempoCounter >= 240) {
        player->tempoCounter -= 240;
        n++;
    }
    for (i = 0; i < n; i++) {
        if (SndSeq_StepPlayer(player, 1)) {
            SndSeq_StopPlayer(player);
            break;
        }
    }
    if (G_03805838) {
        G_03805838->player[player->myNo].tickCounter += i;
    }
    n = player->tempo;
    n *= player->tempoRatio;
    n >>= 8;
    player->tempoCounter += n;
}

static inline void UpdatePlayer(SNDPlayer *player)
{
    int i;
    SNDTrack *track;
    for (i = 0; i < SND_TRACK_NUM_PER_PLAYER; i++) {
        track = SndSeq_GetPlayerTrack(player, i);
        if (track) {
            SndSeq_UpdateTrackChannels(track, player, 1);
        }
    }
}

void SND_SeqMain(BOOL step)
{
    SNDPlayer *player;
    int i;
    u32 status = 0;

    for (i = 0; i < SND_PLAYER_NUM; i++) {
        player = &G_03805d7c[i];
        if (!player->activeFlag) {
            continue;
        }
        if (player->preparedFlag) {
            if (step && !player->pauseFlag) {
                PlayerTempoMain(player);
            }
            UpdatePlayer(player);
        }
        if (player->activeFlag) {
            status |= 1 << i;
        }
    }
    if (G_03805838) {
        G_03805838->playerStatus = status;
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma always_inline on

extern u8 SndSeq_FetchByte(SNDTrack *track);
extern void SndSeq_LoadCache(u32 pos);

static inline u16 Read16(SNDTrack *track)
{
    int v = SndSeq_FetchByte(track);
    return SndSeq_FetchByte(track) << 8 | v;
}

static inline void InitPlayer(SNDPlayer *player, SNDBankData *bank)
{
    int i;
    player->pauseFlag = FALSE;
    player->bank = bank;
    player->tempo = 120;
    player->tempoRatio = 0x100;
    player->tempoCounter = 240;
    player->volume = 127;
    player->extFader = 0;
    player->prio = 64;
    for (i = 0; i < SND_TRACK_NUM_PER_PLAYER; i++) {
        player->tracks[i] = 0xff;
    }
    if (G_03805838) {
        G_03805838->player[player->myNo].tickCounter = 0;
        for (i = 0; i < SND_PLAYER_VARIABLE_NUM; i++) {
            G_03805838->player[player->myNo].variable[i] = -1;
        }
    }
}

void SND_PrepareSeq(int playerNo, const void *base, u32 offset, SNDBankData *bank)
{
    SNDPlayer *player = &G_03805d7c[playerNo];
    SNDTrack *track;
    int no;
    int i;
    u16 mask;

    if (player->activeFlag) {
        SndSeq_StopPlayer(player);
    }
    InitPlayer(player, bank);
    no = SndSeq_AllocateTrack();
    if (no < 0) {
        return;
    }
    track = &G_03805fbc[no];
    SndSeq_InitTrack(track);
    track->base = base;
    track->cur = track->base + offset;
    *(vu8 *)&player->tracks[0] = no;
    SndSeq_LoadCache(*(vu32 *)&track->cur);
    if (SndSeq_FetchByte(track) != 0xfe) {
        track->cur--;
    } else {
        mask = Read16(track) >> 1;
        for (i = 1; mask; i++, mask >>= 1) {
            if (mask & 1) {
                no = SndSeq_AllocateTrack();
                if (no < 0) {
                    break;
                }
                SndSeq_InitTrack(&G_03805fbc[no]);
                player->tracks[i] = no;
            }
        }
    }
    player->activeFlag = TRUE;
    player->preparedFlag = FALSE;
    if (G_03805838) {
        G_03805838->playerStatus |= 1 << playerNo;
    }
}
#pragma pop

#pragma push
#pragma dont_inline on
// Reads the next byte out of the windowed cache at G_03805828: if the cursor
// has fallen outside the currently-loaded [start, end) window the window is
// refilled first, then the byte is fetched relative to the window start and the
// cursor advances.

#pragma thumb on

typedef struct Window {
    u32 f0;
    u32 start;
    u32 end;
} Window;

extern Window G_0380581c;
extern u8 G_03805828[];

u8 SndSeq_FetchByte(SNDTrack *track)
{
    u32 pos = (u32)track->cur;
    u8 v;

    if (pos < G_0380581c.start || pos >= G_0380581c.end) {
        SndSeq_LoadCache(pos);
    }
    v = G_03805828[pos - G_0380581c.start];
    track->cur++;
    return v;
}
#pragma pop

#pragma push
#pragma thumb on

void SND_StartPreparedSeq(int playerNo)
{
    G_03805d7c[playerNo].preparedFlag = 1;
}
#pragma pop

#pragma push
#pragma thumb on

void SND_StartSeq(int playerNo, const void *seqBase, u32 seqOffset, SNDBankData *bank)
{
    SND_PrepareSeq(playerNo, seqBase, seqOffset, bank);
    G_03805d7c[playerNo].preparedFlag = TRUE;
}
#pragma pop

#pragma push
#pragma thumb on

void SND_StopSeq(int playerNo)
{
    SNDPlayer *player = &G_03805d7c[playerNo];

    if (player->activeFlag) {
        SndSeq_StopPlayer(player);
        if (G_03805838 != NULL)
            G_03805838->playerStatus &= ~(1 << playerNo);
    }
}
#pragma pop

#pragma push
#pragma thumb on

void SND_PauseSeq(int playerNo, BOOL flag)
{
    SNDPlayer *player = &G_03805d7c[playerNo];

    player->pauseFlag = (u8)flag;
    if (flag) {
        int i;
        for (i = 0; i < SND_TRACK_NUM_PER_PLAYER; i++) {
            SNDTrack *track = SndSeq_GetPlayerTrack(player, i);
            if (track) {
                SndSeq_ReleaseTrackChannels(track, player, 127);
                SndSeq_FreeTrackChannels(track);
            }
        }
    }
}
#pragma pop

#pragma push
// Fast-forwards a player by tick ticks with the interval timer stopped, then adds
// the ticks actually run to the shared work counter.

#pragma thumb on

extern int SndSeq_StepPlayer(SNDPlayer *player, int doPeriodicProc);

void SND_SkipSeq(int playerNo, u32 tick)
{
    SNDPlayer *player = &G_03805d7c[playerNo];
    int i;
    u32 count;

    for (i = 0; i < SND_TRACK_NUM_PER_PLAYER; i++) {
        SNDTrack *track = SndSeq_GetPlayerTrack(player, i);
        if (track) {
            SndSeq_ReleaseTrackChannels(track, player, 127);
            SndSeq_FreeTrackChannels(track);
        }
    }
    SND_StopIntervalTimer();
    for (count = 0; count < tick; count++) {
        if (SndSeq_StepPlayer(player, 0)) {
            SndSeq_StopPlayer(player);
            break;
        }
    }
    SND_StartIntervalTimer();
    if (G_03805838 != NULL)
        G_03805838->player[player->myNo].tickCounter += count;
}
#pragma pop

#pragma push
#pragma thumb on

void SND_SetTrackMute(int playerNo, u32 trackBitMask, int muteMode)
{
    SNDPlayer *player = &G_03805d7c[playerNo];
    int i;

    for (i = 0; i < 16 && trackBitMask != 0; i++, trackBitMask >>= 1) {
        if (trackBitMask & 1) {
            SNDTrack *track = SndSeq_GetPlayerTrack(player, i);
            if (track)
                SndSeq_SetTrackMute(track, player, muteMode);
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on

void SND_SetTrackAllocatableChannel(int playerNo, u32 trackBitMask, u32 chBitMask)
{
    SNDPlayer *player = &G_03805d7c[playerNo];
    int i;

    for (i = 0; i < 16 && trackBitMask != 0; i++, trackBitMask >>= 1) {
        if (trackBitMask & 1) {
            SNDTrack *track = SndSeq_GetPlayerTrack(player, i);
            if (track) {
                track->channelMask = (u16)chBitMask;
                track->channelMaskFlag = TRUE;
            }
        }
    }
}
#pragma pop

#pragma push
// Stops every active player that has a track reading sequence data in [start, end].

#pragma thumb on

void SND_InvalidateSeq(const void *start, const void *end)
{
    int i;
    int j;

    for (i = 0; i < SND_PLAYER_NUM; i++) {
        if (!G_03805d7c[i].activeFlag)
            continue;
        for (j = 0; j < SND_TRACK_NUM_PER_PLAYER; j++) {
            SNDTrack *track = SndSeq_GetPlayerTrack(&G_03805d7c[i], j);
            if (track == NULL)
                continue;
            if (start <= (const void *)track->cur && (const void *)track->cur <= end) {
                SndSeq_StopPlayer(&G_03805d7c[i]);
                break;
            }
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on

void SND_InvalidateBank(const void *start, const void *end)
{
    int i;

    for (i = 0; i < SND_PLAYER_NUM; i++) {
        SNDPlayer *player = &G_03805d7c[i];
        if (player->activeFlag && start <= (const void *)player->bank && (const void *)player->bank <= end)
            SndSeq_StopPlayer(player);
    }
}
#pragma pop

#pragma push
#pragma thumb on

void SNDi_SetPlayerParam(int playerNo, unsigned int offset, unsigned int data, int size)
{
    unsigned char *p = (unsigned char *)&G_03805d7c[playerNo];

    switch (size) {
    case 1:
        *(unsigned char *)(p + offset) = (unsigned char)data;
        break;
    case 2:
        *(unsigned short *)(p + offset) = (unsigned short)data;
        break;
    case 4:
        *(unsigned int *)(p + offset) = data;
        break;
    }
}
#pragma pop

#pragma push
#pragma thumb on

void SNDi_SetTrackParam(int playerNo, u32 trackBitMask, u32 offset, u32 data, int size)
{
    int i;
    SNDPlayer *player = &G_03805d7c[playerNo];

    for (i = 0; i < 16 && trackBitMask != 0; i++, trackBitMask >>= 1) {
        if (trackBitMask & 1) {
            u8 *track = (u8 *)SndSeq_GetPlayerTrack(player, i);
            if (track) {
                switch (size) {
                case 1:
                    *(unsigned char *)(track + offset) = (unsigned char)data;
                    break;
                case 2:
                    *(unsigned short *)(track + offset) = (unsigned short)data;
                    break;
                case 4:
                    *(unsigned int *)(track + offset) = data;
                    break;
                }
            }
        }
    }
}
#pragma pop
