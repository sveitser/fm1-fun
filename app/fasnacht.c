/* Basel Fasnacht (狂欢节): a piper, a drummer, a Guggemusig player and a Waggis, marching to the left.
   Whole figures: feet on y = 0, up is negative, about 150 tall. beat is 1 on a note and falls to 0. */

static const char *const fas_names[FAS_COUNT] = {"短笛", "巴塞尔鼓", "古格乐", "瓦吉斯"};
static const char *const fas_words[FAS_COUNT] = {"嘀哩！", "隆隆！", "叭叭叭！", "哇嘎嘎！"};
static const uint8_t confetti[6] = {C_PINK, C_YELLOW, C_BLUE, C_GREEN, C_LIGHT, C_ORANGE};

/* the two legs, marching */
static void fas_legs(const Xf *t, float step, int trousers, int shoe)
{
    for (int i = 0; i < 2; ++i) {
        float s = i ? step : -step, x = i ? -9.0f : 10.0f;
        float fx = x - 13.0f * s, fy = -4.0f - (s > 0 ? 9.0f * s : 0.0f);
        stroke(t, x, -46, fx, fy - 3, 14, trousers);
        BLOB(t, shoe, 0, fx + 9, fy - 6, fx - 4, fy - 7, fx - 18, fy - 2, fx - 17, fy + 4, fx + 8, fy + 4);
    }
}

/* a Larve, the big Basel mask, with a long nose; hair is drawn first, by the caller */
static void fas_mask(const Xf *h, int skin, int nose, float len, const Pose *p)
{
    float open = p->mouth;
    BLOB(h, skin, 1, 22, -18, 6, -29, -14, -26, -26, -10, -27, 8, -18, 24, 2, 27, 20, 16, 26, 0);
    circle(h, 2, 9, 7, C_PINK, 0);                                                          /* a painted cheek */
    if (open > .12f)
        BLOB(h, C_RED, 0, -6, 13, -24, 11, -25, 16 + 7 * open, -10, 20 + 6 * open);
    else
        stroke(h, -22, 15, -6, 16, 3.5f, C_RED);
    BLOB(h, nose, 1, -10, -9, -22, -12, -26 - len, -6 + len * .3f, -30 - len, 3 + len * .35f, -22 - len * .6f, 9 + len * .2f, -12, 5);
    stroke(h, -20, -19, -5, -21, 4, C_DARK);
    side_eye(h, -12, -12, 4.6f, p);
}

static void fas_arm(const Xf *t, float x0, float y0, float x1, float y1, float x2, float y2, int sleeve)
{
    stroke(t, x0, y0, x1, y1, 12, sleeve);
    stroke(t, x1, y1, x2, y2, 11, sleeve);
    circle(t, x2, y2, 6.5f, C_LIGHT, 0);                                                    /* white gloves */
}

static void draw_fasnacht(const Xf *t, int who, float beat, const Pose *p)
{
    float march = fm_sin_turns(p->t * (.45f + .5f * beat)), nod = .04f * march + .06f * beat;
    switch (who) {
    case FAS_PICCOLO: {                    /* a piper, a lit lantern on their head for four in the morning */
        fas_legs(t, march, C_DARK, C_DGREY);
        BLOB(t, C_PURPLE, 1, -18, -100, 4, -106, 22, -98, 28, -66, 36, -34, 6, -30, -28, -34, -24, -66);
        for (int i = 0; i < 5; ++i) {
            float x = -18.0f + 11.0f * (float)i, y = i & 1 ? -46.0f : -62.0f;
            const float d[8] = {x, y - 9, x + 6, y, x, y + 9, x - 6, y};
            poly(t, d, 4, C_YELLOW, 0);
        }
        Xf h = xf_child(t, -4, -114, nod);
        ellipse(&h, 8, 2, 25, 30, C_ORANGE, 1);
        fas_mask(&h, C_CREAM, C_TAN, 10, p);
        rounded(&h, -16, -62, 30, 34, 5, C_YELLOW, 1);                                      /* the head lantern */
        stroke(&h, -16, -45, 14, -45, 3, C_RED);
        circle(&h, -1, -52, 5, C_ORANGE, 0);
        circle(&h, -1, -37, 5, C_BLUE, 0);
        stroke(&h, -10, -65, 8, -65, 5, C_DARK);
        Xf f = xf_child(t, -26, -98, -.12f + nod);
        stroke(&f, 6, 0, -58, 0, 6, C_DARK);                                                 /* the piccolo */
        for (int i = 0; i < 5; ++i)
            circle(&f, -18.0f - 8.0f * (float)i, -1, 1.8f, C_LIGHT, 0);
        stroke(&f, 2, 0, -3, 0, 7, C_GREY);
        fas_arm(t, 8, -90, -8, -72, -40, -90 - 3 * beat, C_PURPLE);
        fas_arm(t, -12, -92, -34, -78, -60, -85 - 5 * beat, C_BLUE);
        break;
    }
    case FAS_DRUM: {                       /* a drummer behind a big Basel drum with black and white flames */
        float l = hit_slot & 1 ? beat : beat * .3f, r = hit_slot & 1 ? beat * .3f : beat;
        if (hit_slot >= 3u && beat > .3f) {                                                 /* a roll: both sticks fly */
            l = .5f + .5f * fm_sin_turns(p->t * 6.0f);
            r = 1.0f - l;
        }
        fas_legs(t, march, C_LIGHT, C_DARK);
        BLOB(t, C_RED, 1, -16, -102, 6, -108, 26, -98, 32, -66, 38, -34, 8, -30, -24, -34, -20, -66);
        BLOB(t, C_BLUE, 0, 6, -106, 26, -98, 32, -66, 38, -34, 10, -31);
        for (int i = 0; i < 3; ++i)
            circle(t, -6, -92.0f + 14.0f * (float)i, 3.5f, C_YELLOW, 0);
        Xf h = xf_child(t, 0, -116, nod);
        BLOB(&h, C_GREEN, 1, 30, 8, 26, -22, 6, -36, -22, -30, -18, -12, 14, 26);
        fas_mask(&h, C_PIGPINK, C_RED, 4, p);
        BLOB(&h, C_BLUE, 1, -40, -20, -16, -30, 8, -34, 30, -20, 20, -40, 2, -56, -14, -46);    /* a three-cornered hat */
        circle(&h, 3, -57, 5, C_YELLOW, 0);
        stroke(t, 14, -98, -24, -58, 5, C_LIGHT);                                           /* the strap */
        Xf d = xf_child(t, -36, -48, -.16f);
        rounded(&d, -31, -24, 62, 48, 5, C_LIGHT, 1);
        for (int i = 0; i < 5; ++i) {
            float x = -29.0f + 12.0f * (float)i;
            TRI(&d, C_DARK, x, 19, x + 11, 19, x + 5, -15);
        }
        rounded(&d, -33, 17, 66, 8, 3, C_WOOD, 0);
        rounded(&d, -33, -27, 66, 8, 3, C_WOOD, 0);
        ellipse(&d, 0, -27, 31, 6 - 1.5f * beat, C_CREAM, 0);
        float ly = -100.0f - 26.0f * (1.0f - l), ry = -96.0f - 26.0f * (1.0f - r);
        stroke(t, -30, -92, -52, -78 - 34 * (1.0f - l), 4, C_WOOD);
        stroke(t, 0, -84, -30, -76 - 34 * (1.0f - r), 4, C_WOOD);
        circle(t, -53, -78 - 34 * (1.0f - l), 4, C_WOOD, 0);
        circle(t, -31, -76 - 34 * (1.0f - r), 4, C_WOOD, 0);
        fas_arm(t, 14, -94, 14, -74, -2, fm_maxf(ry + 14, -88), C_BLUE);
        fas_arm(t, -12, -96, -18, -78, -30, fm_maxf(ly + 12, -96), C_RED);
        break;
    }
    case FAS_GUGGE: {                      /* a sousaphone player in patches: the bell swells with every blast */
        fas_legs(t, march, C_GREEN, C_RED);
        BLOB(t, C_PINK, 1, -20, -100, 4, -106, 26, -98, 34, -66, 40, -36, 6, -30, -30, -36, -26, -66);
        static const float patch[5][3] = {{-16, -86, C_YELLOW}, {8, -92, C_BLUE}, {20, -66, C_YELLOW}, {-6, -58, C_GREEN}, {14, -44, C_ORANGE}};
        for (int i = 0; i < 5; ++i)
            rounded(t, patch[i][0] - 7, patch[i][1] - 7, 15, 15, 2, (int)patch[i][2], 0);
        for (int i = 0; i < 10; ++i) {                                                       /* the horn winds round the body */
            float a = (float)i / 10.0f, b = (float)(i + 1) / 10.0f;
            stroke(t, 4 + 38 * fm_sin_turns(a + .25f), -72 + 34 * fm_sin_turns(a), 4 + 38 * fm_sin_turns(b + .25f), -72 + 34 * fm_sin_turns(b), 9, C_GOLD);
        }
        stroke(t, 40, -80, 34, -128, 10, C_GOLD);
        Xf h = xf_child(t, -8, -114, nod);
        star_shape(&h, 6, -6, 42 + 4 * beat, 26, 9, .02f * march, C_RED, 1);                  /* wild red hair */
        fas_mask(&h, C_YELLOW, C_ORANGE, 6, p);
        stroke(t, -32, -98, -34, -78, 6, C_GOLD);                                           /* the mouthpiece */
        Xf b = xf_child(t, 26, -140, -.35f + .06f * march);
        float r = 27.0f + 7.0f * beat;
        ellipse(&b, 0, 0, r, r * .86f, C_GOLD, 1);
        ellipse(&b, -2, 0, r * .78f, r * .66f, C_YELLOW, 0);
        ellipse(&b, -3, 1, r * .4f, r * .34f, C_BROWN, 0);
        fas_arm(t, 10, -92, 30, -76, 30, -52, C_PINK);
        fas_arm(t, -14, -92, -38, -84, -34, -62, C_PINK);
        break;
    }
    default: {                             /* a Waggis: blue smock, red scarf, wooden clogs, and the nose */
        fas_legs(t, march, C_LIGHT, C_WOOD);
        BLOB(t, C_BLUE, 1, -20, -100, 4, -106, 26, -98, 34, -70, 36, -40, 6, -36, -28, -40, -28, -70);
        float throw = beat;                                                                 /* it throws Räppli, confetti, on every note */
        fas_arm(t, 14, -92, 36, -78, 30, -58, C_BLUE);
        rounded(t, 16, -60, 34, 28, 5, C_TAN, 1);                                            /* the bag of oranges and Räppli */
        circle(t, 26, -60, 6, C_ORANGE, 0);
        circle(t, 38, -61, 6, C_ORANGE, 0);
        Xf h = xf_child(t, -4, -118, nod);
        star_shape(&h, 6, -8, 50 + 5 * beat, 32, 10, .015f * march, C_YELLOW, 1);             /* a great shock of yellow hair */
        fas_mask(&h, C_PIGPINK, C_ORANGE, 26, p);
        if (p->mouth > .12f)
            for (int i = 0; i < 2; ++i)
                rounded(&h, -21.0f + 7.0f * (float)i, 12, 6, 7, 1, C_LIGHT, 0);                /* two big teeth */
        BLOB(t, C_RED, 1, -24, -96, 0, -90, 24, -96, 16, -84, 0, -78, -16, -84);
        TRI(t, C_RED, -8, -84, 6, -84, -4, -62);
        float hx = -44.0f - 14.0f * throw, hy = -84.0f - 34.0f * throw;
        fas_arm(t, -16, -90, -34, -76 - 10 * throw, hx, hy, C_BLUE);
        for (int i = 0; i < 10; ++i) {
            float u = p->t * .5f + (float)i * .1f;
            u -= fm_floorf(u);
            Xf c = xf_child(t, hx - 4.0f - (float)(i % 5) * 7.0f * (.4f + u), hy - 16.0f - 18.0f * throw * (1.0f - u) + u * 90.0f, u * 7.0f + (float)i);
            if (throw > .05f)
                rounded(&c, -3, -2, 6, 4, 1, confetti[i % 6], 0);
        }
        break;
    }
    }
}

/* The Basel Münster, red sandstone with two slim towers; (0, 0) is the middle of its foot, about 90 tall */
static void draw_minster(const Xf *t)
{
    rounded(t, -30, -46, 78, 46, 1, C_BROWN, 0);
    const float roof[8] = {-22, -44, 50, -44, 44, -62, -18, -62};
    poly(t, roof, 4, C_GREEN, 0);
    for (int i = 0; i < 2; ++i) {
        float x = -34.0f + 24.0f * (float)i;
        rounded(t, x, -72, 16, 72, 1, C_RED, 0);
        const float spire[6] = {x - 1, -71, x + 17, -71, x + 8, -104};
        poly(t, spire, 3, C_RED, 0);
        rounded(t, x + 5, -62, 6, 12, 3, C_DARK, 0);
    }
    for (int i = 0; i < 3; ++i)
        rounded(t, 14.0f + 11.0f * (float)i, -34, 6, 18, 3, C_YELLOW, 0);
}
