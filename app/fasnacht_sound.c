/* Basel Fasnacht: the piccolo, the Guggemusig, the Waggis and the Basel drum. Runs from the flash, through render_far. */

/* The Basel drum by its strokes, as (seconds from the last one, loudness): a slot plays its row, then stops. */
typedef struct { float wait, loud; } Stroke;
static const Stroke basel_strokes[5][6] = {
    {{0, 1}},                                                                      /* one stroke */
    {{0, .4f}, {.034f, 1}},                                                        /* a flam */
    {{0, .45f}, {.05f, .5f}, {.05f, 1}},                                           /* a ruff */
    {{0, .5f}, {.062f, .5f}, {.062f, .6f}, {.062f, .7f}, {.062f, 1}},              /* a five-stroke roll */
    {{0, .5f}},                                                                    /* the long roll: goes on while the key is held */
};
#define ROLL_GAP .043f
#define ROLL_MAX 5.0f

static void render_fasnacht(Voice *v, unsigned frames, float *out_l, float *out_r, int st, float vib, float press,
                            float vel, float gl, float gr, int gate, int cut, float rel_mul, float *t_io, float *rel_io,
                            uint32_t *rng_io)
{
    float t = *t_io, rel = *rel_io, dt0 = v->freq * INV_RATE * vib;
    uint32_t rng = *rng_io;
    if (v->kind == SRC_DRUM) {
        unsigned slot = v->slot, stroke = v->ks_pos;
        float k = v->aux, next = v->env[3], en = v->env[0], et = v->env[1];
        float p0 = v->ph[0], p1 = v->ph[1], lp = v->lp, bp = v->bp;
        float mn = v->mul[0], mt = v->mul[1];
        if (!stroke) {
            mn = fm_expf(-17.0f * INV_RATE);                              /* the snares */
            mt = fm_expf(-24.0f * INV_RATE);                              /* the deep barrel */
        }
        for (unsigned n = 0; n < frames; ++n) {
            next -= INV_RATE;
            if (next <= 0.0f && stroke < 65000u) {
                float loud = 0;
                if (slot == 4u) {
                    if (gate ? t < ROLL_MAX : t < .5f) {
                        loud = (stroke & 1u ? .62f : .74f) * c1_minf(1.0f, .55f + t) * (1.0f + .3f * press);
                        next = ROLL_GAP;
                    }
                } else if (stroke < 6u) {
                    loud = basel_strokes[slot][stroke].loud;
                    next = stroke < 5u ? basel_strokes[slot][stroke + 1u].wait : 1.0f;
                    if (next <= 0.0f) next = 9.0f;
                }
                if (loud > 0.0f) {
                    en = loud;
                    et = loud;
                    ++stroke;
                } else {
                    stroke = 65000u;
                }
            }
            float nz = vrand(&rng), hp = nz - lp - .8f * bp;
            bp += .55f * hp;
            lp += .55f * bp;
            float s = sine_step_fast(&p0, 172.0f * k * INV_RATE * (1.0f + .35f * et)) + .55f * sine_step_fast(&p1, 268.0f * k * INV_RATE);
            float out = (hp * .35f + bp * .8f) * en * .8f + s * et * .75f;
            en *= mn;
            et *= mt;
            if (cut) rel *= .9945f;
            EMIT(n, out);
            t += INV_RATE;
            if (rel < .0005f || (stroke && en < .0008f)) { v->on = 0; break; }
        }
        v->ks_pos = (uint16_t)stroke;
        v->env[3] = next; v->env[0] = en; v->env[1] = et; v->mul[0] = mn; v->mul[1] = mt;
        v->ph[0] = p0; v->ph[1] = p1; v->lp = lp; v->bp = bp;
    } else if (v->idx == INST_PICCOLO) {
        float p0 = v->ph[0], lp = v->lp, e0 = v->env[0], m0 = v->mul[0], d = dt0;
        for (unsigned n = 0; n < frames; ++n) {
            if ((n & 31u) == 0u)
                d = dt0 * (1.0f - .03f * e0 + (t > .15f ? .007f : 0.0f) * fast_sin_turns_i(t * 6.2f));
            float s = sine_step_fast(&p0, d);
            float nz = vrand(&rng);
            lp += .3f * (nz - lp);
            float a = t < .012f ? t * (1.0f / .012f) : 1.0f;
            float x = s + .32f * fast_sin_turns_i(2.0f * p0) + .1f * fast_sin_turns_i(3.0f * p0);
            float out = (x + (nz - lp) * (.05f + .5f * e0)) * a * .5f * (1.0f + .25f * press);
            e0 *= m0;
            if (!gate) rel *= rel_mul;
            if (cut) rel *= .9945f;
            EMIT(n, out);
            t += INV_RATE;
            if (rel < .0005f) { v->on = 0; break; }
        }
        v->ph[0] = p0; v->lp = lp; v->env[0] = e0;
    } else if (v->idx == INST_GUGGE) {
        float p0 = v->ph[0], p1 = v->ph[1], p2 = v->ph[2], p3 = v->ph3, lp = v->lp, lp2 = v->lp2;
        float e0 = v->env[0], m0 = v->mul[0], c = .3f, w = 1.0f;
        for (unsigned n = 0; n < frames; ++n) {
            if ((n & 31u) == 0u) {
                w = fast_exp2_small(-.1f * (t < .07f ? 1.0f - t * (1.0f / .07f) : 0.0f) + .009f * fast_sin_turns_i(t * 4.7f));
                c = .16f + .26f * c1_minf(t * 9.0f, 1.0f) + .14f * press;                  /* the bells open up */
            }
            float s = saw_slow(&p0, dt0 * w * v->env[1]) + .8f * saw_slow(&p1, dt0 * w * v->env[2]) + .7f * saw_slow(&p2, dt0 * .25f);
            lp += c * (s - lp);
            lp2 += c * (lp - lp2);
            float x = lp2 * 1.6f;
            float a = t < .02f ? t * 50.0f : 1.0f;
            float drum = sine_step_fast(&p3, (52.0f + 70.0f * e0 * e0) * INV_RATE) * e0;
            e0 *= m0;
            if (!gate) rel *= rel_mul;
            if (cut) rel *= .9945f;
            EMIT(n, x / (1.0f + c1_fabsf(x)) * a * .62f + drum * .55f);
            t += INV_RATE;
            if (rel < .0005f) { v->on = 0; break; }
        }
        v->ph[0] = p0; v->ph[1] = p1; v->ph[2] = p2; v->ph3 = p3; v->lp = lp; v->lp2 = lp2; v->env[0] = e0;
    } else {                       /* INST_WAGGIS: wa-ga-ga-ga! the mouth opens and shuts six times a second */
        float p0 = v->ph[0], l1 = v->lp, b1 = v->bp, l2 = v->lp2, b2 = v->aux;
        float d = dt0, f1 = .1f, f2 = .3f, a = 0;
        for (unsigned n = 0; n < frames; ++n) {
            if ((n & 15u) == 0u) {
                float u = t * 6.0f;
                u -= (float)(int32_t)u;
                float open = u < .3f ? u * (1.0f / .3f) : 1.0f - (u - .3f) * (1.0f / .7f);
                a = c1_minf(t * 60.0f, 1.0f) * (.25f + .75f * open);
                d = dt0 * fast_exp2_small(.13f * open - .05f + .012f * fast_sin_turns_i(t * 23.0f));
                f1 = 6.2831853f * (420.0f + 560.0f * open) * INV_RATE;
                f2 = 6.2831853f * (1250.0f + 950.0f * open) * INV_RATE;
            }
            float s = saw_slow(&p0, d);
            float h1 = s - l1 - .16f * b1, h2 = s - l2 - .12f * b2;
            b1 += f1 * h1; l1 += f1 * b1;
            b2 += f2 * h2; l2 += f2 * b2;
            float x = b1 * .55f + b2 * .5f;
            if (!gate) rel *= rel_mul;
            if (cut) rel *= .9945f;
            EMIT(n, x / (1.0f + .6f * c1_fabsf(x)) * a * .8f);
            t += INV_RATE;
            if (rel < .0005f) { v->on = 0; break; }
        }
        v->ph[0] = p0; v->lp = l1; v->bp = b1; v->lp2 = l2; v->aux = b2;
    }
    *t_io = t;
    *rel_io = rel;
    *rng_io = rng;
}
