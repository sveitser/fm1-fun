/* The band's picture: a train whose wagons have a deck for every player, so that more players make a taller wagon. It shows the
   wagon he works on with its neighbours beside it, and changes only when he, or the song, moves on. */

/* how far each drawing reaches from its origin: left, up, right and down, in twos */
static const int8_t who_reach[BANK_COUNT][ANIMAL_COUNT][4] = {
    {{-44, -57, 36, 0}, {-33, -43, 28, 0}, {-34, -50, 30, 0}, {-38, -47, 30, 0}, {-40, -53, 28, 0}, {-30, -39, 30, 1},
     {-30, -45, 28, 0}, {-47, -64, 51, 1}, {-37, -52, 33, 0}, {-55, -68, 43, 1}, {-23, -42, 18, 0}, {-24, -56, 23, 0},
     {-54, -56, 32, 0}, {-32, -65, 34, 0}, {-38, -53, 26, 0}, {-31, -51, 23, 0}, {-59, -57, 46, 1}, {-53, -51, 42, 1},
     {-43, -90, 33, 1}},
    {{-58, -71, 54, 0}, {-54, -68, 52, 0}, {-54, -71, 52, 0}, {-49, -61, 52, 1}, {-41, -87, 48, 1}, {-63, -52, 55, 1},
     {-48, -75, 45, -31}, {-58, -84, 39, 1}},
    {{-45, -22, 43, 25}, {-50, -48, 49, 25}, {-48, -23, 47, 25}, {-52, -23, 48, 23}, {-65, -49, 65, 24},
     {-42, -31, 42, 26}, {-45, -49, 37, 25}, {-21, -48, 22, 22}, {-45, -28, 43, 25}},
    {{-49, -29, 49, 34}, {-54, -24, 59, 25}, {-49, -28, 59, 28}, {-31, -48, 51, 22}, {-51, -25, 51, 31},
     {-50, -11, 50, 11}, {-53, -22, 53, 23}, {-43, -51, 52, 31}, {-13, -62, 52, 30}, {-51, -24, 64, 24},
     {-51, -24, 57, 24}, {-50, -36, 52, 28}},
    {{-52, -33, 52, 29}, {-52, -33, 52, 29}, {-49, -31, 49, 28}, {-49, -31, 49, 28}, {-49, -31, 49, 28}},
    {{-47, -30, 57, 36}, {-41, -46, 49, 28}, {-43, -31, 54, 28}, {-43, -37, 53, 26}, {-44, -30, 58, 36},
     {-42, -39, 54, 37}, {-50, -21, 49, 45}, {-40, -39, 56, 34}},
    {{-46, -20, 52, 20}, {-51, -29, 48, 18}, {-39, -30, 44, 22}, {-47, -34, 47, 20}, {-27, -21, 28, 33},
     {-46, -37, 53, 16}},
    {{-42, -52, 41, 34}, {-43, -49, 43, 34}, {-47, -26, 48, 13}, {-36, -43, 28, 35}, {-53, -31, 54, 31},
     {-32, -29, 58, 24}},
    {{-41, -43, 41, 35}, {-33, -19, 32, 37}, {-40, -42, 28, 26}, {-50, -41, 58, 32}, {-39, -43, 39, 37},
     {-30, -21, 30, 32}},
    {{-43, -91, 19, 1}, {-36, -89, 20, 1}, {-22, -81, 26, 1}, {-31, -88, 26, 1}},
};

/* anybody at all, as large as fits in w by h, standing on y in the middle of x */
static void draw_who(int box, int item, float x, float y, float w, float h, const Pose *p)
{
    static const float quiet[NKEYS];
    const int8_t *r = who_reach[box][item];
    float left = 2.0f * (float)r[0], top = 2.0f * (float)r[1], right = 2.0f * (float)r[2], foot = 2.0f * (float)r[3];
    float s = fm_minf(w / (right - left), h / (foot - top));
    Xf t = xf(x - (left + right) * .5f * s, y - foot * s, s, s, 0);
    int kind, idx;
    source_of(box, item, &kind, &idx);
    if (box == BANK_FASNACHT) draw_fasnacht(&t, item, 0, p);
    else if (kind == SRC_ANIMAL) draw_animal(&t, idx, p);
    else if (kind == SRC_INST) draw_instrument(&t, idx, quiet, 0, 0, 0);
    else if (kind == SRC_VEHICLE) draw_vehicle(&t, idx, 0, 0, p);
    else if (kind == SRC_MONSTER) draw_monster(&t, idx, 0, 0, p);
    else if (kind == SRC_SPACE) draw_space(&t, idx, 0, 0, p);
    else if (kind == SRC_SEA) draw_sea(&t, idx, 0, 0, p);
    else draw_kit(&t, idx, quiet, quiet, 0);
}

#define TRACK 200.0f

static void draw_wagon(unsigned w, float x, const Pose *p)
{
    static const uint8_t paint[BAND_DECKS] = {C_RED, C_BLUE, C_GOLD, C_GREEN, C_PURPLE};
    Xf screen = xf(0, 0, 1, 1, 0);
    int here = w == band_wagon, away = here ? 0 : 45, count = 0;
    for (unsigned k = 0; k < BAND_DECKS; ++k)
        count += band.deck[w][k].state != BAND_EMPTY;
    float deck = fm_minf(56.0f, 180.0f / (float)(count ? count : 1)), y = TRACK - 2.0f, left = x - 64.0f;
    paper_look(0, away);
    rounded(&screen, left - 8.0f, TRACK - 1.0f, 144, 4, 0, C_DARK, 0);               /* what couples them */
    if (!count) {                                                                 /* nobody yet: a flat wagon */
        rounded(&screen, left, y - 8.0f, 128, 11, 3, C_WOOD, 0);
        for (int i = 0; i < 6; ++i)
            rounded(&screen, left + 6.0f + 20.0f * (float)i, y - 58.0f, 12, 3, 1, C_WOOD, 0);
    }
    for (unsigned k = 0; k < BAND_DECKS; ++k) {
        const BandPlayer *who = &band.deck[w][k];
        if (!who->state)
            continue;
        int hand = here && k == band_hand, rests = who->state == BAND_RESTS;
        y -= deck;
        rounded(&screen, left, y, 128, deck + 3.0f, 3, paint[k], 0);
        if (hand)
            rounded(&screen, left + 2.0f, y + 1.0f, 124, deck, 6, C_YELLOW, 0);
        rounded(&screen, left + 7.0f, y + 4.0f, 114, deck - 6.0f, 5, rests ? C_DGREY : hand ? C_LIGHT : C_CREAM, 0);
        if (rests)                                                                /* its lights are out */
            paper_look(1, away > 40 ? away : 40);
        draw_who(who->bank, who->item, x, y + deck - 4.0f, 104, deck - 9.0f, p);
        if (rests)
            paper_look(0, away);
    }
    if (count)
        rounded(&screen, left - 3.0f, y - 5.0f, 134, 7, 3, C_DARK, 0);
    for (int i = -2; i <= 2; ++i)
        if (i) {
            circle(&screen, x + 22.0f * (float)i, TRACK + 6.0f, 7.5f, C_DARK, 0);
            circle(&screen, x + 22.0f * (float)i, TRACK + 6.0f, 3, C_GREY, 0);
        }
    paper_look(0, 0);
}

static void stage_train(void)
{
    Xf screen = xf(0, 0, 1, 1, 0);
    Pose p = {.eyes_shut = (uint8_t)sleeping, .sleepy = wx_w[WX_NIGHT] > .5f};
    float middle = band_wagon ? 120.0f : 148.0f;
    sky();
    ground(0);
    rounded(&screen, -4, TRACK, 248, 48, 0, C_BROWN, 0);
    for (int i = 0; i < 20; ++i)
        rounded(&screen, (float)i * 12.0f + 3.0f, TRACK + 15.0f, 7, 4, 1, C_DARK, 0);
    rounded(&screen, -4, TRACK + 12.0f, 248, 3, 0, C_GREY, 0);
    if (band_wagon < 2u)
        draw_who(BANK_VEHICLES, VEH_TRAIN, middle - 140.0f * (float)band_wagon - 116.0f, TRACK + 13.0f, 96, 80, &p);
    for (unsigned w = band_wagon ? band_wagon - 1u : 0; w < band.wagons && w <= band_wagon + 1u; ++w)
        if (w != band_wagon)
            draw_wagon(w, middle + 140.0f * ((float)w - (float)band_wagon), &p);
    draw_wagon(band_wagon, middle, &p);
    for (unsigned w = 0; w < band.wagons; ++w)                                       /* how long the train is, and where he is */
        circle(&screen, 120.0f + 14.0f * ((float)w - .5f * (float)(band.wagons - 1u)), TRACK + 29.0f, w == band_wagon ? 5.0f : 3.5f,
               w == band_wagon ? C_YELLOW : C_TAN, 0);
}

/* The band's card, down on the track where it hides nobody: what a knob or a button has just done, and how far it goes. */
static const char *deck_text;
static uint8_t deck_number, deck_now, deck_of;

static void show_deck(const char *text, int number, int now_at, int of, uint32_t now)
{
    deck_text = text;
    deck_number = (uint8_t)number;
    deck_now = (uint8_t)now_at;
    deck_of = (uint8_t)of;
    deck_at = now ? now : 1u;
    card_at = meter_at = synth_at = 0;
    frame_pending = 1;
}

static int band_card_up(uint32_t now)
{
    return age_s(deck_at, now) < 2.0f || age_s(card_at, now) < 1.2f || age_s(synth_at, now) < 2.2f;
}

static void deck_card(uint32_t now)
{
    if (!deck_at || age_s(deck_at, now) >= 2.0f)
        return;
    Xf screen = xf(0, 0, 1, 1, 0);
    char line[40];
    unsigned n = put_text(line, 0, deck_text);
    if (deck_number)
        n = put_num(line, n, deck_number);
    line[n] = 0;
    float w = (float)zh_w(&FONT_S, line) + 34.0f;
    w = fm_maxf(w, deck_of ? 132.0f : 0);
    rounded(&screen, 120.0f - w * .5f, 202, w, 36, 11, C_LIGHT, 0);
    text_center(120, deck_of ? 213 : 220, &FONT_S, line, C_DARK);
    float part = (w - 20.0f) / (float)(deck_of ? deck_of : 1);
    for (int i = 0; i < deck_of; ++i)
        rounded(&screen, 120.0f - w * .5f + 11.0f + part * (float)i, 226, part - 3.0f, 7, 2, i < deck_now ? C_ORANGE : C_CREAM, 0);
}
