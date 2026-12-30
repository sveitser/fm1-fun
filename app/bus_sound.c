/* What the whole mix goes through: a room, a chorus and a compressor that holds it together. */

/* The room. After the reverb of Clouds by Emilie Gillet (Mutable Instruments, MIT licence: THIRD_PARTY_NOTICES.md), which is
   Griesinger's design as Dattorro published it: four allpasses smear the sound, then two halves feed each other round a loop,
   each with two more allpasses and a long delay, one of them swaying slowly. Dense and smooth, where the three combs it
   replaces rang like a tin. It runs at half the sample rate, which is as bright as it needs to be. */
enum { RM_A1, RM_A2, RM_A3, RM_A4, RM_B1, RM_B2, RM_D1, RM_C1, RM_C2, RM_D2, RM_LINES };
static const uint16_t rm_len[RM_LINES] = {79, 113, 167, 277, 1139, 1409, 2351, 1319, 1151, 3299};
#define RM_SIZE (79 + 113 + 167 + 277 + 1139 + 1409 + 2351 + 1319 + 1151 + 3299)
#define RM_ONE 16384.0f
#define RM_SMEAR .625f
#define RM_DAMP .62f
static PLAT_POOL int16_t rm_buf[RM_SIZE];
static struct {
    uint16_t at[RM_LINES], base[RM_LINES];
    float lp1, lp2, low, held, sway, l, r, l0, r0;
    int odd;
} rm;

static void room_clear(void)
{
    zero_mem(rm_buf, sizeof rm_buf);
    zero_mem(&rm, sizeof rm);
    unsigned base = 0;
    for (unsigned i = 0; i < RM_LINES; ++i) {
        rm.base[i] = (uint16_t)base;
        base += rm_len[i];
    }
}

static inline __attribute__((always_inline)) float rm_tail(unsigned i) { return (float)rm_buf[rm.base[i] + rm.at[i]] * (1.0f / RM_ONE); }

static inline __attribute__((always_inline)) void rm_put(unsigned i, float x)
{
    INNER(x * .5f);
    x *= RM_ONE;
    rm_buf[rm.base[i] + rm.at[i]] = (int16_t)(x > 32767.0f ? 32767.0f : x < -32767.0f ? -32767.0f : x);
    if (++rm.at[i] >= rm_len[i]) rm.at[i] = 0;
}

static inline __attribute__((always_inline)) float rm_allpass(unsigned i, float x, float g)
{
    float d = rm_tail(i), w = x + g * d;
    rm_put(i, w);
    return d - g * w;
}

/* one sample of the room into rm.l and rm.r; keep is how much comes round the loop again */
static inline __attribute__((always_inline)) void room_step(float in, float keep)
{
    rm.held += in;
    rm.odd ^= 1;
    if (rm.odd) {                                /* between two of its samples: half way */
        rm.l = .5f * (rm.l + rm.l0);
        rm.r = .5f * (rm.r + rm.r0);
        return;
    }
    float x = rm.held * .5f;
    rm.held = 0;
    rm.low += .045f * (x - rm.low);              /* nothing under 160 Hz: a room full of bass is only mud */
    x = (x - rm.low) * .5f;
    x = rm_allpass(RM_A1, x, RM_SMEAR);
    x = rm_allpass(RM_A2, x, RM_SMEAR);
    x = rm_allpass(RM_A3, x, RM_SMEAR);
    x = rm_allpass(RM_A4, x, RM_SMEAR);
    rm.sway += .3f * 2.0f * INV_RATE;
    if (rm.sway >= 1.0f) rm.sway -= 1.0f;
    float back = 36.0f * (1.0f + fast_sin_turns_i(rm.sway));     /* the long delay, read up to 3 ms early */
    unsigned whole = (unsigned)back, at = rm.at[RM_D2] + whole;
    float frac = back - (float)whole;
    if (at >= rm_len[RM_D2]) at -= rm_len[RM_D2];
    unsigned next = at + 1u >= rm_len[RM_D2] ? 0 : at + 1u;
    const int16_t *d2 = &rm_buf[rm.base[RM_D2]];
    float around = ((float)d2[at] + ((float)d2[next] - (float)d2[at]) * frac) * (1.0f / RM_ONE);
    float other = rm_tail(RM_D1);

    rm.lp1 += RM_DAMP * (x + around * keep - rm.lp1);
    float y = rm_allpass(RM_B2, rm_allpass(RM_B1, rm.lp1, -RM_SMEAR), RM_SMEAR);
    rm_put(RM_D1, y);
    rm.l0 = y * 2.0f;
    rm.lp2 += RM_DAMP * (x + other * keep - rm.lp2);
    y = rm_allpass(RM_C2, rm_allpass(RM_C1, rm.lp2, RM_SMEAR), -RM_SMEAR);
    rm_put(RM_D2, y);
    rm.r0 = y * 2.0f;
    rm.l = .5f * (rm.l + rm.l0);
    rm.r = .5f * (rm.r + rm.r0);
}

/* The chorus, after Rings' (Emilie Gillet, MIT): two taps a few milliseconds back, swaying against each other. How much of it
   there is depends on who is playing: strings, clouds and ghosts bathe in it, a dog or a drum has none. */
#define CH_SIZE 1024u
static PLAT_POOL int16_t ch_buf[CH_SIZE];
static float ch_amount, ch_want, ch_p1, ch_p2;
static unsigned ch_at;

static float chorus_of(int kind, int idx)
{
    if (kind == SRC_INST)
        return idx == INST_CLOUD ? .9f : idx == INST_JELLY ? .6f : idx == INST_VIOLIN || idx == INST_SAW ? .5f :
               idx == INST_EGUITAR || idx == INST_SCREAM || idx == INST_GUITAR ? .35f : idx == INST_MUSICBOX || idx == INST_PIANO ? .15f : 0;
    if (kind == SRC_SEA)
        return idx == SEA_WHALE || idx == SEA_JELLYFISH ? .6f : 0;
    if (kind == SRC_SPACE)
        return idx == SPACE_PLANET || idx == SPACE_STAR || idx == SPACE_ALIEN ? .5f : 0;
    return kind == SRC_MONSTER && idx == MON_GHOST ? .6f : 0;
}

static inline __attribute__((always_inline)) float ch_read(float back)
{
    unsigned whole = (unsigned)back;
    float a = (float)ch_buf[(ch_at - whole) & (CH_SIZE - 1u)], b = (float)ch_buf[(ch_at - whole - 1u) & (CH_SIZE - 1u)];
    return (a + (b - a) * (back - (float)whole)) * (1.0f / 32767.0f);
}

static inline __attribute__((always_inline)) void chorus_step(float *l, float *r, int st)
{
    float in = st ? .5f * (*l + *r) : *l;
    ch_buf[ch_at & (CH_SIZE - 1u)] = (int16_t)(clip(in) * 32767.0f);
    if (ch_amount > .002f) {
        ch_p1 += .37f * INV_RATE;
        if (ch_p1 >= 1.0f) ch_p1 -= 1.0f;
        ch_p2 += .53f * INV_RATE;
        if (ch_p2 >= 1.0f) ch_p2 -= 1.0f;
        float dry = 1.0f - .4f * ch_amount, wet = .6f * ch_amount;
        *l = *l * dry + (ch_read(520.0f + 170.0f * fast_sin_turns_i(ch_p1)) + ch_read(330.0f + 140.0f * fast_sin_turns_i(ch_p2))) * wet;
        if (st)
            *r = *r * dry + (ch_read(330.0f + 170.0f * fast_sin_turns_i(ch_p1 + .25f)) + ch_read(520.0f + 140.0f * fast_sin_turns_i(ch_p2 + .25f))) * wet;
    }
    ++ch_at;
}

static void chorus_clear(void)
{
    zero_mem(ch_buf, sizeof ch_buf);
    ch_amount = ch_want = 0;
}

/* once a block: it fades to what the voices sounding now want, and stays with the last of them while it rings out */
static int chorus_block(unsigned frames, int sounding)
{
    static float target;
    if (sounding)
        target = ch_want;
    if (ch_amount < .002f && target > 0)
        zero_mem(ch_buf, sizeof ch_buf);
    ch_amount += (target - ch_amount) * fm_minf(1.0f, (float)frames * INV_RATE * 9.0f);
    if (target == 0 && ch_amount < .002f)
        ch_amount = 0;
    return ch_amount > 0;
}

/* The glue, an idea from X0X's master bus: quiet passages come up, loud ones do not, so a lone pony on a tiny speaker is as
   present as a whole band. Two to one above GLUE_FROM, and nothing for what is hardly there: the rain stays far away. */
#define GLUE_FROM .05f
#define GLUE_UP 2.1f
static float glue_env, glue_gain = 1.0f, glue_to = 1.0f;

static inline __attribute__((always_inline)) void glue_step(float *l, float *r, int st, unsigned n)
{
    float a = fm_fabsf(*l);
    if (st && fm_fabsf(*r) > a) a = fm_fabsf(*r);
    glue_env += (a > glue_env ? .004f : .00012f) * (a - glue_env);         /* 6 ms up, 190 ms down */
    if (!(n & 15u)) {
        float g = glue_env > GLUE_FROM ? GLUE_UP * fm_exp2f(-.5f * fm_log2f(glue_env * (1.0f / GLUE_FROM))) : GLUE_UP;
        float here = fm_minf(1.0f, glue_env * 120.0f);
        glue_to = 1.0f + (g - 1.0f) * here;
    }
    glue_gain += .02f * (glue_to - glue_gain);
    *l *= glue_gain;
    if (st) *r *= glue_gain;
}
