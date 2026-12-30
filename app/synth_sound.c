/* The analog synths: five voices like the ones in the old machines, oscillators into a resonant low-pass filter.
   They run from the flash, through render_far. Pressing a held key harder opens the filter. */

/* A two-pole filter that is stable at any cutoff and resonance (trapezoidal integrators). damp is 1/Q. */
typedef struct { float a1, a2, a3; } Filter;

static inline __attribute__((always_inline)) Filter filter_at(float hz, float damp)
{
    float w = 3.14159265f * c1_minf(hz, 13000.0f) * INV_RATE, g = w * (1.0f + w * w * (.33333f + w * w * .13333f));    /* tan */
    float a1 = 1.0f / (1.0f + g * (g + damp));
    return (Filter){a1, g * a1, g * g * a1};
}

/* one sample through it; s1 and s2 are what it remembers */
static inline __attribute__((always_inline)) float filter_step(const Filter *f, float *s1, float *s2, float x)
{
    float v3 = x - *s2, v1 = f->a1 * *s1 + f->a2 * v3, v2 = *s2 + f->a2 * *s1 + f->a3 * v3;
    *s1 = 2.0f * v1 - *s1;
    *s2 = 2.0f * v2 - *s2;
    return v2;
}

static void synth_note_on(Voice *v)
{
    v->env[0] = 1.0f;                        /* env[0] opens the filter, env[1] is the loudness of what does not hold */
    v->env[1] = 1.0f;
    for (unsigned i = 0; i < 3; ++i)
        v->ph[i] = .5f + .49f * vrand(&v->rng);     /* analog oscillators never start together */
    switch (v->idx) {
    case INST_SAW:
        v->mul[0] = fm_expf(-4.5f * INV_RATE);
        v->rel_mul = release_step(.3f);
        break;
    case INST_ACID:
        v->freq *= .5f;
        v->mul[0] = fm_expf(-8.0f * INV_RATE);
        v->rel_mul = release_step(.12f);
        break;
    case INST_CLOUD:
        v->rel_mul = release_step(1.4f);
        break;
    case INST_SCREAM:
        v->ph[0] = 0;
        v->mul[0] = fm_expf(-3.0f * INV_RATE);
        v->rel_mul = release_step(.2f);
        break;
    default:   /* INST_JELLY */
        v->rel_mul = release_step(.35f);
        break;
    }
}

static void render_synth(Voice *v, unsigned frames, float *out_l, float *out_r, int st, float vib, float press,
                         float vel, float gl, float gr, int gate, int cut, float rel_mul, float *t_io, float *rel_io,
                         uint32_t *rng_io)
{
    float t = *t_io, rel = *rel_io, dt0 = v->freq * INV_RATE * vib, hz = v->freq * vib;
    float p0 = v->ph[0], p1 = v->ph[1], p2 = v->ph[2], s1 = v->bp, s2 = v->lp, s3 = v->aux, s4 = v->lp2;
    float e0 = v->env[0], m0 = v->mul[0];
    int kind = v->idx;
    Filter f = {0, 0, 0}, f2 = {0, 0, 0};
    float a = 0, b = 0;
    for (unsigned n = 0; n < frames; ++n) {
        float out;
        int again = (n & 31u) == 0u;                     /* the slow parts, every 32 samples */
        if (kind == INST_SAW) {                          /* two saws a hair apart and one an octave below: big and brassy */
            if (again)
                f = filter_at(350.0f + hz * 1.5f + (3400.0f + 3500.0f * press) * e0 + 2600.0f * press, .55f);
            float s = saw_slow(&p0, dt0 * 1.0045f) + saw_slow(&p1, dt0 * .9955f) + .8f * saw_slow(&p2, dt0 * .5f);
            out = filter_step(&f, &s1, &s2, s) * c1_minf(t * 200.0f, 1.0f) * (.72f + .28f * e0) * .4f;
        } else if (kind == INST_ACID) {                  /* one saw, a filter close to singing, and a little too much gain */
            if (again) {
                f = filter_at(160.0f + hz * .9f + (3000.0f + 2500.0f * press) * e0 * e0 + 1800.0f * press, .13f);
                f2 = filter_at(700.0f + hz * 2.0f + 5200.0f * e0 + 3000.0f * press, 1.2f);
            }
            float s = filter_step(&f, &s1, &s2, saw_slow(&p0, dt0) * .7f);
            s = s * 1.7f / (1.0f + .9f * c1_fabsf(s));
            out = filter_step(&f2, &s3, &s4, s) * c1_minf(t * 330.0f, 1.0f) * .5f;
        } else if (kind == INST_CLOUD) {                 /* three saws drifting apart, a slow swell, a long goodbye */
            if (again) {
                f = filter_at(500.0f + hz * 1.6f + 420.0f * fast_sin_turns_i(t * .31f) * c1_minf(t, 1.0f) + 2400.0f * press, .9f);
                a = c1_minf(t * 3.6f, 1.0f);
                a = a * (2.0f - a);
                b = .0035f * fast_sin_turns_i(t * .43f);
            }
            float s = saw_slow(&p0, dt0 * (1.006f + b)) + saw_slow(&p1, dt0 * (.994f - b)) + .7f * saw_slow(&p2, dt0 * 2.003f);
            out = filter_step(&f, &s1, &s2, s) * a * .42f;
        } else if (kind == INST_SCREAM) {                /* oscillator sync: a fast wave restarted by a slow one, sweeping */
            if (again) {
                a = 1.3f + 3.6f * e0 + 2.2f * press + .5f * fast_sin_turns_i(t * 5.2f) * c1_minf(t * 1.5f, 1.0f);
                b = dt0 * (1.0f + .006f * fast_sin_turns_i(t * 5.2f) * c1_minf(t * 2.0f, 1.0f));
            }
            float w = 1.0f - p0, s = fast_sin_turns_i(p0 * a) * w * 2.6f + .35f * fast_sin_turns_i(p0 * a * 2.0f) * w;
            p0 += b;
            if (p0 >= 1.0f) p0 -= 1.0f;
            s = s / (1.0f + .7f * c1_fabsf(s));
            out = (s + .3f * saw_slow(&p1, dt0 * .5f)) * c1_minf(t * 200.0f, 1.0f) * (.6f + .4f * e0) * .6f;
        } else {                                         /* INST_JELLY: a square whose sides wobble, in a filter that wobbles */
            if (again) {
                float u = fast_sin_turns_i(t * (3.5f + 5.0f * press) - .25f);
                f = filter_at(240.0f + hz * .8f + 1500.0f * (1.0f + u) * (.65f + .35f * u), .3f);
                a = .5f + .3f * fast_sin_turns_i(t * .9f);          /* how wide the square is */
            }
            float q = p0 + a;
            if (q >= 1.0f) q -= 1.0f;
            float s = saw_slow(&q, dt0) - saw_slow(&p0, dt0) + .8f * fast_sin_turns_i(p1);
            p1 += dt0 * .5f;
            if (p1 >= 1.0f) p1 -= 1.0f;
            out = filter_step(&f, &s1, &s2, s) * c1_minf(t * 200.0f, 1.0f) * .4f;
        }
        e0 *= m0;
        if (!gate) rel *= rel_mul;
        if (cut) rel *= .9945f;
        EMIT(n, out);
        t += INV_RATE;
        if (rel < .0005f) { v->on = 0; break; }
    }
    v->ph[0] = p0; v->ph[1] = p1; v->ph[2] = p2;
    v->bp = s1; v->lp = s2; v->aux = s3; v->lp2 = s4;
    v->env[0] = e0 > 1e-6f ? e0 : 0;
    *t_io = t;
    *rel_io = rel;
    (void)rng_io;
}

/* GLO's four knobs: the whole sound goes through one more analog synth. They are one chain, so each gives the next
   more to chew on:
     KNOB1 detune    a second copy of everything: a hair off (thick), a quarter tone (seasick), at last a fifth up
     KNOB2 feedback  the filter's output back into its input, driven harder: warm, fuzzy, growling, and howling where the cutoff is
     KNOB3 cutoff    a four-pole low-pass, from under a blanket to wide open. Feedback makes it ring
     KNOB4 wobble    moves the cutoff by itself, further, then faster
   It works on the sound scaled to one loudness and scales it back, so a soft pony growls as well as a loud drum,
   and a howl dies away with whatever set it off. */
#define SHIFT_SIZE 2048u
#define SHIFT_GRAIN 1536.0f
#define HOWL_SIZE 256u
#define HOWL_DELAY 181u           /* 4 ms: a growl, whose overtones come and go as the cutoff moves */
static PLAT_POOL float shift_buf[SHIFT_SIZE];
static PLAT_POOL float howl_buf[2][HOWL_SIZE];
static struct {
    float wet, env, knob[SYNTH_KNOBS], lfo, grain, s[2][4], dull[2];
    unsigned at;
    /* worked out every 16 samples */
    Filter f1, f2;
    float drive, howl, level, leak;
    /* and every block */
    float copy, grain_step, wob_depth, wob_step;
} sy;

static void synth_clear(void)
{
    zero_mem(&sy, sizeof sy);
    zero_mem(shift_buf, sizeof shift_buf);
    zero_mem(howl_buf, sizeof howl_buf);
}

/* once per block: 1 while GLO's synth is heard */
static int synth_block(unsigned frames)
{
    if (!synth_on && sy.wet == 0)
        return 0;
    float dt = (float)frames * INV_RATE;
    if (sy.wet == 0) {                                 /* just switched on: the knobs start where they stand */
        synth_clear();
        for (unsigned i = 0; i < SYNTH_KNOBS; ++i)
            sy.knob[i] = (float)synth_knob[i] * .01f;
    }
    sy.wet += ((synth_on ? 1.0f : 0.0f) - sy.wet) * fm_minf(1.0f, dt * 18.0f);
    if (!synth_on && sy.wet < .002f) {
        sy.wet = 0;
        return 0;
    }
    for (unsigned i = 0; i < SYNTH_KNOBS; ++i)
        sy.knob[i] += ((float)synth_knob[i] * .01f - sy.knob[i]) * fm_minf(1.0f, dt * 22.0f);
    for (unsigned c = 0; c < 2; ++c)
        for (unsigned i = 0; i < 4; ++i)
            if (fm_fabsf(sy.s[c][i]) < 1e-9f) sy.s[c][i] = 0;
    float d = sy.knob[SYNTH_DETUNE], f = sy.knob[SYNTH_FEEDBACK], w = sy.knob[SYNTH_WOBBLE];
    sy.copy = fm_minf(1.0f, d * 6.0f);
    sy.grain_step = (fm_exp2f((.3f * d + 6.7f * d * d * d * d) * (1.0f / 12.0f)) - 1.0f) * (1.0f / SHIFT_GRAIN);
    sy.drive = .6f + 22.0f * f * f;
    sy.howl = -1.25f * f;                                  /* upside down, so that it growls (115 Hz and up) and never sticks */
    sy.wob_depth = fm_minf(1.0f, w * 3.0f);
    sy.wob_step = .5f * fm_exp2f(4.3f * w) * INV_RATE;            /* half a turn a second to ten */
    return 1;
}

static inline __attribute__((always_inline)) float shift_read(float grain)
{
    float back = grain * SHIFT_GRAIN + 1.0f;
    unsigned whole = (unsigned)back;
    float frac = back - (float)whole;
    float a = shift_buf[(sy.at - whole) & (SHIFT_SIZE - 1u)], b = shift_buf[(sy.at - whole - 1u) & (SHIFT_SIZE - 1u)];
    return a + (b - a) * frac;
}

static inline __attribute__((always_inline)) float synth_side(unsigned c, float in, float x, float inv)
{
    float *s = sy.s[c];
    float v = x * inv * sy.drive + sy.howl * howl_buf[c][(sy.at - HOWL_DELAY) & (HOWL_SIZE - 1u)];
    v = v / (1.0f + .6f * c1_fabsf(v));
    float raw = v;
    v = filter_step(&sy.f1, &s[0], &s[1], v);
    v = v / (1.0f + .3f * c1_fabsf(v));                   /* the ringing leans against this, as in a real one */
    sy.dull[c] += .28f * (v - sy.dull[c]);                /* only the low part comes round again */
    howl_buf[c][sy.at & (HOWL_SIZE - 1u)] = sy.dull[c];
    v = (filter_step(&sy.f2, &s[2], &s[3], v) + raw * sy.leak) * sy.level * sy.env;
    return in + (v - in) * sy.wet;
}

static inline __attribute__((always_inline)) void synth_step(float *yl, float *yr, int st)
{
    if (!(sy.at & 15u)) {
        float d = sy.wob_depth * 3.0f, c = sy.knob[SYNTH_CUTOFF], top = c * 5.3f;            /* 290 Hz to 11 kHz */
        if (top < d) top = d;                             /* the wobble always has room to move */
        sy.lfo += sy.wob_step * 16.0f;
        if (sy.lfo >= 1.0f) sy.lfo -= 1.0f;
        float hz = 290.0f * fm_exp2f(top - d * (.5f + .5f * fast_sin_turns_i(sy.lfo)));
        float k = 1.0f - sy.knob[SYNTH_FEEDBACK];
        float shrill = hz > 2200.0f ? c1_minf((hz - 2200.0f) * (1.0f / 3000.0f), 1.0f) : 0;
        sy.f1 = filter_at(hz, .17f + .7f * k * k + .8f * shrill);        /* it rings low and in the middle, never as a whistle */
        sy.leak = .14f * (1.0f - c);                      /* right down it is a thick blanket, not silence */
        sy.level = 12.5f / (9.7f + sy.drive) * (1.0f + 1.2f * (1.0f - c) * (1.0f - c));
        sy.f2 = filter_at(hz * 1.25f, 1.1f);
    }
    float in = st ? .5f * (*yl + *yr) : *yl, a = c1_fabsf(in);
    sy.env += (a > sy.env ? .02f : .00008f) * (a - sy.env);
    shift_buf[sy.at & (SHIFT_SIZE - 1u)] = in;
    float copy = 0, norm = 1.0f;
    if (sy.copy > 0) {
        float g = sy.grain - sy.grain_step;
        if (g < 0) g += 1.0f;
        sy.grain = g;
        float h = g < .5f ? g + .5f : g - .5f, fade = 1.0f - c1_fabsf(2.0f * g - 1.0f);
        copy = (shift_read(g) * fade + shift_read(h) * (1.0f - fade)) * sy.copy;
        norm = 1.0f / (1.0f + .4f * sy.copy);
    }
    float inv = 1.0f / (sy.env + 3e-4f);
    *yl = synth_side(0, *yl, (*yl + copy) * norm, inv);
    if (st) *yr = synth_side(1, *yr, (*yr - copy) * norm, inv);     /* the copy leans apart in headphones */
    ++sy.at;
}
