/* The favourites, side-on and whole, walking left: pony, rhino, lion, hippo and giraffe, and the dinosaurs.
   Local units as in characters.c: feet on y = 0, up is negative; about 190 wide, 130 tall. */

static const char *const dino_names[DINO_COUNT] = {"棘龙", "霸王龙", "异龙", "三角龙", "腕龙", "梁龙", "翼龙", "风神翼龙"};
static const char *const dino_words[DINO_COUNT] = {"呜嗷！", "嗷呜！", "吼吼！", "哞呜！", "呜嗡！", "啪！", "呀呀！", "嗒嗒！"};

/* a smooth closed outline through up to 16 points, as one cut piece */
static void blob(const Xf *t, const float *p, unsigned n, int color, int shadow)
{
    float out[2 * MAX_POINTS];
    for (unsigned i = 0; i < n; ++i)
        for (unsigned axis = 0; axis < 2; ++axis) {
            float a = p[2 * ((i + n - 1) % n) + axis], b = p[2 * i + axis], c = p[2 * ((i + 1) % n) + axis], d = p[2 * ((i + 2) % n) + axis];
            for (unsigned j = 0; j < 4; ++j) {
                float u = (float)j * .25f;
                out[2 * (4 * i + j) + axis] = b + .5f * u * (c - a + u * (2 * a - 5 * b + 4 * c - d + u * (3 * (b - c) + d - a)));
            }
        }
    cut(t, out, 4 * n, color, shadow);
}
#define BLOB(t, color, shadow, ...) do { const float pts_[] = {__VA_ARGS__}; \
    _Static_assert(sizeof pts_ <= 32 * sizeof(float), "blob: 16 points at most"); \
    blob(t, pts_, sizeof pts_ / (2 * sizeof(float)), color, shadow); } while (0)
#define TRI(t, color, ...) do { const float pts_[] = {__VA_ARGS__}; poly(t, pts_, 3, color, 0); } while (0)

/* the one eye a side view shows: open, blinking, sleepy or googly */
static void side_eye(const Xf *h, float x, float y, float r, const Pose *p)
{
    if (p->eyes_shut) {
        stroke(h, x - r * 1.2f, y, x + r * 1.2f, y, 2.4f, C_DARK);
    } else if (p->googly > 0) {
        float R = r * (1.5f + .9f * p->googly), a = p->t * (1.3f + p->googly);
        circle(h, x, y, R, C_LIGHT, 0);
        circle(h, x + fm_sin_turns(a + .25f) * R * .4f, y + fm_sin_turns(a) * R * .4f, r * .9f, C_DARK, 0);
    } else {
        ellipse(h, x, y + (p->sleepy ? r * .4f : 0), r, p->sleepy ? r * .55f : r, C_DARK, 0);
        if (!p->sleepy)
            circle(h, x - r * .3f, y - r * .35f, r * .36f, C_LIGHT, 0);
    }
}

/* a walking leg: thick above, thinner below, with a hoof or a pad of toes */
static void side_leg(const Xf *t, float x, float top, float w, int color, int toe)
{
    BLOB(t, color, 0, x - w * .62f, top, x + w * .62f, top, x + w * .46f, top * .45f, x + w * .5f, -1, x - w * .56f, -1, x - w * .44f, top * .45f);
    rounded(t, x - w * .58f, -w * .32f, w * 1.1f, w * .32f, w * .12f, toe, 0);
}

static void draw_pony(const Xf *t, const Pose *p)
{
    float swish = fm_sin_turns(p->t * .4f) * 7.0f;
    BLOB(t, C_CREAM, 1, 52, -78, 72, -76, 84 + swish * .4f, -50, 82 + swish, -16, 66 + swish, -20, 66, -44, 56, -60);       /* tail */
    side_leg(t, -20, -46, 15, C_BROWN, C_DARK);
    side_leg(t, 38, -46, 15, C_BROWN, C_DARK);
    BLOB(t, C_WOOD, 1, -44, -84, -16, -76, 20, -78, 48, -82, 62, -64, 56, -40, 24, -32, -14, -32, -40, -40, -52, -62);      /* body */
    side_leg(t, -32, -52, 16, C_WOOD, C_DARK);
    side_leg(t, 48, -54, 16, C_WOOD, C_DARK);
    Xf h = xf_child(t, -42, -70, .05f * fm_sin_turns(p->t * .2f) + .16f * p->mouth);
    BLOB(&h, C_WOOD, 1, -30, -46, -12, -46, 8, -18, 16, 10, -2, 22, -16, 4, -26, -20);                                      /* neck */
    TRI(&h, C_WOOD, -26, -46, -20, -66, -12, -46);
    TRI(&h, C_PINK, -23, -48, -20, -60, -15, -48);
    if (p->mouth > .15f)
        BLOB(&h, C_BROWN, 0, -34, -20, -58, -8, -62, -4 + 8 * p->mouth, -52, 4 + 8 * p->mouth, -36, -4);                    /* the jaw, neighing */
    BLOB(&h, C_WOOD, 0, -10, -44, -26, -50, -44, -38, -62, -22, -68, -10, -60, -3, -46, -6, -28, -10, -12, -22);            /* head */
    BLOB(&h, C_CREAM, 0, -56, -24, -66, -18, -68, -9, -60, -4, -52, -8);                                                    /* pale nose */
    circle(&h, -61, -14, 2.2f, C_DARK, 0);
    side_eye(&h, -34, -33, 5, p);
    BLOB(&h, C_CREAM, 1, -30, -58, -16, -60, 2, -40, 18, -14, 26, 10, 14, 10, 4, -8, -8, -28, -20, -42, -34, -42);          /* mane and fringe */
}

static void draw_rhino(const Xf *t, const Pose *p)
{
    float flick = fm_sin_turns(p->t * .5f) * 5.0f;
    stroke(t, 74, -66, 88, -44 + flick, 4, C_DGREY);
    ellipse(t, 89, -40 + flick, 4, 6, C_DARK, 0);
    side_leg(t, -20, -36, 24, C_DGREY, C_LIGHT);
    side_leg(t, 46, -36, 24, C_DGREY, C_LIGHT);
    BLOB(t, C_GREY, 1, -46, -92, -24, -104, 6, -88, 40, -96, 70, -84, 80, -56, 66, -30, 24, -22, -20, -24, -46, -36, -56, -64);
    side_leg(t, -34, -44, 26, C_GREY, C_LIGHT);
    side_leg(t, 58, -46, 26, C_GREY, C_LIGHT);
    stroke(t, -20, -92, -26, -40, 2, C_DGREY);                                      /* the folds of its armour */
    stroke(t, 36, -92, 42, -44, 2, C_DGREY);
    Xf h = xf_child(t, -48, -72, .04f * fm_sin_turns(p->t * .2f) + .2f * p->mouth);
    ellipse(&h, 4, -26, 6, 13, C_DGREY, 0);
    if (p->mouth > .15f)
        BLOB(&h, C_DGREY, 0, -8, 16, -40, 18, -50, 20 + 8 * p->mouth, -34, 28 + 8 * p->mouth, -10, 26);
    BLOB(&h, C_GREY, 1, 12, -24, -8, -26, -26, -12, -46, -6, -56, 6, -52, 20, -30, 22, -8, 24, 12, 14);
    BLOB(&h, C_LIGHT, 0, -54, 4, -60, -20, -70, -42, -48, -24, -38, -8);            /* the big horn */
    TRI(&h, C_LIGHT, -36, -9, -33, -28, -22, -13);                                  /* and the small one */
    ellipse(&h, -8, -28, 7, 12, C_GREY, 0);
    ellipse(&h, -8, -27, 3.4f, 8, C_PINK, 0);
    ellipse(&h, -48, 9, 2.6f, 2, C_DARK, 0);
    side_eye(&h, -20, -4, 4.4f, p);
}

static void draw_lion(const Xf *t, const Pose *p)
{
    float swish = fm_sin_turns(p->t * .4f) * 8.0f;
    stroke(t, 66, -64, 88, -54, 6, C_GOLD);
    stroke(t, 88, -54, 94, -80 + swish, 6, C_GOLD);
    ellipse(t, 94, -88 + swish, 8, 11, C_BROWN, 0);
    side_leg(t, -18, -40, 16, C_TAN, C_CREAM);
    side_leg(t, 48, -40, 16, C_TAN, C_CREAM);
    BLOB(t, C_GOLD, 1, -40, -84, 0, -78, 40, -80, 66, -72, 72, -52, 58, -34, 20, -30, -20, -30, -44, -40);
    side_leg(t, -30, -48, 18, C_GOLD, C_CREAM);
    side_leg(t, 60, -50, 18, C_GOLD, C_CREAM);
    Xf h = xf_child(t, -48, -82, .04f * fm_sin_turns(p->t * .2f) + .14f * p->mouth);
    float mane[2 * 22];
    for (unsigned i = 0; i < 22u; ++i) {
        float a = (float)i / 22.0f, r = (i & 1u) ? 36.0f : 45.0f;
        mane[2 * i] = 9.0f + fm_sin_turns(a + .25f) * r * .95f;
        mane[2 * i + 1] = 2.0f + fm_sin_turns(a) * r * 1.08f;
    }
    poly(&h, mane, 22, C_BROWN, 1);
    ellipse(&h, 6, 0, 28, 33, C_ORANGE, 0);
    ellipse(&h, 8, -24, 8, 9, C_GOLD, 0);
    ellipse(&h, 7, -23, 4, 5, C_BROWN, 0);
    float open = 14.0f * p->mouth;
    if (p->mouth > .15f) {
        BLOB(&h, C_RED, 0, -8, 4, -36, 4, -34, 12 + open, -14, 16 + open);
        BLOB(&h, C_GOLD, 0, -6, 12, -18, 13 + open, -36, 9 + open, -36, 15 + open, -18, 21 + open, 0, 19);
        TRI(&h, C_LIGHT, -34, 5, -27, 5, -31, 13);
    } else {
        BLOB(&h, C_CREAM, 0, -10, 6, -32, 8, -30, 17, -14, 19, -2, 14);
    }
    BLOB(&h, C_GOLD, 0, 10, -20, -8, -23, -20, -14, -38, -8, -44, 0, -40, 9, -20, 10, 2, 13, 14, 2);
    BLOB(&h, C_CREAM, 0, -24, -3, -38, -3, -42, 3, -38, 9, -24, 9);
    BLOB(&h, C_DARK, 0, -38, -10, -46, -4, -42, 2, -34, -3);
    side_eye(&h, -14, -8, 4.6f, p);
}

static void draw_hippo(const Xf *t, const Pose *p)
{
    float gape = p->mouth;
    ellipse(t, 82, -58, 6, 9, C_DGREY, 0);
    side_leg(t, -16, -26, 24, C_DGREY, C_PIGPINK);
    side_leg(t, 44, -26, 24, C_DGREY, C_PIGPINK);
    BLOB(t, C_PURPLE, 1, -44, -86, -10, -94, 34, -94, 70, -82, 84, -54, 72, -26, 30, -14, -14, -14, -46, -28);
    BLOB(t, C_PIGPINK, 0, -30, -22, 6, -28, 50, -26, 40, -17, 6, -13);                                                 /* pink tummy */
    side_leg(t, -30, -34, 26, C_PURPLE, C_PIGPINK);
    side_leg(t, 58, -36, 26, C_PURPLE, C_PIGPINK);
    Xf h = xf_child(t, -40, -58, .03f * fm_sin_turns(p->t * .2f) + .26f * gape);
    Xf jaw = xf_child(&h, 0, 4, -.75f * gape);
    if (gape > .1f)
        BLOB(&h, C_RED, 0, 4, -8, -46, -2, -40, 14 + 14 * gape, -8, 20);
    BLOB(&jaw, C_PURPLE, 0, 12, 0, -20, 2, -50, 0, -58, 10, -44, 20, -14, 22, 10, 18);
    if (gape > .1f) {
        rounded(&jaw, -48, -10, 7, 14, 3, C_LIGHT, 0);                                                                   /* the famous teeth */
        rounded(&jaw, -32, -6, 6, 10, 3, C_LIGHT, 0);
    }
    ellipse(&h, 4, -36, 6, 8, C_DGREY, 0);
    BLOB(&h, C_PURPLE, 1, 16, -26, -4, -34, -22, -26, -42, -26, -60, -20, -64, -4, -52, 6, -20, 4, 12, 8);
    ellipse(&h, -8, -34, 6, 8, C_PURPLE, 0);
    ellipse(&h, -8, -33, 3, 4.5f, C_PINK, 0);
    BLOB(&h, C_PIGPINK, 0, -44, -20, -58, -16, -61, -5, -52, 2, -42, -4);
    ellipse(&h, -56, -14, 3, 2.2f, C_DARK, 0);
    side_eye(&h, -21, -22, 4.6f, p);
}

/* The giraffe: four long legs, a neck like a crane, and a purple tongue when it sings */
static void draw_giraffe(const Xf *t, const Pose *p)
{
    float sway = fm_sin_turns(p->t * .22f), sing = p->mouth;
    stroke(t, 50, -82, 62, -56 + 3 * sway, 3.5f, C_GOLD);
    ellipse(t, 63, -51 + 3 * sway, 4, 8, C_BROWN, 0);
    side_leg(t, -14, -60, 11, C_TAN, C_BROWN);
    side_leg(t, 36, -60, 11, C_TAN, C_BROWN);
    BLOB(t, C_GOLD, 1, -34, -88, -10, -92, 22, -86, 48, -78, 54, -64, 40, -50, 8, -50, -20, -54, -36, -68);
    side_leg(t, -26, -66, 12, C_GOLD, C_BROWN);
    side_leg(t, 46, -66, 12, C_GOLD, C_BROWN);
    Xf n = xf_child(t, -26, -78, .04f * sway + .07f * sing);
    BLOB(&n, C_BROWN, 0, 6, -18, -6, -44, -14, -72, -10, -74, 0, -46, 12, -20);                                /* the mane */
    BLOB(&n, C_GOLD, 1, 14, -8, 0, -28, -10, -52, -16, -76, -28, -74, -26, -48, -18, -20, -8, 6, 10, 12);
    static const float spots[11][5] = {{-20, -78, 9, 7, 0}, {0, -82, 9, 6, 0}, {20, -76, 10, 7, 0}, {38, -70, 7, 7, 0}, {-8, -64, 8, 6, 0},
                                       {12, -61, 8, 6, 0}, {30, -58, 6, 5, 0}, {-3, -10, 6, 7, 1}, {-9, -30, 5, 7, 1}, {-17, -45, 4, 6, 1}, {-20, -62, 4, 6, 1}};
    for (int i = 0; i < 11; ++i)
        ellipse(spots[i][4] > 0 ? &n : t, spots[i][0], spots[i][1], spots[i][2], spots[i][3], C_BROWN, 0);
    Xf h = xf_child(&n, -23, -74, .16f * sing);
    for (int i = 0; i < 2; ++i) {                                                                          /* its two little horns */
        stroke(&h, 0.0f + 7.0f * (float)i, -10, 1.0f + 8.0f * (float)i, -23, 3.5f, C_GOLD);
        circle(&h, 1.0f + 8.0f * (float)i, -24, 3.6f, C_BROWN, 0);
    }
    BLOB(&h, C_GOLD, 0, 10, -9, 18, -17, 27, -15, 20, -7, 11, -3);                                             /* an ear */
    if (sing > .12f) {
        BLOB(&h, C_BROWN, 0, -6, 4, -28, 5, -30, 9 + 7 * sing, -8, 12 + 5 * sing);
        BLOB(&h, C_PURPLE, 0, -18, 7, -32, 7 + 4 * sing, -42, 12 + 9 * sing, -38, 15 + 9 * sing, -20, 13);
    }
    BLOB(&h, C_GOLD, 1, 14, -4, 6, -13, -6, -13, -18, -6, -32, -4, -36, 3, -30, 8, -14, 7, 4, 9, 13, 5);
    BLOB(&h, C_CREAM, 0, -22, -3, -33, -3, -35, 3, -29, 7, -20, 5);
    circle(&h, -31, 0, 1.6f, C_DARK, 0);
    side_eye(&h, -4, -4, 4.2f, p);
}

/* ---- dinosaurs ---- */

/* The three big hunters share a build: two strong legs, a long tail held up, small arms and a jaw that opens.
   Each has what tells it from the others. */
static void draw_hunter(const Xf *t, int who, const Pose *p)
{
    int skin = who == DINO_TREX ? C_GREEN : who == DINO_ALLO ? C_ORANGE : C_BLUE;
    int dark = who == DINO_TREX ? C_DGREEN : who == DINO_ALLO ? C_BROWN : C_PURPLE;
    int belly = who == DINO_SPINO ? C_LIGHT : C_CREAM;
    float wag = fm_sin_turns(p->t * .35f) * 6.0f + 8.0f * p->mouth, roar = p->mouth;
    /* the far leg */
    BLOB(t, dark, 0, 8, -62, 30, -62, 34, -42, 26, -28, 34, -14, 26, -4, 8, -4, 4, -8, 18, -14, 14, -28, 6, -42);
    if (who == DINO_SPINO) {                                                                            /* the great sail on its back */
        BLOB(t, C_RED, 1, -34, -84, -24, -116, -4, -138, 20, -140, 40, -122, 54, -84, 10, -70);
        for (int i = 0; i < 5; ++i)
            stroke(t, -18.0f + 13.0f * (float)i, -84, -18.0f + 12.0f * (float)i, (i == 0 || i == 4 ? -110.0f : i == 2 ? -134.0f : -127.0f), 3, C_ORANGE);
    }
    BLOB(t, skin, 1, -46, -108, -22, -98, 8, -92, 38, -88, 68, -80, 108, -92 - wag, 70, -62, 38, -46, 4, -40, -24, -50, -42, -72, -58, -88);
    BLOB(t, belly, 0, -46, -84, -34, -64, -18, -48, 6, -43, 20, -46, 2, -56, -18, -66, -34, -84);
    if (who == DINO_SPINO)                                                                              /* a paddle of a tail */
        BLOB(t, C_RED, 0, 62, -82, 84, -94 - wag * .7f, 106, -96 - wag, 90, -82 - wag * .5f, 72, -76);
    else
        for (int i = 0; i < 5; ++i) {                                                                   /* stripes over the back */
            float x = -12.0f + 17.0f * (float)i, top = -95.0f + 3.4f * (float)i;
            TRI(t, dark, x - 5, top, x + 5, top + 1, x + 2, top + 20.0f - 2.0f * (float)i);
        }
    /* the near leg: thigh, shin, a big clawed foot */
    BLOB(t, skin, 1, -8, -66, 14, -72, 28, -58, 22, -38, 6, -26, 14, -12, 8, -2, -16, -1, -22, -6, -4, -14, -8, -28, -14, -46);
    for (int i = 0; i < 3; ++i)
        TRI(t, C_LIGHT, -20.0f + 7.0f * (float)i, -7, -14.0f + 7.0f * (float)i, -7, -21.0f + 7.0f * (float)i, 0);
    /* arms: tiny and two-fingered for a T. rex, longer and three-clawed for the others */
    float reach = who == DINO_TREX ? 11.0f : 20.0f, wave = 5.0f * roar + 2.0f * fm_sin_turns(p->t * .6f);
    stroke(t, -34, -64, -36.0f - reach * .3f, -64.0f + reach * .7f, 7, dark);
    stroke(t, -36.0f - reach * .3f, -64.0f + reach * .7f, -38.0f - reach, -62.0f + reach * .6f - wave, 5.5f, dark);
    for (int i = 0; i < (who == DINO_TREX ? 2 : 3); ++i)
        stroke(t, -38.0f - reach, -62.0f + reach * .6f - wave, -44.0f - reach, -64.0f + reach * .6f - wave + 5.0f * (float)i, 2.4f, C_LIGHT);
    /* the head throws back and the jaw drops for a roar */
    Xf h = xf_child(t, -48, -100, .24f * roar + .03f * fm_sin_turns(p->t * .22f));
    Xf jaw = xf_child(&h, 2, 0, -.62f * roar);
    if (who == DINO_SPINO) {                                                                            /* a long crocodile snout */
        if (roar > .1f) BLOB(&h, C_RED, 0, 0, -6, -48, -4, -42, 6 + 18 * roar, -4, 10);
        BLOB(&jaw, skin, 0, 8, -2, -20, 0, -56, 0, -60, 6, -40, 9, -14, 13, 8, 12);
        for (int i = 0; i < 5; ++i) TRI(&jaw, C_LIGHT, -54.0f + 9.0f * (float)i, 1, -48.0f + 9.0f * (float)i, 1, -51.0f + 9.0f * (float)i, -6);
        BLOB(&h, skin, 1, 14, -8, 2, -22, -12, -24, -28, -14, -56, -12, -66, -6, -62, 2, -36, 1, -10, 4, 12, 8);
        BLOB(&h, C_RED, 0, -26, -14, -18, -28, -8, -23, -10, -18);                                      /* its little crest */
        for (int i = 0; i < 5; ++i) TRI(&h, C_LIGHT, -58.0f + 9.0f * (float)i, 0, -52.0f + 9.0f * (float)i, 0, -55.0f + 9.0f * (float)i, 7);
        circle(&h, -40, -9, 2, C_DARK, 0);
        side_eye(&h, -11, -13, 4.4f, p);
        return;
    }
    float deep = who == DINO_TREX ? 1.0f : .84f;                                                        /* a T. rex has the biggest head */
    if (roar > .1f) BLOB(&h, C_RED, 0, 4, -6, -44, -4, -38, 6 + 20 * roar, 0, 14);
    BLOB(&jaw, skin, 0, 12, -4, -14, 0, -44, 0, -50, 7, -38, 14 * deep, -10, 19 * deep, 12, 16);
    for (int i = 0; i < 5; ++i) TRI(&jaw, C_LIGHT, -45.0f + 9.0f * (float)i, 1, -38.0f + 9.0f * (float)i, 1, -42.0f + 9.0f * (float)i, -7);
    BLOB(&h, skin, 1, 18, -12, 6, -30 * deep, -12, -35 * deep, -34, -29 * deep, -54, -20 * deep, -60, -7, -54, 3, -30, 2, -8, 4, 14, 10);
    for (int i = 0; i < 5; ++i) TRI(&h, C_LIGHT, -53.0f + 9.5f * (float)i, 0, -45.0f + 9.5f * (float)i, 0, -49.5f + 9.5f * (float)i, 9);
    circle(&h, -50, -12, 2.2f, C_DARK, 0);
    if (who == DINO_ALLO) {                                                                             /* two horn crests over the eyes */
        BLOB(&h, C_RED, 0, -28, -22, -24, -42, -10, -26);
        TRI(&h, C_RED, -42, -20, -37, -32, -30, -22);
    } else {
        stroke(&h, -22, -28, -8, -30, 5, C_DGREEN);                                                     /* a stern brow */
    }
    side_eye(&h, -16, -20 * deep, 4.8f, p);
}

static void draw_trike(const Xf *t, const Pose *p)
{
    float wag = fm_sin_turns(p->t * .35f) * 5.0f;
    BLOB(t, C_GOLD, 1, 50, -72, 76, -52, 104, -34 - wag, 76, -34, 50, -34);                             /* tail */
    side_leg(t, -14, -36, 22, C_BROWN, C_CREAM);
    side_leg(t, 40, -36, 22, C_BROWN, C_CREAM);
    BLOB(t, C_GOLD, 1, -40, -78, -8, -92, 28, -94, 58, -78, 68, -52, 50, -28, 14, -20, -24, -22, -44, -44);
    BLOB(t, C_CREAM, 0, -26, -30, 8, -34, 42, -34, 24, -23, -6, -20);
    for (int i = 0; i < 4; ++i)
        circle(t, -2.0f + 16.0f * (float)i, -80.0f + (float)((i & 1) * 9), 5.0f - .6f * (float)i, C_ORANGE, 0);
    side_leg(t, -26, -42, 24, C_GOLD, C_CREAM);
    side_leg(t, 50, -46, 24, C_GOLD, C_CREAM);
    Xf h = xf_child(t, -44, -62, .04f * fm_sin_turns(p->t * .2f) + .16f * p->mouth);
    float frill[2 * 20];                                                                                /* the frill, with its row of points */
    for (unsigned i = 0; i < 20u; ++i) {
        float a = (float)i / 20.0f, r = (i & 1u) ? 36.0f : 43.0f;
        frill[2 * i] = 12.0f + fm_sin_turns(a + .25f) * r * .74f;
        frill[2 * i + 1] = -18.0f + fm_sin_turns(a) * r;
    }
    poly(&h, frill, 20, C_RED, 1);
    ellipse(&h, 11, -18, 20, 28, C_ORANGE, 0);
    stroke(&h, -4, -22, -26, -58, 7, C_CREAM);                                                          /* the far brow horn */
    if (p->mouth > .15f)
        BLOB(&h, C_BROWN, 0, 0, 14, -30, 14, -42, 16 + 8 * p->mouth, -24, 24 + 8 * p->mouth, 2, 24);
    BLOB(&h, C_GOLD, 1, 12, -20, -4, -26, -22, -18, -40, -8, -50, 4, -52, 20, -42, 14, -24, 17, 0, 18, 14, 6);
    BLOB(&h, C_BROWN, 0, -42, -4, -51, 4, -53, 21, -42, 13, -36, 6);                                    /* the beak */
    BLOB(&h, C_LIGHT, 0, 0, -19, -16, -40, -38, -56, -26, -34, -14, -16);                               /* the near brow horn */
    TRI(&h, C_LIGHT, -44, -5, -50, -24, -32, -11);                                                      /* and the nose horn */
    side_eye(&h, -14, -5, 4.8f, p);
}

/* The two long-necks. Brachiosaurus: front legs longer than the back ones, its neck straight up like a tower.
   Diplodocus: neck and tail stretched out level, and the tail cracks like a whip on every note. */
static void draw_longneck(const Xf *t, int who, const Pose *p)
{
    int tall = who == DINO_BRACHIO, skin = tall ? C_PURPLE : C_TAN, dark = tall ? C_DGREY : C_BROWN;
    float roar = p->mouth, sway = fm_sin_turns(p->t * .22f);
    if (tall) {
        BLOB(t, skin, 1, 44, -76, 70, -58, 96, -30 - 4 * sway, 88, -26, 64, -40, 44, -44);                        /* a short tail */
        side_leg(t, -14, -52, 20, dark, C_LIGHT);
        side_leg(t, 34, -44, 20, dark, C_LIGHT);
    } else {
        float crack = roar * 34.0f, swing = 5.0f * sway;
        BLOB(t, skin, 1, 34, -70, 58, -64, 80, -60 - crack * .5f, 98, -66 - crack - swing, 110, -92 - crack - swing,
             95, -58 - crack * .8f, 78, -50 - crack * .3f, 56, -48, 36, -40);
        side_leg(t, -12, -40, 18, dark, C_LIGHT);
        side_leg(t, 30, -42, 18, dark, C_LIGHT);
    }
    /* the neck, from the shoulders to the head, swaying a little */
    Xf n = tall ? xf_child(t, -26, -76, .035f * sway + .05f * roar) : xf_child(t, -34, -58, .04f * sway + .08f * roar);
    float hx = tall ? -26.0f : -56.0f, hy = tall ? -78.0f : -34.0f;
    if (tall)
        BLOB(&n, skin, 1, 22, -12, 2, -30, -10, -56, -14, -82, -28, -84, -30, -66, -26, -38, -18, -10, -8, 14, 14, 10);
    else
        BLOB(&n, skin, 1, 18, -14, -12, -20, -36, -34, -54, -44, -62, -36, -50, -22, -28, -4, 0, 14, 16, 14);
    Xf h = xf_child(&n, hx, hy, .12f * roar);
    if (roar > .12f)
        BLOB(&h, C_RED, 0, 4, 2, -20, 2, -22, 8 + 8 * roar, 0, 10);
    if (tall) {                                                                                            /* a round dome over the nose */
        BLOB(&h, skin, 0, 6, 4, -16, 5 + 10 * roar, -24, 9 + 10 * roar, -14, 13 + 8 * roar, 6, 12);
        BLOB(&h, skin, 1, 12, -6, 2, -14, -8, -20, -16, -14, -28, -6, -30, 3, -14, 5, 10, 8);
        circle(&h, -26, -4, 1.8f, C_DARK, 0);
        side_eye(&h, -5, -6, 4, p);
    } else {
        BLOB(&h, skin, 0, 6, 3, -16, 4 + 9 * roar, -26, 7 + 9 * roar, -14, 11 + 7 * roar, 6, 9);
        BLOB(&h, skin, 1, 10, -7, -4, -11, -18, -8, -32, -4, -34, 3, -16, 4, 8, 6);
        circle(&h, -29, -3, 1.6f, C_DARK, 0);
        side_eye(&h, -6, -4, 3.6f, p);
    }
    if (tall) {
        BLOB(t, skin, 1, -40, -84, -14, -94, 18, -88, 46, -74, 58, -54, 40, -34, 6, -34, -24, -40, -44, -56);
        BLOB(t, C_PINK, 0, -30, -48, 0, -46, 34, -46, 20, -36, -10, -36);
        for (int i = 0; i < 5; ++i)
            circle(t, -18.0f + 14.0f * (float)i, -80.0f + (float)(i * i) * .9f + (float)(i & 1) * 8.0f, 4.5f - .4f * (float)i, C_PINK, 0);
        side_leg(t, -28, -62, 22, skin, C_LIGHT);
        side_leg(t, 44, -50, 22, skin, C_LIGHT);
    } else {
        BLOB(t, skin, 1, -40, -68, -16, -78, 14, -80, 40, -70, 50, -52, 34, -34, 4, -30, -22, -34, -42, -48);
        for (int i = 0; i < 7; ++i) {                                                                      /* a row of little spines */
            float x = -26.0f + 11.0f * (float)i, y = -73.0f - 5.0f * fm_sin_turns((float)i * .083f);
            TRI(t, C_ORANGE, x - 5, y + 2, x + 5, y + 2, x + 1, y - 9);
        }
        for (int i = 0; i < 4; ++i)
            stroke(t, -20.0f + 15.0f * (float)i, -66, -17.0f + 15.0f * (float)i, -54, 5, C_BROWN);
        side_leg(t, -24, -46, 20, skin, C_LIGHT);
        side_leg(t, 38, -48, 20, skin, C_LIGHT);
    }
}

/* Pteranodon, in the air: it beats its wings, faster when it screeches */
static void draw_pteranodon(const Xf *t, const Pose *p)
{
    float beat = fm_sin_turns(p->t * (.55f + 1.1f * p->mouth)), w = 34.0f + 40.0f * beat;
    ellipse(t, 4, -2, 34 - 5 * beat, 4, C_SH, 0);                                                          /* its shadow on the ground */
    Xf b = xf_child(t, 0, -86.0f + 7.0f * beat, .04f * beat);
    BLOB(&b, C_BROWN, 0, -8, -6, 4, -22 - w * .55f, 40, -24 - w * .9f, 74, -4 - w * .75f, 48, -6 - w * .4f, 28, 2);  /* the far wing */
    stroke(&b, 34, 6, 56, 16 - 3 * beat, 4, C_ORANGE);                                                     /* feet trail behind */
    stroke(&b, 34, 8, 52, 24 - 3 * beat, 4, C_ORANGE);
    BLOB(&b, C_ORANGE, 1, -28, -10, -6, -14, 20, -8, 42, 4, 22, 14, -8, 14, -28, 4);
    BLOB(&b, C_CREAM, 0, -20, 4, 0, 4, 22, 6, 6, 12, -12, 11);
    BLOB(&b, C_ORANGE, 1, -18, -8, -16, -20 - w * .5f, 4, -30 - w * .85f, 42, -24 - w * 1.1f, 90, 2 - w, 60, -8 - w * .62f, 44, -14 - w * .28f, 22, 6);
    stroke(&b, -13, -6, -11, -18 - w * .5f, 5, C_BROWN);                                                    /* arm and long finger */
    stroke(&b, -11, -18 - w * .5f, 40, -20 - w * 1.05f, 4, C_BROWN);
    stroke(&b, 40, -20 - w * 1.05f, 84, 1 - w, 3, C_BROWN);
    Xf h = xf_child(&b, -30, -10, .1f + .16f * p->mouth);
    BLOB(&h, C_ORANGE, 0, 12, -4, 0, -12, -10, -8, -6, 6, 10, 12);
    BLOB(&h, C_RED, 1, -10, -16, 4, -22, 26, -40, 46, -52, 32, -30, 10, -10, -4, -6);                        /* the crest */
    if (p->mouth > .12f)
        TRI(&h, C_RED, -14, 0, -60, 4, -14, 8 + 12 * p->mouth);
    BLOB(&h, C_YELLOW, 0, -8, 0, -34, 5 + 11 * p->mouth, -60, 8 + 20 * p->mouth, -34, 10 + 12 * p->mouth, -8, 8);
    BLOB(&h, C_YELLOW, 0, -10, -10, -34, -5, -66, 3, -36, 4, -10, 3);
    BLOB(&h, C_ORANGE, 0, 6, -10, -8, -17, -18, -10, -16, 0, -4, 4, 6, 2);
    side_eye(&h, -8, -7, 3.8f, p);
}

/* Quetzalcoatlus, on the ground: as tall as a giraffe, walking on its folded wings */
static void draw_quetz(const Xf *t, const Pose *p)
{
    float sway = fm_sin_turns(p->t * .25f), gape = p->mouth * (.6f + .4f * fm_sin_turns(p->t * 5.0f));
    float lift = 16.0f * p->mouth;
    BLOB(t, C_DGREY, 0, 2, -78, 40, -104 - lift, 78, -124 - lift, 56, -86, 26, -62);                         /* the far wing, folded up */
    stroke(t, 14, -66, 26, -34, 7, C_DGREY);
    stroke(t, 26, -34, 20, -2, 5, C_DGREY);
    BLOB(t, C_LIGHT, 1, -26, -94, -4, -96, 22, -82, 38, -62, 24, -52, -2, -58, -24, -72);
    stroke(t, 24, -62, 38, -32, 9, C_LIGHT);                                                                /* the near leg */
    stroke(t, 38, -32, 32, -3, 6, C_LIGHT);
    stroke(t, 32, -2, 22, -1, 5, C_ORANGE);
    /* the near wing: arm down to its three fingers, then the long wing finger folded up past the back */
    BLOB(t, C_BLUE, 1, -20, -84, -4, -76, -16, -30, -18, -6, 8, -52, 40, -92 - lift, 64, -122 - lift, 36, -110 - lift, 4, -94);
    stroke(t, -14, -82, -4, -48, 8, C_LIGHT);
    stroke(t, -4, -48, -20, -5, 7, C_LIGHT);
    for (int i = 0; i < 3; ++i)
        stroke(t, -20, -4, -30.0f + 5.0f * (float)i, -1, 3, C_ORANGE);
    Xf n = xf_child(t, -18, -86, .04f * sway);
    BLOB(&n, C_LIGHT, 1, 10, -8, -6, -28, -16, -52, -30, -56, -30, -42, -18, -16, -4, 8);                     /* the neck */
    BLOB(&n, C_ORANGE, 0, -8, -20, -17, -44, -26, -46, -20, -24, -10, -8);
    Xf h = xf_child(&n, -24, -52, .1f * gape);
    BLOB(&h, C_RED, 1, -6, -10, 4, -26, 18, -30, 16, -14, 6, -4);                                            /* a short crest */
    if (gape > .1f)
        TRI(&h, C_RED, -10, 2, -56, 12, -8, 8 + 14 * gape);
    BLOB(&h, C_GOLD, 0, -4, 3, -34, 12 + 16 * gape, -70, 24 + 28 * gape, -34, 18 + 18 * gape, -4, 11);
    BLOB(&h, C_YELLOW, 1, -4, -9, -34, -2, -74, 18, -36, 11, -4, 5);
    BLOB(&h, C_LIGHT, 0, 10, -8, 0, -15, -12, -10, -14, 0, -4, 7, 8, 6);
    side_eye(&h, -4, -4, 4, p);
}

static void draw_dino(const Xf *t, int who, const Pose *p)
{
    if (who == DINO_TRIKE)
        draw_trike(t, p);
    else if (who == DINO_BRACHIO || who == DINO_DIPLO)
        draw_longneck(t, who, p);
    else if (who == DINO_PTERO)
        draw_pteranodon(t, p);
    else if (who == DINO_QUETZ)
        draw_quetz(t, p);
    else
        draw_hunter(t, who, p);
}
