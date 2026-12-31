/* The drums, all of them FM. A drum's body is one sine wave bending another one's phase, with the pitch and the bend falling
   away at their own speeds: that is the knock, then the tone. A second pair, tuned as a drum skin's next ring is, sits on
   top. Snares, hats and cymbals add four more operators bent by one another at ratios that never meet, which is what metal
   sounds like, and noise for the wires. Every hit differs a little from the last, as a hand's does. */
#define DRUM_GAIN 1.0f                  /* into the drums' own channel (sound.c drum_bus) */
#define DRUM_TOP .46f

typedef struct {
    float hz, bend, bend_s;             /* the body: its pitch, how many times higher it starts, and how soon that is gone */
    float level, ring;                  /* how loud, and seconds until little is left of it (26 dB) */
    float ratio, index, index_s;        /* the operator that bends it: how far above, how much (in turns), how long */
    float over, over_ratio, over_s;     /* the skin's or shell's second tone */
    float fizz, fizz_s, tail, tail_s;   /* noise and metal: the hit, and what hangs on after it */
    float metal, metal_hz, hp, lp;      /* how much of it is metal (0 noise, 1 metal), and the band it is kept to */
    float drive, gain, pan;             /* how hard it is pushed, how loud it ends up, and where it stands */
    uint8_t bursts; float gap;          /* a clap is many hands: this many hits, this far apart */
    float soft;                         /* seconds the fizz takes to come: a shaker has no edge */
} FmDrum;

static const FmDrum kits[KIT_COUNT][5] = {
    [KIT_TOY] = {
        /* a round, booming bass drum */
        {.hz = 50, .bend = 3, .bend_s = .075f, .level = 1, .ring = .6f, .ratio = 2, .index = .24f, .index_s = .07f, .fizz = .8f,
         .fizz_s = .018f, .hp = 1800, .lp = 7000, .drive = 2.2f, .gain = 1.05f},
        /* a little snare */
        {.hz = 205, .bend = .7f, .bend_s = .05f, .level = .6f, .ring = .17f, .ratio = 1.59f, .index = .2f, .index_s = .06f,
         .over = .4f, .over_ratio = 1.75f, .over_s = .11f, .fizz = .8f, .fizz_s = .13f, .tail = .12f, .tail_s = .24f,
         .hp = 1500, .lp = 11000, .drive = 1.4f, .gain = 1.47f, .pan = .1f},
        /* a deep tom */
        {.hz = 84, .bend = .9f, .bend_s = .22f, .level = 1, .ring = .6f, .ratio = 1.5f, .index = .2f, .index_s = .12f,
         .over = .35f, .over_ratio = 1.59f, .over_s = .25f, .fizz = .6f, .fizz_s = .02f, .hp = 900, .lp = 6000, .drive = 1.6f,
         .gain = .982f, .pan = -.3f},
        /* a high tom that pops */
        {.hz = 262, .bend = 1.1f, .bend_s = .09f, .level = 1, .ring = .3f, .ratio = 1.41f, .index = .26f, .index_s = .09f,
         .over = .4f, .over_ratio = 1.59f, .over_s = .16f, .fizz = .6f, .fizz_s = .015f, .hp = 1500, .lp = 8000, .drive = 1.3f,
         .gain = 1.002f, .pan = .35f},
        /* a splash */
        {.fizz = .6f, .fizz_s = .35f, .tail = .4f, .tail_s = 1.3f, .metal = .65f, .metal_hz = 2100, .hp = 2600, .lp = 13000,
         .drive = 1, .gain = .985f, .pan = -.4f},
    },
    [KIT_BONGO] = {
        /* the big one */
        {.hz = 196, .bend = .18f, .bend_s = .05f, .level = 1, .ring = .36f, .ratio = 1.59f, .index = .26f, .index_s = .06f,
         .over = .55f, .over_ratio = 2.14f, .over_s = .14f, .fizz = .9f, .fizz_s = .018f, .hp = 1000, .lp = 6500, .drive = 1.2f,
         .gain = 1.057f},
        /* the small one */
        {.hz = 294, .bend = .18f, .bend_s = .04f, .level = 1, .ring = .26f, .ratio = 1.59f, .index = .28f, .index_s = .05f,
         .over = .55f, .over_ratio = 2.14f, .over_s = .12f, .fizz = 1, .fizz_s = .015f, .hp = 1300, .lp = 8000, .drive = 1.2f,
         .gain = 1.081f, .pan = .1f},
        /* its rim */
        {.hz = 440, .bend = .12f, .bend_s = .03f, .level = .9f, .ring = .17f, .ratio = 1.72f, .index = .24f, .index_s = .035f,
         .over = .6f, .over_ratio = 2.4f, .over_s = .09f, .fizz = 1.2f, .fizz_s = .016f, .hp = 1600, .lp = 9500, .drive = 1.3f,
         .gain = 1.21f, .pan = -.3f},
        /* a cowbell */
        {.hz = 562, .level = .8f, .ring = .34f, .ratio = 1.504f, .index = .13f, .index_s = .3f, .over = .8f,
         .over_ratio = 1.504f, .over_s = .42f, .fizz = .2f, .fizz_s = .012f, .hp = 2500, .lp = 9000, .drive = 1.6f,
         .gain = .723f, .pan = .35f},
        /* a shaker */
        {.fizz = .8f, .fizz_s = .13f, .tail = .12f, .tail_s = .2f, .metal = .35f, .metal_hz = 3700, .hp = 4200, .lp = 13000,
         .drive = 1, .gain = 1.958f, .pan = -.4f, .soft = .014f},
    },
    [KIT_POTS] = {
        /* a big pot */
        {.hz = 174, .bend = .03f, .bend_s = .03f, .level = .8f, .ring = 1.1f, .ratio = 2.76f, .index = .24f, .index_s = .35f,
         .over = .5f, .over_ratio = 2.42f, .over_s = .6f, .fizz = .4f, .fizz_s = .02f, .hp = 1200, .lp = 7000, .drive = 1.2f,
         .gain = .835f},
        /* a saucepan */
        {.hz = 418, .bend = .02f, .bend_s = .02f, .level = .8f, .ring = .75f, .ratio = 1.414f, .index = .3f, .index_s = .3f,
         .over = .45f, .over_ratio = 2.76f, .over_s = .4f, .fizz = .4f, .fizz_s = .016f, .hp = 2000, .lp = 9000, .drive = 1.2f,
         .gain = .801f, .pan = .1f},
        /* two lids */
        {.fizz = .7f, .fizz_s = .3f, .tail = .45f, .tail_s = 1.5f, .metal = .9f, .metal_hz = 940, .hp = 700, .lp = 11000,
         .drive = 1, .gain = .618f, .pan = -.3f},
        /* a spoon on a glass */
        {.hz = 2350, .level = .7f, .ring = .7f, .ratio = 1.414f, .index = .16f, .index_s = .12f, .over = .35f,
         .over_ratio = 2.32f, .over_s = .4f, .fizz = .15f, .fizz_s = .006f, .hp = 4000, .lp = 14000, .drive = 1, .gain = .37f,
         .pan = .35f},
        /* a wooden spoon on the table */
        {.hz = 940, .bend = .15f, .bend_s = .012f, .level = 1, .ring = .085f, .ratio = 1.47f, .index = .26f, .index_s = .03f,
         .over = .4f, .over_ratio = 2.3f, .over_s = .05f, .fizz = .4f, .fizz_s = .01f, .hp = 1200, .lp = 8000, .drive = 1.4f,
         .gain = 1.421f, .pan = -.4f},
    },
    [KIT_BODY] = {
        /* a stamp */
        {.hz = 68, .bend = 1.6f, .bend_s = .05f, .level = 1, .ring = .26f, .ratio = 1.4f, .index = .3f, .index_s = .05f,
         .fizz = 1.2f, .fizz_s = .05f, .hp = 150, .lp = 1800, .drive = 1.8f, .gain = 1.251f},
        /* hands clapping */
        {.fizz = .95f, .fizz_s = .075f, .tail = .3f, .tail_s = .22f, .hp = 750, .lp = 4200, .drive = 1, .gain = 1.553f,
         .pan = .1f, .bursts = 3, .gap = .0115f},
        /* fingers snapping */
        {.hz = 1900, .bend = .2f, .bend_s = .01f, .level = .5f, .ring = .045f, .ratio = 1.41f, .index = .2f, .index_s = .02f,
         .fizz = 1, .fizz_s = .04f, .tail = .08f, .tail_s = .14f, .hp = 1500, .lp = 7500, .drive = 1, .gain = 1.574f,
         .pan = -.3f},
        /* a finger popping out of a cheek */
        {.hz = 640, .bend = -.62f, .bend_s = .055f, .level = 1, .ring = .12f, .ratio = 1, .index = .08f, .index_s = .05f,
         .fizz = .2f, .fizz_s = .012f, .hp = 700, .lp = 4000, .drive = 1.2f, .gain = 1.388f, .pan = .35f},
        /* a tongue clicking */
        {.hz = 1120, .bend = .9f, .bend_s = .022f, .level = 1, .ring = .07f, .ratio = 1.5f, .index = .14f, .index_s = .02f,
         .fizz = .3f, .fizz_s = .008f, .hp = 1500, .lp = 7000, .drive = 1.2f, .gain = 1.414f, .pan = -.4f},
    },
    [KIT_ROCK] = {
        /* bass drum */
        {.hz = 55, .bend = 3.6f, .bend_s = .05f, .level = 1, .ring = .3f, .ratio = 1.5f, .index = .42f, .index_s = .05f,
         .over = .3f, .over_ratio = 1.9f, .over_s = .14f, .fizz = 1.5f, .fizz_s = .022f, .hp = 1700, .lp = 7500, .drive = 2.8f,
         .gain = 1.402f},
        /* snare drum */
        {.hz = 188, .bend = .6f, .bend_s = .04f, .level = .62f, .ring = .19f, .ratio = 1.59f, .index = .26f, .index_s = .07f,
         .over = .45f, .over_ratio = 1.78f, .over_s = .14f, .fizz = 1.15f, .fizz_s = .12f, .tail = .32f, .tail_s = .27f,
         .hp = 1050, .lp = 10500, .drive = 1.7f, .gain = 1.091f, .pan = .1f},
        /* hi-hat */
        {.fizz = .85f, .fizz_s = .075f, .tail = .1f, .tail_s = .17f, .metal = .75f, .metal_hz = 2850, .hp = 5600, .lp = 16000,
         .drive = 1, .gain = 2.444f, .pan = -.3f},
        /* tom */
        {.hz = 104, .bend = .7f, .bend_s = .15f, .level = 1, .ring = .5f, .ratio = 1.5f, .index = .3f, .index_s = .1f,
         .over = .45f, .over_ratio = 1.59f, .over_s = .28f, .fizz = .9f, .fizz_s = .03f, .hp = 900, .lp = 6000, .drive = 1.7f,
         .gain = .986f, .pan = .35f},
        /* crash */
        {.fizz = .55f, .fizz_s = .5f, .tail = .5f, .tail_s = 2.2f, .metal = .6f, .metal_hz = 1730, .hp = 1900, .lp = 12500,
         .drive = 1, .gain = 1.008f, .pan = -.4f},
    },
    [KIT_MARCH] = {
        /* the big drum */
        {.hz = 56, .bend = .8f, .bend_s = .11f, .level = 1, .ring = .95f, .ratio = 1.59f, .index = .26f, .index_s = .12f,
         .over = .5f, .over_ratio = 1.59f, .over_s = .45f, .fizz = 1.2f, .fizz_s = .04f, .hp = 140, .lp = 1500, .drive = 1.7f,
         .gain = 1.044f},
        /* a field drum */
        {.hz = 248, .bend = .3f, .bend_s = .03f, .level = .5f, .ring = .13f, .ratio = 1.72f, .index = .24f, .index_s = .05f,
         .over = .4f, .over_ratio = 1.7f, .over_s = .1f, .fizz = 1.2f, .fizz_s = .09f, .tail = .4f, .tail_s = .21f, .hp = 1500,
         .lp = 12000, .drive = 1.6f, .gain = 1.227f, .pan = .1f},
        /* its rim */
        {.hz = 1380, .bend = .1f, .bend_s = .01f, .level = 1, .ring = .075f, .ratio = 1.47f, .index = .26f, .index_s = .03f,
         .over = .4f, .over_ratio = 2.1f, .over_s = .05f, .fizz = .6f, .fizz_s = .014f, .hp = 2000, .lp = 11000, .drive = 1.4f,
         .gain = 1.307f, .pan = -.3f},
        /* cymbals */
        {.fizz = .5f, .fizz_s = .45f, .tail = .55f, .tail_s = 1.8f, .metal = .7f, .metal_hz = 1240, .hp = 1300, .lp = 11500,
         .drive = 1, .gain = .867f, .pan = .35f, .soft = .004f},
        /* a triangle */
        {.hz = 2480, .level = .55f, .ring = 2.3f, .ratio = 2.41f, .index = .12f, .index_s = .6f, .over = .4f,
         .over_ratio = 2.137f, .over_s = 1.6f, .fizz = .2f, .fizz_s = .006f, .hp = 5000, .lp = 15000, .drive = 1, .gain = .295f,
         .pan = -.4f},
    },
    [KIT_LATIN] = {
        /* the low conga */
        {.hz = 122, .bend = .16f, .bend_s = .06f, .level = 1, .ring = .48f, .ratio = 1.59f, .index = .24f, .index_s = .07f,
         .over = .5f, .over_ratio = 2.14f, .over_s = .18f, .fizz = .8f, .fizz_s = .02f, .hp = 700, .lp = 5000, .drive = 1.5f,
         .gain = .976f},
        /* the high conga, slapped */
        {.hz = 236, .bend = .14f, .bend_s = .03f, .level = .7f, .ring = .2f, .ratio = 1.72f, .index = .3f, .index_s = .04f,
         .over = .5f, .over_ratio = 2.3f, .over_s = .11f, .fizz = .95f, .fizz_s = .03f, .hp = 1000, .lp = 8000, .drive = 1.7f,
         .gain = 1.391f, .pan = .1f},
        /* a cowbell */
        {.hz = 540, .level = .8f, .ring = .42f, .ratio = 1.48f, .index = .17f, .index_s = .3f, .over = .85f,
         .over_ratio = 1.48f, .over_s = .5f, .fizz = .25f, .fizz_s = .012f, .hp = 2500, .lp = 10000, .drive = 2, .gain = .698f,
         .pan = -.3f},
        /* a shaker */
        {.fizz = .8f, .fizz_s = .13f, .tail = .12f, .tail_s = .2f, .metal = .35f, .metal_hz = 3700, .hp = 4200, .lp = 13000,
         .drive = 1, .gain = 1.989f, .pan = .35f, .soft = .014f},
        /* a tambourine */
        {.fizz = .7f, .fizz_s = .07f, .tail = .4f, .tail_s = .38f, .metal = .85f, .metal_hz = 3650, .hp = 4600, .lp = 15500,
         .drive = 1, .gain = 1.406f, .pan = -.4f, .bursts = 2, .gap = .021f},
    },
    [KIT_BASEL] = {[0 ... 4] =
        /* deep, with loose snares; how it is struck is below */
        {.hz = 138, .bend = .4f, .bend_s = .04f, .level = .7f, .ring = .26f, .ratio = 1.59f, .index = .22f, .index_s = .06f,
         .over = .4f, .over_ratio = 1.72f, .over_s = .16f, .fizz = .8f, .fizz_s = .1f, .tail = .25f, .tail_s = .22f, .hp = 1100,
         .lp = 9500, .drive = 1.7f, .gain = 1.163f}},
};

/* The Basel drum by its strokes, as (seconds from the last one, loudness): a key plays its row, then stops. */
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

typedef struct {
    uint32_t p0, p1, p2, q1, q2, q3, q4;                           /* the operators' phases: a turn is 2^32, so they wrap by themselves */
    float e_ring, e_bend, e_index, e_over, e_fizz, e_tail;         /* envelopes, and what each is multiplied by every sample */
    float m_ring, m_bend, m_index, m_over, m_fizz, m_tail;
    float hz, bend, level, ratio, index, over, over_ratio, fizz, tail, metal, metal_hz, drive, back, soft, since;
    float c_hp, c_lp, h1, h2, lp, life, gap, next;
    uint8_t bursts, basel, stroke;
} Fm;
static Fm fm_state[VOICE_COUNT];

static float fm_fall(float seconds) { return seconds > 0 ? fm_expf(-3.0f * INV_RATE / seconds) : 0; }

/* a stick comes down: loud 0..1, and a hard hit is a bright one */
static inline __attribute__((always_inline)) void fm_strike(Fm *s, float loud, float luck)
{
    s->e_ring = s->e_over = s->e_fizz = s->e_tail = loud;
    s->e_bend = loud * (1.0f + .08f * luck);
    s->e_index = loud * (1.0f + .12f * luck);
    s->since = 0;
}

static void drum_hit(Voice *v, unsigned index, float pitch)
{
    const FmDrum *d = &kits[v->idx][v->slot];
    Fm *s = &fm_state[index];
    float a = vrand(&v->rng), b = vrand(&v->rng), hard = .55f + .45f * fm_minf(v->vel, 1.0f);
    *s = (Fm){.hz = d->hz * pitch * (1.0f + .012f * a), .bend = d->bend, .level = d->level, .ratio = d->ratio * (1.0f + .01f * b),
              .index = d->index * hard, .over = d->over, .over_ratio = d->over_ratio, .fizz = d->fizz, .tail = d->tail,
              .metal = d->metal, .metal_hz = d->metal_hz * pitch * (1.0f + .02f * b), .drive = d->drive,
              .back = d->gain / (d->drive > 1.0f ? .5f + .5f * d->drive : 1.0f), .soft = d->soft, .gap = d->gap, .next = d->gap, .bursts = d->bursts};
    s->m_ring = fm_fall(d->ring);
    s->m_bend = fm_fall(d->bend_s);
    s->m_index = fm_fall(d->index_s);
    s->m_over = fm_fall(d->over_s);
    s->m_fizz = fm_fall(d->fizz_s);
    s->m_tail = fm_fall(d->tail_s);
    s->c_hp = 1.0f - fm_expf(-6.2831853f * d->hp * INV_RATE);
    s->c_lp = 1.0f - fm_expf(-6.2831853f * d->lp * hard * INV_RATE);
    s->q2 = 0x4CCCCCCCu + (uint32_t)(int32_t)(a * 8e8f);
    s->q4 = 0x99999999u + (uint32_t)(int32_t)(b * 8e8f);
    s->life = fm_maxf(fm_maxf(d->ring, d->over_s), fm_maxf(d->fizz_s, d->tail > 0 ? d->tail_s : 0)) * 2.3f + (float)d->bursts * d->gap + .02f;
    if (v->idx == KIT_BASEL) {
        s->basel = (uint8_t)(v->slot + 1u);
        s->life = ROLL_MAX + 1.0f;
        s->next = 0;
    } else {
        fm_strike(s, 1.0f, a);
    }
    if (v->pan == 0)
        v->pan = d->pan;
}

/* the drummer's hands: when the next stroke of a rudiment falls, and when there is none, when to stop */
static inline __attribute__((always_inline)) void fm_rudiment(Fm *s, uint32_t *rng, int gate, float press, float t)
{
    s->next -= INV_RATE;
    if (s->next > 0)
        return;
    unsigned row = s->basel - 1u, n = s->stroke;
    if (row == 4u) {
        if (gate ? t < ROLL_MAX : t < .5f) {
            fm_strike(s, (n & 1u ? .6f : .74f) * c1_minf(1.0f, .55f + t) * (1.0f + .3f * press), vrand(rng));
            s->next = ROLL_GAP * (1.0f + .06f * vrand(rng));
            s->stroke ^= 1u;
            return;
        }
    } else if (n < 6u && basel_strokes[row][n].loud > 0) {
        fm_strike(s, basel_strokes[row][n].loud, vrand(rng));
        s->stroke = (uint8_t)(n + 1u);
        s->next = n + 1u < 6u && basel_strokes[row][n + 1u].loud > 0 ? basel_strokes[row][n + 1u].wait : 0;
        if (s->next > 0)
            return;
    }
    s->next = 1000.0f;                                       /* the last one rings out */
    s->life = t + .4f;
}

static inline __attribute__((always_inline)) float fm_sin(uint32_t p)
{
    float a = sin_lut[p >> 23];
    return a + (sin_lut[(p >> 23) + 1u] - a) * (float)(p & 0x7FFFFFu) * (1.0f / 8388608.0f);
}

/* turns, less than one either way, as a phase */
static inline __attribute__((always_inline)) uint32_t fm_ph(float turns) { return (uint32_t)(int32_t)(turns * 2147483000.0f) << 1; }

/* one sample of a drum; k is a sample's length, stretched by whatever bends the pitch */
static inline __attribute__((always_inline)) float fm_sample(Fm *s, float k, uint32_t *rng, int gate, float press, float t)
{
    if (s->basel)
        fm_rudiment(s, rng, gate, press, t);
    float body = 0, skin = 0;
    float dt = s->hz * k * (1.0f + s->bend * s->e_bend);
    if (s->level > 0 && s->e_ring > 1e-4f) {
        float bend = s->index * s->e_index, by = fm_sin(s->p1);
        body = fm_sin(s->p0 + fm_ph(bend * by)) * s->e_ring * s->level;
        s->p0 += fm_ph(dt);
        s->p1 += fm_ph(dt * s->ratio);
        if (s->over > 0 && s->e_over > 1e-4f) {
            body += fm_sin(s->p2 + fm_ph(.5f * bend * by)) * s->e_over * s->over;
            s->p2 += fm_ph(dt * s->over_ratio);
        }
        float edge = s->since * (1.0f / .0006f);             /* from nothing in half a millisecond: a hit, not a click */
        if (edge < 1.0f && !s->basel) body *= edge;
    }
    float hit = s->fizz * s->e_fizz + s->tail * s->e_tail;
    if (hit > 1e-4f) {
        float nz = vrand(rng), x = nz * (1.0f - s->metal);
        if (s->metal > 0) {
            float m = s->metal_hz * k, low = fm_sin(s->q3);
            float a = fm_sin(s->q1 + fm_ph(.6f * fm_sin(s->q2 + fm_ph(.45f * low)) + .16f * nz));     /* rough: a clean one whistles */
            float b = fm_sin(s->q4 + fm_ph(.5f * low + .3f * a));
            x += (.45f * a + .45f * b + .7f * a * b) * s->metal;
            s->q1 += fm_ph(m);
            s->q2 += fm_ph(m * 1.4836f);
            s->q3 += fm_ph(m * 2.0912f);
            s->q4 += fm_ph(m * 2.5713f);
        }
        if (s->soft > 0 && s->since < s->soft)
            hit *= s->since / s->soft;
        x *= hit;
        s->h1 += s->c_hp * (x - s->h1);
        x -= s->h1;
        s->h2 += s->c_hp * (x - s->h2);
        x -= s->h2;
        s->lp += s->c_lp * (x - s->lp);
        skin = s->lp;
    }
    s->since += INV_RATE;
    if (s->bursts) {
        s->next -= INV_RATE;
        if (s->next <= 0) {
            s->next = s->gap * (1.0f + .25f * vrand(rng));
            s->e_fizz = 1.0f;
            --s->bursts;
        }
    }
    if (s->level > 0) {
        s->e_ring *= s->m_ring;
        s->e_bend *= s->m_bend;
        s->e_index *= s->m_index;
        s->e_over *= s->m_over;
    }
    s->e_fizz *= s->m_fizz;
    s->e_tail *= s->m_tail;
    float out = body * s->drive;
    if (s->drive > 1.0f)
        out = out / (1.0f + .5f * c1_fabsf(out));
    return (out + skin * (s->drive > 1.0f ? .5f + .5f * s->drive : 1.0f)) * s->back;
}
