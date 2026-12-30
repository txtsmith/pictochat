// flags: -O4,s
#include "include/os_wram_arm7.h"
#include "include/nitro/snd/snd.h"
#include "include/snd_main_arm7.h"
#include "include/snd_exchannel_arm7.h"
#include "include/nds/types.h"
#include "include/snd_seq_player_arm7.h"

#pragma dont_inline on

typedef struct ControlBlock {
    u32 unused;
    u32 base;
    u32 end;
    u32 words[4];
} ControlBlock;

extern ControlBlock G_0380581c;

void SndSeq_LoadCache(u32* src)
{
    u32* aligned = (u32*)((u32)src & ~3);

    G_0380581c.base = (u32)aligned;
    G_0380581c.end = (u32)(aligned + 4);
    G_0380581c.words[0] = aligned[0];
    G_0380581c.words[1] = aligned[1];
    G_0380581c.words[2] = aligned[2];
    G_0380581c.words[3] = aligned[3];
}

// Packs three SndSeq_FetchByte(p) results into a 24-bit little-endian-ish value
// (call1 | call2<<8 | call3<<16) - likely reading three color channels
// (R,G,B) from a shared cursor/stream that SndSeq_FetchByte advances.
extern unsigned char SndSeq_FetchByte(SNDTrack *s);

int SndSeq_Read24(SNDTrack *p)
{
    int acc = SndSeq_FetchByte(p);
    acc |= SndSeq_FetchByte(p) << 8;
    acc |= SndSeq_FetchByte(p) << 16;
    return acc;
}

#pragma push
//
// Pulls one operand out of a byte stream according to a five-way tag:
//   0 - a single byte
//   1 - a little-endian halfword
//   2 - a 7-bit-per-byte varint, high bit continues
//   4 - a byte naming a sequence variable of the player, read as a signed word
//   3 - a signed halfword range [a,b], resolved to a random value inside it
// An unrecognised tag falls straight through to the shared epilogue, returning
// the still-uninitialised accumulator - that is the ROM's behaviour, not a
// transcription artefact. The case bodies sit in the order 0,1,2,4,3, which is
// the order the jump table's block offsets require.
//
// Stated size 0xae stops inside the case-3 block; the function really runs to
// 0x022c8cf0, i.e. 0xb8 bytes including the two-halfword-aligned jump table.

#pragma thumb on

int SndSeq_ReadArg(SNDTrack *s, const SNDPlayer *player, int tag)
{
    int v;
    int lo;
    int c;
    int a;
    int r;
    unsigned short b;
    vs16 *p;

    switch (tag) {
    case 0:
        v = SndSeq_FetchByte(s);
        break;

    case 1:
        lo = SndSeq_FetchByte(s);
        v = (unsigned short)((SndSeq_FetchByte(s) << 8) | lo);
        break;

    case 2:
        v = 0;
        do {
            c = SndSeq_FetchByte(s);
            v = (v << 7) | (c & 0x7f);
        } while (c & 0x80);
        break;

    case 4:
        p = SndSeq_GetVariablePtr(player, SndSeq_FetchByte(s));
        if (p != 0)
            v = *p;
        break;

    case 3:
        lo = SndSeq_FetchByte(s);
        a = (short)(unsigned short)((SndSeq_FetchByte(s) << 8) | lo);
        lo = SndSeq_FetchByte(s);
        b = (unsigned short)((SndSeq_FetchByte(s) << 8) | lo);
        r = SND_CalcRandom();
        r = (((short)b - a + 1) * r) >> 16;
        v = r + a;
        break;
    }

    return v;
}
#pragma pop

#pragma push
// Resets a sequence track to its defaults.

#pragma thumb on

void SndSeq_InitTrack(SNDTrack *track)
{
    track->base = NULL;
    track->cur = NULL;
    track->noteWait = 1;
    track->muteFlag = 0;
    track->tieFlag = 0;
    track->noteFinishWait = 0;
    track->portaFlag = 0;
    track->cmpFlag = 1;
    track->channelMaskFlag = 0;
    track->callStackDepth = 0;
    track->prgNo = 0;
    track->prio = 64;
    track->volume = 127;
    track->volume2 = 127;
    track->extFader = 0;
    track->pan = 0;
    track->extPan = 0;
    track->pitchBend = 0;
    track->extPitch = 0;
    track->attack = 255;
    track->decay = 255;
    track->sustain = 255;
    track->release = 255;
    track->panRange = 127;
    track->bendRange = 2;
    track->portaKey = 60;
    track->portaTime = 0;
    track->sweepPitch = 0;
    track->transpose = 0;
    track->channelMask = 0xffff;
    SND_InitLfoParam(&track->mod);
    track->wait = 0;
    track->channelList = NULL;
}
#pragma pop

void SndSeq_StartTrack(SNDTrack *track, const u8 *base, u32 offset)
{
    track->base = base;
    track->cur = base + offset;
}

#pragma push
// Pushes the track's settings to its channels one last time, then releases
// every channel still playing, with a new release rate when release >= 0.

#pragma thumb on

void SndSeq_ReleaseTrackChannels(SNDTrack *track, const SNDPlayer *player, int release)
{
    SNDExChannel *chp;

    SndSeq_UpdateTrackChannels(track, player, 0);
    for (chp = track->channelList; chp != NULL; chp = chp->nextLink) {
        if (SND_IsExChannelActive(chp)) {
            if (release >= 0) {
                SND_SetExChannelRelease(chp, (u8)release);
            }
            chp->prio = 1;
            SND_ReleaseExChannel(chp);
        }
    }
}
#pragma pop

// Frees every channel the track is playing on and empties its list.
void SndSeq_FreeTrackChannels(SNDTrack *track)
{
    SNDExChannel *chp;

    for (chp = track->channelList; chp != NULL; chp = chp->nextLink) {
        SND_FreeExChannel(chp);
    }

    track->channelList = NULL;
}

#pragma push
// Returns the SNDi_Work track the player's slot trackNo points at, or NULL when
// the slot is out of range or empty (0xff).

#pragma thumb on
SNDTrack *SndSeq_GetPlayerTrack(const SNDPlayer *player, int trackNo)
{
    u32 trackIndex;
    if (trackNo > SND_TRACK_NUM_PER_PLAYER - 1) return NULL;
    trackIndex = player->tracks[trackNo];
    if (trackIndex == 0xff) return NULL;
    return &G_03805fbc[trackIndex];
}
#pragma pop

#pragma push
// Closes slot trackNo of a player: releases and frees the track's channels,
// marks the SNDi_Work track free and empties the slot (0xff).

#pragma thumb on

void SndSeq_ClosePlayerTrack(SNDPlayer *player, int trackNo)
{
    SNDTrack *track = SndSeq_GetPlayerTrack(player, trackNo);

    if (track == NULL) {
        return;
    }
    SndSeq_ReleaseTrackChannels(track, player, -1);
    SndSeq_FreeTrackChannels(track);

    G_03805fbc[player->tracks[trackNo]].activeFlag = FALSE;
    player->tracks[trackNo] = 0xff;
}
#pragma pop

#pragma push
// Closes all 16 tracks of a player and clears its active flag.

#pragma thumb on

void SndSeq_StopPlayer(SNDPlayer *player)
{
    int i;

    for (i = 0; i < SND_TRACK_NUM_PER_PLAYER; i++)
        SndSeq_ClosePlayerTrack(player, i);
    player->activeFlag = FALSE;
}
#pragma pop

#pragma push
// Channel callback for sequence tracks: frees the channel when it
// finishes and unlinks it from the track's channel list.

#pragma thumb on

void SndSeq_ChannelCallback(SNDExChannel *chp, int status, void *userData)
{
    SNDTrack *track = (SNDTrack *)userData;

    if (status == SND_EX_CHANNEL_CALLBACK_FINISH) {
        chp->prio = 0;
        SND_FreeExChannel(chp);
    }
    if (track->channelList == chp) {
        track->channelList = chp->nextLink;
    } else {
        SNDExChannel *p = track->channelList;
        while (p->nextLink) {
            if (p->nextLink == chp) {
                p->nextLink = chp->nextLink;
                return;
            }
            p = p->nextLink;
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on

extern const short G_038043e0[128];     /* decibel-squared volume table */

/* Pushes the track's volume, pitch, pan and modulation onto its channels. */
void SndSeq_UpdateTrackChannels(SNDTrack *track, const SNDPlayer *player, int release)
{
    int vol;
    int fader;
    int pan;
    int pitch;
    SNDExChannel *chp;

    vol = G_038043e0[player->volume] + (G_038043e0[track->volume] + G_038043e0[track->volume2]);

    fader = track->extFader + player->extFader;

    pitch = track->pitchBend;
    pitch *= track->bendRange << 6;
    pitch >>= 7;
    pitch += track->extPitch;

    pan = track->pan;
    if (track->panRange != 127) {
        pan = (pan * track->panRange + 64) >> 7;
    }
    pan += track->extPan;

    if (vol < -0x8000) {
        vol = -0x8000;
    }
    if (fader < -0x8000) {
        fader = -0x8000;
    }
    if (pan < -128) {
        pan = -128;
    } else if (pan > 127) {
        pan = 127;
    }

    for (chp = track->channelList; chp != NULL; chp = chp->nextLink) {
        chp->userDecay2 = (short)fader;
        if (chp->envStatus == SND_ENV_RELEASE) {
            continue;
        }
        chp->userDecay = (short)vol;
        chp->userPitch = (short)pitch;
        chp->userPan = (signed char)pan;
        chp->panRange = track->panRange;
        chp->lfo.param = track->mod;
        if (chp->length == 0 && release) {
            chp->prio = 1;
            SND_ReleaseExChannel(chp);
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline off
#pragma always_inline on

extern s32 FUN_022c8640(s32 a, s32 b);     // _s32_div_f through its veneer
extern u8 G_038008fd[];                     // SndSeq_ChannelCallback at its run address

static inline void NoteOn(SNDTrack *track, SNDPlayer *player, int key, u8 velocity, int length)
{
    SNDExChannel *chp = NULL;
    SNDInstData inst;
    u32 mask;

    if (track->tieFlag) {
        chp = track->channelList;
        if (chp) {
            chp->key = key;
            chp->velocity = velocity;
        }
    }
    if (chp == NULL) {
        if (!SND_ReadInstData(player->bank, track->prgNo, key, &inst)) {
            return;
        }
        switch (inst.type) {
        case 1:
        case 4:
            mask = 0xffff;
            break;
        case 2:
            mask = 0x3f00;
            break;
        case 3:
            mask = 0xc000;
            break;
        default:
            return;
        }
        mask &= track->channelMask;
        chp = SND_AllocExChannel(mask, player->prio + track->prio, track->channelMaskFlag, (SNDExChannelCallback)G_038008fd, track);
        if (chp == NULL) {
            return;
        }
        if (!SND_NoteOn(chp, key, velocity, track->tieFlag ? -1 : length > 0 ? length : -1, player->bank, &inst)) {
            chp->prio = 0;
            SND_FreeExChannel(chp);
            return;
        }
        chp->nextLink = track->channelList;
        track->channelList = chp;
    }
    if (track->attack != 0xff) {
        SND_SetExChannelAttack(chp, track->attack);
    }
    if (track->decay != 0xff) {
        SND_SetExChannelDecay(chp, track->decay);
    }
    if (track->sustain != 0xff) {
        SND_SetExChannelSustain(chp, track->sustain);
    }
    if (track->release != 0xff) {
        SND_SetExChannelRelease(chp, track->release);
    }
    chp->sweepPitch = track->sweepPitch;
    if (track->portaFlag) {
        chp->sweepPitch += (s16)((track->portaKey - key) << 6);
    }
    if (track->portaTime == 0) {
        chp->sweepLength = length > 0 ? length : -1;
        chp->autoSweep = FALSE;
    } else {
        int t = track->portaTime * track->portaTime;
        chp->sweepLength = t * (chp->sweepPitch < 0 ? -chp->sweepPitch : chp->sweepPitch) >> 11;
    }
    chp->sweepCounter = 0;
}

typedef union SeqArg { u8 u; s8 s; } SeqArg;
static inline int TrackMain(SNDTrack *track, SNDPlayer *player, int play)
{
    SNDExChannel *chp;
    int cmd;
    int argType;
    BOOL useArg;
    BOOL exec;
    int key;
    u8 velocity;
    int length;
    int value;
    SNDTrack *other;
    int no;
    int offset;
    vs16 *var;
    s16 num;
    BOOL neg;
    u8 loop;
    u8 depth;
    int varNo;

    for (chp = track->channelList; chp; chp = chp->nextLink) {
        if (chp->length > 0) {
            chp->length--;
        }
        if (!chp->autoSweep && chp->sweepCounter < chp->sweepLength) {
            chp->sweepCounter++;
        }
    }
    if (track->noteFinishWait) {
        if (track->channelList) {
            return 0;
        }
        track->noteFinishWait = FALSE;
    }
    if (track->wait > 0) {
        track->wait--;
        if (track->wait > 0) {
            return 0;
        }
    }
    SndSeq_LoadCache((u32 *)track->cur);
    while (track->wait == 0 && !track->noteFinishWait) {
        useArg = FALSE;
        exec = TRUE;
        cmd = SndSeq_FetchByte(track);
        if (cmd == 0xa2) {
            cmd = SndSeq_FetchByte(track);
            exec = track->cmpFlag;
        }
        if (cmd == 0xa0) {
            cmd = SndSeq_FetchByte(track);
            argType = 3;
            useArg = TRUE;
        }
        if (cmd == 0xa1) {
            cmd = SndSeq_FetchByte(track);
            argType = 4;
            useArg = TRUE;
        }
        if (!(cmd & 0x80)) {
            velocity = SndSeq_FetchByte(track);
            length = SndSeq_ReadArg(track, player, useArg ? argType : 2);
            key = cmd + track->transpose;
            if (!exec) {
                continue;
            }
            if (key < 0) {
                key = 0;
            } else if (key > 127) {
                key = 127;
            }
            if (!track->muteFlag && play) {
                NoteOn(track, player, key, velocity, length);
            }
            track->portaKey = key;
            if (track->noteWait) {
                track->wait = length;
                if (length == 0) {
                    track->noteFinishWait = TRUE;
                }
            }
            continue;
        }
        switch (cmd & 0xf0) {
        case 0x80:
            value = SndSeq_ReadArg(track, player, useArg ? argType : 2);
            if (exec) {
                switch (cmd) {
                case 0x80:
                    track->wait = value;
                    break;
                case 0x81:
                    if (value < 0x10000) {
                        track->prgNo = value;
                    }
                    break;
                }
            }
            break;
        case 0x90:
            switch (cmd) {
            case 0x93:
                no = SndSeq_FetchByte(track);
                offset = SndSeq_Read24(track);
                if (exec) {
                    other = SndSeq_GetPlayerTrack(player, no);
                    if (other && other != track) {
                        SndSeq_ReleaseTrackChannels(other, player, -1);
                        SndSeq_FreeTrackChannels(other);
                        SndSeq_StartTrack(other, track->base, offset);
                    }
                }
                break;
            case 0x94:
                offset = SndSeq_Read24(track);
                if (exec) {
                    track->cur = track->base + offset;
                }
                break;
            case 0x95:
                offset = SndSeq_Read24(track);
                if (exec) {
                    if (track->callStackDepth < SND_TRACK_CALL_STACK_DEPTH) {
                        track->posCallStack[track->callStackDepth] = track->cur;
                        track->callStackDepth++;
                        track->cur = track->base + offset;
                    }
                }
                break;
            }
            break;
        case 0xc0:
        case 0xd0: {
            SeqArg arg;
            arg.u = SndSeq_ReadArg(track, player, useArg ? argType : 0);
            if (exec) {
                switch (cmd) {
                case 0xc1:
                    track->volume = arg.u;
                    break;
                case 0xd5:
                    track->volume2 = arg.u;
                    break;
                case 0xc2:
                    player->volume = arg.u;
                    break;
                case 0xc5:
                    track->bendRange = arg.u;
                    break;
                case 0xc6:
                    track->prio = arg.u;
                    break;
                case 0xc7:
                    track->noteWait = arg.u;
                    break;
                case 0xcf:
                    track->portaTime = arg.u;
                    break;
                case 0xca:
                    track->mod.depth = arg.u;
                    break;
                case 0xcb:
                    track->mod.speed = arg.u;
                    break;
                case 0xcc:
                    track->mod.target = arg.u;
                    break;
                case 0xcd:
                    track->mod.range = arg.u;
                    break;
                case 0xd0:
                    track->attack = arg.u;
                    break;
                case 0xd1:
                    track->decay = arg.u;
                    break;
                case 0xd2:
                    track->sustain = arg.u;
                    break;
                case 0xd3:
                    track->release = arg.u;
                    break;
                case 0xd4:
                    if (track->callStackDepth < SND_TRACK_CALL_STACK_DEPTH) {
                        track->posCallStack[track->callStackDepth] = track->cur;
                        track->loopCount[track->callStackDepth] = arg.u;
                        track->callStackDepth++;
                    }
                    break;
                case 0xc8:
                    track->tieFlag = arg.u;
                    SndSeq_ReleaseTrackChannels(track, player, -1);
                    SndSeq_FreeTrackChannels(track);
                    break;
                case 0xd7:
                    SndSeq_SetTrackMute(track, player, arg.u);
                    break;
                case 0xc9:
                    track->portaKey = arg.u + track->transpose;
                    track->portaFlag = TRUE;
                    break;
                case 0xce:
                    track->portaFlag = arg.u;
                    break;
                case 0xc3:
                    track->transpose = arg.s;
                    break;
                case 0xc4:
                    track->pitchBend = arg.s;
                    break;
                case 0xc0:
                    track->pan = arg.u - 64;
                    break;
                case 0xd6:
                    if (G_0380581c.unused) {
                        SndSeq_GetVariablePtr(player, arg.u);
                    }
                    break;
                }
            }
            break;
        }
        case 0xe0:
            num = SndSeq_ReadArg(track, player, useArg ? argType : 1);
            if (exec) {
                switch (cmd) {
                case 0xe1:
                    player->tempo = num;
                    break;
                case 0xe0:
                    track->mod.delay = num;
                    break;
                case 0xe3:
                    track->sweepPitch = num;
                    break;
                }
            }
            break;
        case 0xb0:
            varNo = SndSeq_FetchByte(track);
            num = SndSeq_ReadArg(track, player, useArg ? argType : 1);
            var = SndSeq_GetVariablePtr(player, varNo);
            if (exec && var) {
                switch (cmd) {
                case 0xb0:
                    *var = num;
                    break;
                case 0xb1:
                    *var += num;
                    break;
                case 0xb2:
                    *var -= num;
                    break;
                case 0xb3:
                    *var *= num;
                    break;
                case 0xb4:
                    if (num != 0) {
                        *var = FUN_022c8640(*var, num);
                    }
                    break;
                case 0xb5:
                    if (num >= 0) {
                        *var <<= num;
                    } else {
                        *var >>= -num;
                    }
                    break;
                case 0xb6:
                    neg = FALSE;
                    if (num < 0) {
                        neg = TRUE;
                        num = -num;
                    }
                    value = SND_CalcRandom();
                    value = (num + 1) * value;
                    value >>= 16;
                    if (neg) {
                        value = -value;
                    }
                    *var = value;
                    break;
                case 0xb7:
                    break;
                case 0xb8:
                    track->cmpFlag = (u8)(*var == num);
                    break;
                case 0xb9:
                    track->cmpFlag = (u8)(*var >= num);
                    break;
                case 0xba:
                    track->cmpFlag = (u8)(*var > num);
                    break;
                case 0xbb:
                    track->cmpFlag = (u8)(*var <= num);
                    break;
                case 0xbc:
                    track->cmpFlag = (u8)(*var < num);
                    break;
                case 0xbd:
                    track->cmpFlag = (u8)(*var != num);
                    break;
                }
            }
            break;
        case 0xf0:
            if (exec) {
                switch (cmd) {
                case 0xfd:
                    if (track->callStackDepth != 0) {
                        track->callStackDepth--;
                        track->cur = track->posCallStack[track->callStackDepth];
                    }
                    break;
                case 0xfc:
                    depth = track->callStackDepth;
                    if (depth != 0) {
                        loop = track->loopCount[depth - 1];
                        if (loop != 0) {
                            loop--;
                            if (loop == 0) {
                                track->callStackDepth--;
                                break;
                            }
                        }
                        track->loopCount[depth - 1] = loop;
                        track->cur = track->posCallStack[track->callStackDepth - 1];
                    }
                    break;
                case 0xfe:
                    break;
                case 0xff:
                    return -1;
                }
            }
            break;
        }
    }
    return 0;
}

int SndSeq_StepPlayer(SNDPlayer *player, int play)
{
    BOOL active = FALSE;
    int i;
    SNDTrack *track;

    for (i = 0; i < SND_TRACK_NUM_PER_PLAYER; i++) {
        track = SndSeq_GetPlayerTrack(player, i);
        if (track && track->cur) {
            if (TrackMain(track, player, play) == 0) {
                active = TRUE;
            } else {
                SndSeq_ClosePlayerTrack(player, i);
            }
        }
    }
    return active ? FALSE : TRUE;
}
#pragma pop

#pragma push
// Variables 0..15 belong to the player, 16 and up are shared by all players.

#pragma thumb on
vs16 *SndSeq_GetVariablePtr(const SNDPlayer *player, int varNo)
{
    if (G_03805838 == NULL) return NULL;
    if (varNo < SND_PLAYER_VARIABLE_NUM)
        return &G_03805838->player[player->myNo].variable[varNo];
    return &G_03805838->globalVariable[varNo - SND_PLAYER_VARIABLE_NUM];
}
#pragma pop

#pragma push
// Claims the first free track of SNDi_Work and returns its number, or -1 when
// every track is in use.

#pragma thumb on

int SndSeq_AllocateTrack(void)
{
    int i;

    for (i = 0; i < SND_TRACK_NUM; i++) {
        if (!G_03805fbc[i].activeFlag) {
            G_03805fbc[i].activeFlag = TRUE;
            return i;
        }
    }
    return -1;
}
#pragma pop

#pragma push
// Mutes or unmutes a track. Muting can also release the notes already
// playing (mode 2) or release and free them at once (mode 3).
// NOTE: verify with --size 0x5a, not funcs.json's 0x52 - the boundary lands
// inside the last BL.

#pragma thumb on

enum {
    SND_SEQ_MUTE_OFF = 0,
    SND_SEQ_MUTE_NO_STOP = 1,
    SND_SEQ_MUTE_RELEASE = 2,
    SND_SEQ_MUTE_STOP = 3
};

void SndSeq_SetTrackMute(SNDTrack *track, SNDPlayer *player, int muteMode)
{
    switch (muteMode) {
    case SND_SEQ_MUTE_OFF:
        track->muteFlag = FALSE;
        break;
    case SND_SEQ_MUTE_NO_STOP:
        track->muteFlag = TRUE;
        break;
    case SND_SEQ_MUTE_RELEASE:
        track->muteFlag = TRUE;
        SndSeq_ReleaseTrackChannels(track, player, -1);
        break;
    case SND_SEQ_MUTE_STOP:
        track->muteFlag = TRUE;
        SndSeq_ReleaseTrackChannels(track, player, 127);
        SndSeq_FreeTrackChannels(track);
        break;
    }
}
#pragma pop
