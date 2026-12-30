// flags: -O4,p
#include "include/snd_effect.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/interrupt.h"
#include "include/nitro/os/cache.h"

BOOL SndEffect_Start(void *buffer, u32 bufSize, int type)
{
    SndEffect_SetType(type);
    return NNS_SndCaptureStartEffect(buffer, bufSize, NNS_SND_CAPTURE_FORMAT_PCM16, 32000, 2,
                                     SndEffect_OnCapture, &sSndEffect);
}

void SndEffect_Stop(void)
{
    if (sSndEffect.type == SND_EFFECT_TYPE_1)
        SND_SetSurroundDecay(0);

    NNS_SndCaptureStopEffect();
}

#define SURROUND_DECAY 0x3000

void SndEffect_SetType(int type)
{
    u32 enabled;

    if (type == sSndEffect.type)
        return;

    if (sSndEffect.type == SND_EFFECT_TYPE_1)
        SND_SetSurroundDecay(0);

    enabled = OS_DisableInterrupts();
    MIi_CpuClear16(0, sSndEffect.work, sizeof(sSndEffect.work));
    sSndEffect.type = type;

    switch (type) {
    case SND_EFFECT_TYPE_1:
        sSndEffect.process = SndEffect_ProcessSurround;
        break;
    case SND_EFFECT_TYPE_2:
        sSndEffect.process = SndEffect_ProcessEcho;
        break;
    case SND_EFFECT_TYPE_3:
        sSndEffect.process = SndEffect_ProcessMono;
        break;
    case SND_EFFECT_NONE:
        sSndEffect.process = SndEffect_ProcessNone;
        break;
    default:
        sSndEffect.process = SndEffect_ProcessNone;
        break;
    }

    OS_RestoreInterrupts(enabled);

    if (type == SND_EFFECT_TYPE_1)
        SND_SetSurroundDecay(SURROUND_DECAY);
}

// Capture callback: run the hooks and the effect over the block, then write
// it back so the ARM7 plays the processed sound.
void SndEffect_OnCapture(void *bufL, void *bufR, u32 len, int format, void *arg)
{
    SndEffect *effect = (SndEffect *)arg;

    if (effect->preHook != NULL)
        effect->preHook(bufL, bufR, len, format, effect->preHookArg);
    effect->process(bufL, bufR, len, effect);
    if (effect->postHook != NULL)
        effect->postHook(bufL, bufR, len, format, effect->postHookArg);

    DC_FlushRange(bufL, len);
    DC_FlushRange(bufR, len);
}

void SndEffect_ProcessNone(void *bufL, void *bufR, u32 len, SndEffect *effect)
{
}

#define SAMPLE_MIN (-0x8000)
#define SAMPLE_MAX 0x7fff
#define SURROUND_DELAY 2

// Work area: the side signal (L - R) of the last samples of the previous
// block, added back into the first samples of this one.
typedef struct SurroundEffect {
    u8 header[0x18];                    // SndEffect up to its work area
    s32 delayed[SURROUND_DELAY];
} SurroundEffect;

#define SURROUND_WORK(effect) ((SurroundEffect *)(effect))

// Widen the stereo image: each sample gets the side signal from two samples
// earlier, added to the left and taken from the right.
void SndEffect_ProcessSurround(void *bufL, void *bufR, u32 len, SndEffect *effect)
{
    s16 *left = (s16 *)bufL;
    s16 *right = (s16 *)bufR;
    u32 count = len >> 1;
    s16 next[SURROUND_DELAY];
    s16 *l;
    s16 *r;
    s32 side;
    s32 sample;
    int i;

    for (i = 0; i < SURROUND_DELAY; i++) {
        side = left[count - SURROUND_DELAY + i] - right[count - SURROUND_DELAY + i];
        if (side < SAMPLE_MIN)
            side = SAMPLE_MIN;
        else if (side > SAMPLE_MAX)
            side = SAMPLE_MAX;
        next[i] = side;
    }

    // Walk backwards so the delayed samples are still unmodified.
    for (l = &left[count - 1], r = &right[count - 1]; l >= left + SURROUND_DELAY; l--, r--) {
        s32 newL, newR;
        side = l[-SURROUND_DELAY] - r[-SURROUND_DELAY];
        newL = *l + side;
        newR = *r - side;
        if (side >= 0) {
            if (newL < SAMPLE_MAX)
                *l = newL;
            else
                *l = SAMPLE_MAX;
            if (newR > SAMPLE_MIN)
                *r = newR;
            else
                *r = SAMPLE_MIN;
        } else {
            if (newL > SAMPLE_MIN)
                *l = newL;
            else
                *l = SAMPLE_MIN;
            if (newR < SAMPLE_MAX)
                *r = newR;
            else
                *r = SAMPLE_MAX;
        }
    }

    for (i = SURROUND_DELAY - 1; i >= 0; i--) {
        sample = left[i] + SURROUND_WORK(effect)->delayed[i];
        if (sample < SAMPLE_MIN)
            sample = SAMPLE_MIN;
        else if (sample > SAMPLE_MAX)
            sample = SAMPLE_MAX;
        left[i] = sample;
        sample = right[i] - SURROUND_WORK(effect)->delayed[i];
        if (sample < SAMPLE_MIN)
            sample = SAMPLE_MIN;
        else if (sample > SAMPLE_MAX)
            sample = SAMPLE_MAX;
        right[i] = sample;
    }

    for (i = 0; i < SURROUND_DELAY; i++)
        SURROUND_WORK(effect)->delayed[i] = next[i];
}

typedef struct {
    s32 left;
    s32 right;
} EffectDelay;

// The effect's work area: the last 24 samples, already mixed down, that are fed
// back into the next ones.
typedef struct {
    u8 unk_0[0x18];
    EffectDelay delay[24];
} DelayEffect;

static inline s16 Clamp16(s32 v)
{
    if (v < -0x8000) {
        v = -0x8000;
    } else if (v > 0x7fff) {
        v = 0x7fff;
    }
    return v;
}

// Echo: adds each channel's samples from 24 samples ago, crossed over and at a
// quarter of their volume.
void SndEffect_ProcessEcho(void *bufL, void *bufR, u32 len, SndEffect *effect)
{
    u32 rest;
    DelayEffect *state;
    s16 *left;
    u32 count;
    u32 at;
    s32 l;
    int done;
    s16 *right;
    int i;
    s32 r;

    right = bufR;
    count = len / 2;
    done = 0;
    state = (DelayEffect *)effect;
    left = bufL;
    if (count > 24) {
        do {
            for (i = 0; i < 24; i++) {
                at = i + done;
                l = left[at] + state->delay[i].left;
                r = right[at] + state->delay[i].right;
                left[at] = Clamp16(l);
                right[at] = Clamp16(r);
                state->delay[i].left = (r + 1) >> 2;
                state->delay[i].right = (l + 1) >> 2;
            }
            done += 24;
        } while (count > done + 24);
    }
    rest = count - done;
    for (i = 0; i < rest; i++) {
        at = i + done;
        l = left[at] + state->delay[i].left;
        r = right[at] + state->delay[i].right;
        left[at] = Clamp16(l);
        right[at] = Clamp16(r);
    }
    for (i = 0; i < 24 - rest; i++) {
        state->delay[i].left = state->delay[rest + i].left;
        state->delay[i].right = state->delay[rest + i].right;
    }
    for (i = 0; i < rest; i++) {
        state->delay[24 + i - rest].left = (right[i + done] + 1) >> 2;
        state->delay[24 + i - rest].right = (left[i + done] + 1) >> 2;
    }
}

#pragma push
#pragma thumb on

void SndEffect_ProcessMono(void *left, void *right, u32 size, SndEffect *effect)
{
    s16 *l = left;
    s16 *r = right;
    u32 count = size / 2;
    u32 i;
    s16 sample;
    s16 other;

    for (i = 0; i < count; i++) {
        sample = l[i];
        other = sample;
        sample = r[i];
        l[i] = (other + sample + 1) >> 1;
    }
    MIi_CpuCopyFast(left, right, size);
}
#pragma pop
