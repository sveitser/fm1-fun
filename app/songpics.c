/* A picture for each song, centred on (0, 0) and about 120 wide: how a child who cannot read finds a song. */

static void draw_tiger(const Xf *t, const Pose *p)
{
    float swish = fm_sin_turns(p->t * .5f) * 8.0f;
    stroke(t, 60, -62, 84, -70 + swish, 8, C_ORANGE);
    stroke(t, 84, -70 + swish, 92, -92 + swish, 8, C_DARK);
    side_leg(t, -18, -40, 16, C_BROWN, C_CREAM);
    side_leg(t, 42, -40, 16, C_BROWN, C_CREAM);
    BLOB(t, C_ORANGE, 1, -40, -80, 0, -76, 40, -80, 64, -70, 68, -50, 54, -34, 20, -30, -20, -30, -44, -40);
    for (int i = 0; i < 5; ++i)
        TRI(t, C_DARK, -20.0f + 17.0f * (float)i, -79, -11.0f + 17.0f * (float)i, -79, -14.0f + 17.0f * (float)i, -50);
    side_leg(t, -30, -46, 18, C_ORANGE, C_CREAM);
    side_leg(t, 54, -48, 18, C_ORANGE, C_CREAM);
    Xf h = xf_child(t, -48, -82, .05f * fm_sin_turns(p->t * .4f));
    circle(&h, 14, -26, 9, C_ORANGE, 0);
    circle(&h, 14, -25, 4.5f, C_PINK, 0);
    ellipse(&h, 0, 0, 30, 28, C_ORANGE, 1);
    BLOB(&h, C_CREAM, 0, -12, 4, -34, 4, -36, 14, -22, 22, -4, 18);
    TRI(&h, C_DARK, -4, -28, 4, -28, -1, -14);
    TRI(&h, C_DARK, 29, -6, 29, 2, 14, -1);
    TRI(&h, C_DARK, 27, 8, 24, 14, 13, 8);
    ellipse(&h, -33, 3, 5, 4, C_DARK, 0);
    side_eye(&h, -14, -7, 4.8f, p);
}

/* the shaggy bear, up on its hind legs, dancing */
static void draw_shaggy_bear(const Xf *t, const Pose *p)
{
    float sway = fm_sin_turns(p->t * .5f);
    Xf b = xf_child(t, 0, 0, .09f * sway);
    for (int i = -1; i <= 1; i += 2) {
        float s = (float)i;
        stroke(&b, s * 14, 26, s * 20, 48 - (s * sway > 0 ? 9 * s * sway : 0), 20, C_BROWN);
        stroke(&b, s * 24, -8, s * 48, -26 - 12 * s * sway, 16, C_BROWN);
        circle(&b, s * 50, -29 - 12 * s * sway, 9, C_WOOD, 0);
        circle(&b, s * 19, -62, 10, C_BROWN, 0);
        circle(&b, s * 19, -61, 5, C_TAN, 0);
    }
    star_shape(&b, 0, 10, 41, 32, 10, 0, C_BROWN, 1);
    star_shape(&b, 0, 14, 25, 20, 10, .02f, C_TAN, 0);
    star_shape(&b, 0, -42, 33, 26, 10, .03f, C_BROWN, 1);
    ellipse(&b, 0, -34, 14, 11, C_TAN, 0);
    ellipse(&b, 0, -40, 6, 4.5f, C_DARK, 0);
    eyes(&b, -11, 11, -50, 3.8f, p);
    stroke(&b, -6, -30, 0, -28, 2.4f, C_DARK);
    stroke(&b, 0, -28, 6, -30, 2.4f, C_DARK);
}

static void draw_crocodile(const Xf *t, const Pose *p)
{
    float open = .5f + .5f * fm_sin_turns(p->t * .5f);
    BLOB(t, C_GREEN, 1, 6, -6, 30, -8, 54, 0, 74, 12, 50, 14, 26, 18, 4, 18);
    for (int i = 0; i < 6; ++i)
        TRI(t, C_DGREEN, 2.0f + 11.0f * (float)i, -4.0f + 1.6f * (float)i, 12.0f + 11.0f * (float)i, -4.0f + 1.8f * (float)i, 8.0f + 11.0f * (float)i, -15.0f + 2.2f * (float)i);
    stroke(t, 16, 12, 12, 26, 9, C_GREEN);
    stroke(t, 44, 12, 48, 26, 9, C_GREEN);
    BLOB(t, C_RED, 0, 4, 0, -40, -4 - 16 * open, -40, 10, 4, 12);
    BLOB(t, C_GREEN, 0, 12, 4, -30, 10, -58, 8, -60, 15, -30, 20, 12, 19);
    for (int i = 0; i < 5; ++i)
        TRI(t, C_LIGHT, -54.0f + 10.0f * (float)i, 9, -46.0f + 10.0f * (float)i, 9, -50.0f + 10.0f * (float)i, 1);
    Xf j = xf_child(t, 8, 2, .1f + .42f * open);
    for (int i = 0; i < 5; ++i)
        TRI(&j, C_LIGHT, -58.0f + 10.0f * (float)i, -4, -50.0f + 10.0f * (float)i, -4, -54.0f + 10.0f * (float)i, 4);
    BLOB(&j, C_GREEN, 1, 8, -12, -4, -20, -16, -16, -36, -12, -62, -14, -66, -5, -40, -2, -10, 0, 8, 2);
    circle(&j, -5, -18, 7, C_GREEN, 0);
    circle(&j, -60, -11, 2, C_DARK, 0);
    side_eye(&j, -5, -18, 4.4f, p);
}

static void draw_farmer(const Xf *t, const Pose *p)
{
    float wave = fm_sin_turns(p->t * .7f);
    for (int i = -1; i <= 1; i += 2) {
        float s = (float)i;
        stroke(t, s * 9, 20, s * 10, 48, 13, C_BLUE);
        ellipse(t, s * 12, 53, 11, 6, C_BROWN, 0);
    }
    stroke(t, 16, -8, 32, 12, 9, C_RED);
    circle(t, 33, 14, 5.5f, C_TAN, 0);
    stroke(t, -16, -8, -38, -24 - 8 * wave, 9, C_RED);
    circle(t, -40, -27 - 8 * wave, 5.5f, C_TAN, 0);
    BLOB(t, C_RED, 1, -17, -16, 0, -19, 17, -16, 20, 12, 0, 16, -20, 12);
    BLOB(t, C_BLUE, 0, -10, 0, 10, 0, 19, 10, 18, 28, -18, 28, -19, 10);
    stroke(t, -9, 2, -10, -15, 4, C_BLUE);
    stroke(t, 9, 2, 10, -15, 4, C_BLUE);
    circle(t, 0, -36, 21, C_TAN, 1);
    eyes(t, -8, 8, -37, 3.2f, p);
    stroke(t, -7, -27, 0, -24, 2.4f, C_DARK);
    stroke(t, 0, -24, 7, -27, 2.4f, C_DARK);
    circle(t, -13, -30, 3.6f, C_PINK, 0);
    circle(t, 13, -30, 3.6f, C_PINK, 0);
    ellipse(t, 0, -49, 33, 6, C_YELLOW, 1);
    BLOB(t, C_YELLOW, 0, -18, -50, -15, -66, 0, -70, 15, -66, 18, -50);
    stroke(t, -17, -52, 17, -52, 4, C_RED);
}

/* the snail from the snails' hole, its house on its back */
static void draw_snail(const Xf *t, const Pose *p)
{
    stroke(t, -44, 6, -58, -24, 4, C_TAN);
    stroke(t, -36, 6, -36, -28, 4, C_TAN);
    BLOB(t, C_TAN, 1, -58, 6, -46, -4, -30, 2, -24, 22, 20, 30, 52, 34, 66, 44, 40, 48, -40, 48, -54, 36, -62, 20);
    circle(t, 14, 0, 40, C_WOOD, 1);
    static const uint8_t ring[4] = {C_YELLOW, C_ORANGE, C_YELLOW, C_BROWN};
    for (int i = 0; i < 4; ++i)
        circle(t, 14.0f - 2.0f * (float)i, 1.0f + 2.0f * (float)i, 33.0f - 8.0f * (float)i, ring[i], 0);
    side_eye(t, -59, -27, 5.5f, p);
    side_eye(t, -36, -31, 5.5f, p);
    stroke(t, -56, 26, -47, 29, 2.6f, C_DARK);
}

static void waves(const Xf *t, float y, float wiggle)
{
    for (int i = 0; i < 3; ++i)
        ellipse(t, -40.0f + (float)i * 40.0f + wiggle * 30.0f, y, 23, 7, C_BLUE, 0);
}

static void draw_song_picture(const Xf *t, int song_idx, float wiggle, const Pose *p)
{
    Xf a = *t;                             /* a smaller stage for the animals: feet on y = 40 */
    float ay = 44.0f * t->sy;
    #define ACTOR(dx, size, face) xf(t->x + (dx) * t->sx, t->y + ay, (face) * (size) * t->sx, (size) * t->sy, t->rot + wiggle * .4f)
    switch (song_idx) {
    case SONG_TIGERS:
        a = ACTOR(20, .62f, 1);
        draw_tiger(&a, p);
        a = ACTOR(-18, .62f, 1);
        a.y += 14.0f * t->sy;
        draw_tiger(&a, p);
        break;
    case SONG_DONKEY:
        a = ACTOR(0, .92f, 1);
        draw_animal(&a, AN_DONKEY, p);
        break;
    case SONG_FRIEND:
        a = ACTOR(30, .72f, 1);
        draw_animal(&a, AN_DOG, p);
        a = ACTOR(-34, .72f, -1);
        draw_animal(&a, AN_CAT, p);
        break;
    case SONG_NEWYEAR: {                   /* a red lantern and a string of firecrackers */
        Xf s = xf_child(t, -14, -56, wiggle * 1.6f);
        stroke(&s, 0, -12, 0, 6, 3, C_GOLD);
        ellipse(&s, 0, 44, 42, 36, C_RED, 1);
        ellipse(&s, 0, 44, 24, 36, C_ORANGE, 0);
        ellipse(&s, 0, 44, 9, 36, C_RED, 0);
        rounded(&s, -19, 2, 38, 9, 3, C_GOLD, 0);
        rounded(&s, -19, 77, 38, 9, 3, C_GOLD, 0);
        for (int i = -1; i <= 1; ++i)
            stroke(&s, (float)i * 8.0f, 88, (float)i * 9.0f, 106, 3, C_YELLOW);
        Xf c = xf_child(t, 50, -58, -wiggle * 1.6f);
        stroke(&c, 0, -6, 0, 78, 2.5f, C_GOLD);
        for (int i = 0; i < 5; ++i) {
            Xf k = xf_child(&c, 0, 4.0f + 16.0f * (float)i, i & 1 ? .7f : -.7f);
            rounded(&k, -5, -2, 10, 18, 3, C_RED, 0);
            rounded(&k, -5, 0, 10, 4, 1, C_YELLOW, 0);
        }
        star_shape(&c, 0, 88, 14 + 60 * fm_fabsf(wiggle), 6, 7, wiggle * 3.0f, C_YELLOW, 0);
        break;
    }
    case SONG_JASMINE: {
        Xf s = xf_child(t, 0, 0, wiggle);
        stroke(&s, -52, 46, -6, 10, 5, C_DGREEN);
        stroke(&s, -6, 10, 42, -40, 5, C_DGREEN);
        static const float leaf[4][3] = {{-44, 14, -.9f}, {-12, 40, .9f}, {28, 10, 1.1f}, {8, -34, -.7f}};
        for (int i = 0; i < 4; ++i) {
            Xf l = xf_child(&s, leaf[i][0], leaf[i][1], leaf[i][2]);
            ellipse(&l, 0, 0, 10, 20, i & 1 ? C_GREEN : C_DGREEN, 0);
        }
        static const float bloom[3][3] = {{-22, -8, 1.15f}, {20, -14, .9f}, {46, -44, .7f}};
        for (int i = 0; i < 3; ++i) {
            Xf f = xf(0, 0, 1, 1, 0);
            f = xf_child(&s, bloom[i][0], bloom[i][1], wiggle * 2.0f + (float)i);
            for (int k = 0; k < 5; ++k) {
                Xf q = xf_child(&f, 0, 0, 1.2566f * (float)k);
                ellipse(&q, 0, -15 * bloom[i][2], 9 * bloom[i][2], 14 * bloom[i][2], C_LIGHT, k == 0);
            }
            circle(&f, 0, 0, 6 * bloom[i][2], C_YELLOW, 0);
        }
        break;
    }
    case SONG_NEWS: {                      /* a newspaper, and the bell that sells it */
        Xf s = xf_child(t, -6, 4, wiggle * .8f - .08f);
        rounded(&s, -48, -50, 88, 96, 3, C_CREAM, 1);
        rounded(&s, -40, -42, 72, 16, 2, C_DARK, 0);
        rounded(&s, -40, -18, 34, 28, 2, C_BLUE, 0);
        circle(&s, -16, -10, 5, C_YELLOW, 0);
        TRI(&s, C_GREEN, -40, 10, -8, 10, -28, -8);
        for (int i = 0; i < 4; ++i)
            stroke(&s, 4, -15.0f + 8.0f * (float)i, 30, -15.0f + 8.0f * (float)i, 3, C_GREY);
        for (int i = 0; i < 3; ++i)
            stroke(&s, -38, 19.0f + 8.0f * (float)i, 30, 19.0f + 8.0f * (float)i, 3, C_GREY);
        Xf b = xf_child(t, 46, 14, wiggle * 5.0f);
        circle(&b, 0, 33, 6, C_BROWN, 0);
        BLOB(&b, C_GOLD, 1, -8, -6, 8, -6, 14, 16, 22, 30, -22, 30, -14, 16);
        stroke(&b, 0, -8, 0, -28, 7, C_WOOD);
        break;
    }
    case SONG_BASEL: {                     /* the Münster over the Rhine, and the ferry on its rope */
        Xf s = xf_child(t, 6, 14, 0);
        rounded(t, -62, 8, 124, 16, 5, C_GREEN, 0);
        draw_minster(&s);
        rounded(t, -64, 22, 128, 34, 8, C_BLUE, 1);
        for (int i = 0; i < 3; ++i)
            stroke(t, -46.0f + 38.0f * (float)i + wiggle * 60.0f, 48, -30.0f + 38.0f * (float)i + wiggle * 60.0f, 48, 3, C_LIGHT);
        Xf f = xf_child(t, wiggle * 240.0f, 32, wiggle * .6f);
        BLOB(&f, C_WOOD, 1, -26, -2, 26, -2, 20, 9, -20, 9);
        rounded(&f, -13, -15, 26, 14, 2, C_LIGHT, 0);
        rounded(&f, -16, -19, 32, 6, 2, C_RED, 0);
        break;
    }
    case SONG_BEAR:
        draw_shaggy_bear(t, p);
        break;
    case SONG_RIDE: {                      /* the horse before a golden house */
        rounded(t, 10, -46, 48, 84, 2, C_GOLD, 1);
        TRI(t, C_RED, 4, -44, 64, -44, 34, -74);
        for (int i = 0; i < 4; ++i)
            rounded(t, 18.0f + 20.0f * (float)(i & 1), -36.0f + 22.0f * (float)(i / 2), 11, 14, 2, C_YELLOW, 0);
        a = ACTOR(-16, .62f, 1);
        a.y += 4.0f * t->sy;
        draw_pony(&a, p);
        break;
    }
    case SONG_HANS:
        draw_snail(t, p);
        break;
    case SONG_GOAT:
        BLOB(t, C_GREY, 1, -10, 42, 22, -28, 40, -58, 56, -24, 66, 42);
        BLOB(t, C_LIGHT, 0, 30, -40, 40, -58, 49, -38, 42, -32, 36, -38);
        BLOB(t, C_GREEN, 1, -64, 52, -44, 26, -10, 16, 30, 26, 64, 46, 60, 56, 0, 58, -60, 57);
        a = ACTOR(-12, .6f, 1);
        a.y -= 22.0f * t->sy;
        draw_animal(&a, AN_GOAT, p);
        break;
    case SONG_FARMER:
        draw_farmer(t, p);
        break;
    case SONG_BOAT: {                      /* over the lake, before the mountain */
        BLOB(t, C_DGREY, 0, -64, 30, -34, -14, -14, -52, 6, -20, 30, -34, 64, 30);
        BLOB(t, C_LIGHT, 0, -25, -32, -14, -52, -3, -34, -12, -26);
        a = xf(t->x, t->y + 12.0f * t->sy, .62f * t->sx, .62f * t->sy, wiggle);
        draw_vehicle(&a, VEH_BOAT, .4f, p->t, p);
        waves(t, 48, wiggle);
        break;
    }
    case SONG_GRASS: {                     /* a cow, a scythe and tall grass */
        a = ACTOR(6, .8f, 1);
        draw_animal(&a, AN_COW, p);
        for (int i = 0; i < 9; ++i) {
            float x = -60.0f + 15.0f * (float)i;
            TRI(t, i & 1 ? C_GREEN : C_DGREEN, x - 7, 54, x + 7, 54, x + 90.0f * wiggle, 26.0f - (float)(i % 3) * 6.0f);
        }
        break;
    }
    case SONG_LANTERN: {                   /* a paper lantern on a stick, with the sun's face */
        stroke(t, 62, 58, 6, -62, 5, C_WOOD);
        Xf s = xf_child(t, 2, -58, wiggle * 1.8f);
        stroke(&s, 0, 0, 0, 14, 2.5f, C_DARK);
        for (int i = 0; i < 12; ++i) {
            float q = (float)i / 12.0f;
            stroke(&s, 48 * fm_sin_turns(q + .25f), 52 + 48 * fm_sin_turns(q), 55 * fm_sin_turns(q + .25f), 52 + 55 * fm_sin_turns(q), 4, C_ORANGE);
        }
        circle(&s, 0, 52, 40, C_YELLOW, 1);
        for (int i = -1; i <= 1; ++i)
            stroke(&s, -34, 52.0f + 18.0f * (float)i, 34, 52.0f + 18.0f * (float)i, 1.6f, C_GOLD);
        eyes(&s, -12, 12, 46, 4.4f, p);
        mouth(&s, 0, 62, 13, p);
        circle(&s, -23, 58, 5, C_ORANGE, 0);
        circle(&s, 23, 58, 5, C_ORANGE, 0);
        break;
    }
    case SONG_STARS: {                     /* a round blue lantern, with the moon and stars on it */
        stroke(t, -62, 58, -6, -62, 5, C_WOOD);
        Xf s = xf_child(t, -2, -58, wiggle * 1.8f);
        stroke(&s, 0, 0, 0, 14, 2.5f, C_DARK);
        circle(&s, 0, 56, 46, C_BLUE, 1);
        rounded(&s, -16, 8, 32, 9, 3, C_GOLD, 0);
        rounded(&s, -16, 96, 32, 9, 3, C_GOLD, 0);
        circle(&s, -10, 56, 25, C_YELLOW, 0);
        circle(&s, 2, 50, 21, C_BLUE, 0);
        star_shape(&s, 22, 34, 9, 4, 5, 0, C_LIGHT, 0);
        star_shape(&s, 28, 64, 7, 3, 5, .1f, C_LIGHT, 0);
        star_shape(&s, 8, 56, 6, 2.6f, 5, .05f, C_LIGHT, 0);
        break;
    }
    case SONG_CROCODILE:
        draw_crocodile(t, p);
        waves(t, 40, wiggle);
        break;
    case SONG_PONY: {                      /* hopp, hopp, hopp: over the fence */
        float hop = fm_fabsf(fm_sin_turns(p->t * .5f));
        for (int i = 0; i < 2; ++i)
            stroke(t, -58, 28.0f + 14.0f * (float)i, 58, 28.0f + 14.0f * (float)i, 6, C_LIGHT);
        for (int i = 0; i < 3; ++i)
            rounded(t, -46.0f + 42.0f * (float)i, 16, 9, 40, 2, C_LIGHT, 0);
        a = ACTOR(0, .74f, 1);
        a.y -= (22.0f + 22.0f * hop) * t->sy;
        a = xf(a.x, a.y, a.sx, a.sy, .12f * (hop - .5f));
        draw_pony(&a, p);
        break;
    }
    case SONG_TRAIN:
        stroke(t, -64, 42, 64, 42, 5, C_BROWN);
        a = xf(t->x, t->y, .62f * t->sx, .62f * t->sy, wiggle * .4f);
        draw_vehicle(&a, VEH_TRAIN, .5f, p->t, p);
        break;
    case SONG_DUCKS:
        for (int i = 2; i >= 0; --i) {
            a = ACTOR(i == 0 ? -34.0f : 2.0f + 36.0f * (float)(i - 1), i ? .42f : .72f, 1);
            a.y += (float)(i & 1) * wiggle * 40.0f * t->sy;
            draw_animal(&a, i ? AN_CHICK : AN_DUCK, p);
        }
        waves(t, 48, wiggle);
        break;
    default: {                             /* SONG_BIRTHDAY: a cake with one candle */
        Xf s = xf_child(t, 0, 4, wiggle * .5f);
        rounded(&s, -46, -6, 92, 44, 8, C_PINK, 1);
        rounded(&s, -48, -14, 96, 16, 7, C_LIGHT, 0);
        for (int i = 0; i < 5; ++i)
            circle(&s, -36.0f + (float)i * 18.0f, 3.0f + (float)(i & 1) * 3.0f, 5, C_LIGHT, 0);
        rounded(&s, -48, 30, 96, 8, 3, C_CREAM, 0);
        rounded(&s, -4, -44, 8, 32, 3, C_BLUE, 1);
        float f = 1.0f + wiggle * 2.0f;
        ellipse(&s, wiggle * 10.0f, -52, 6, 9 * f, C_YELLOW, 0);
        ellipse(&s, wiggle * 10.0f, -50, 3, 5 * f, C_ORANGE, 0);
        eyes(&s, -12, 12, 16, 4, p);
        mouth(&s, 0, 25, 10, p);
        break;
    }
    }
    #undef ACTOR
}
