/* The band's buttons and knobs. SEQ opens it and closes it. The five buttons FX to EDIT are the five decks of a wagon, from
   the bottom: a dark one lets somebody get on, the lit one is the player in his hand, and pressed again it rests. */
#define BAND_MAGIC 0x31444E42u          /* "BND1" */

static Band band_spare;                  /* the song before "a new song", in case that was a mistake */
static int band_unsaved, deck_down = -1, deck_was;
static uint32_t deck_down_at, save_down_at, band_changed_at;
static unsigned band_seen;               /* the wagon the picture shows */

static BandPlayer *in_hand(void) { return &band.deck[band_wagon][band_hand]; }

static int band_has_players(const Band *b)
{
    for (unsigned w = 0; w < b->wagons; ++w)
        for (unsigned k = 0; k < BAND_DECKS; ++k)
            if (b->deck[w][k].state)
                return 1;
    return 0;
}

static void band_clear(Band *b)
{
    memset(b, 0, sizeof *b);
    b->magic = BAND_MAGIC;
    b->wagons = 1;
    b->speed = 2;
}

/* The song is the one thing of his that is kept, so that it is there again tomorrow. */
static void band_load(void)
{
    int good = plat_store_load(OBJ_BAND, &band, sizeof band) == (int)sizeof band && band.magic == BAND_MAGIC &&
               band.wagons >= 1u && band.wagons <= BAND_WAGONS && band.speed < BAND_SPEEDS;
    for (unsigned w = 0; good && w < BAND_WAGONS; ++w)
        for (unsigned k = 0; good && k < BAND_DECKS; ++k) {
            BandPlayer *p = &band.deck[w][k];
            int kind, idx;
            good = p->state <= BAND_PLAYS && p->bank < BANK_COUNT && p->item < bank_sizes[p->bank] && p->busy < 4u && p->high < 3u &&
                   p->own_count <= BAND_OWN && p->tune <= (p->own_count ? BAND_MINE : BAND_MINE - 1);
            if (!good)
                break;
            source_of(p->bank, p->item, &kind, &idx);
            p->kind = (uint8_t)kind;
            p->idx = (uint8_t)idx;
        }
    if (!good)
        band_clear(&band);
    band_clear(&band_spare);
    band_on = band_run = 0;
    band_wagon = band_hand = band_seen = 0;
    band_unsaved = 0;
    deck_down = -1;
    save_down_at = 0;
}

static void band_changed(uint32_t now)
{
    band_unsaved = 1;
    band_changed_at = now;
    frame_pending = 1;
}

/* An empty song is not kept: turned off just after a slip, the FM-1 has the last one again.
   Writing it stops the sound for a hundredth of a second: soon when all is quiet, and else when he has let it play a while. */
static void band_save(uint32_t now)
{
    if (!band_unsaved || !band_has_players(&band) || now - band_changed_at < (band_run ? 10000u : 1500u) || (band_run && now - last_touch < 10000u))
        return;
    if (plat_store_save(OBJ_BAND, &band, sizeof band) == 0)
        band_unsaved = 0;
    else
        band_changed_at = now;           /* later, then */
}

/* this deck's player is in his hand: the box and the sound the knobs and keys work on are the player's */
static void band_take(unsigned k)
{
    band_hand = k;
    band_lit = 0;
    const BandPlayer *p = in_hand();
    if (p->state) {
        bank = p->bank;
        items[bank] = p->item;
    }
    frame_pending = 1;
}

static void band_take_any(void)
{
    unsigned k = band_hand;
    for (unsigned i = 0; !in_hand()->state && i < BAND_DECKS; ++i)
        band_hand = (k + i) % BAND_DECKS;
    if (!in_hand()->state)
        band_hand = 0;
    band_take(band_hand);
}

/* touching the band keeps this wagon going round */
static void band_live(void)
{
    if (band_run != BAND_LOOP)
        band_start(BAND_LOOP);
}

static int band_uses(int box, int item)
{
    for (unsigned k = 0; k < BAND_DECKS; ++k) {
        const BandPlayer *p = &band.deck[band_wagon][k];
        if (p->state && p->bank == box && p->item == item)
            return 1;
    }
    return 0;
}

/* Somebody gets on: the sound picked now, or if that one is on this wagon already, one that goes with it. */
static void band_join(unsigned k)
{
    static const uint8_t cast[BAND_DECKS][2] = {{BANK_DRUMS, KIT_ROCK}, {BANK_INSTRUMENTS, INST_BASS}, {BANK_INSTRUMENTS, INST_PIANO},
                                                {BANK_SYNTHS, INST_CLOUD - INST_SYNTH}, {BANK_DINOS, DINO_TREX}};
    BandPlayer *p = &band.deck[band_wagon][k];
    int box = bank, item = items[bank], kind, idx, same = 0;
    if (band_uses(box, item)) {
        box = cast[k][0];
        item = cast[k][1];
    }
    while (band_uses(box, item))
        item = wrap(item, 1, bank_sizes[box]);
    source_of(box, item, &kind, &idx);
    for (unsigned i = 0; i < BAND_DECKS; ++i) {
        const BandPlayer *q = &band.deck[band_wagon][i];
        same += q->state && band_book(q->kind, q->idx) == band_book(kind, idx);
    }
    *p = (BandPlayer){.state = BAND_PLAYS, .bank = (uint8_t)box, .item = (uint8_t)item, .kind = (uint8_t)kind, .idx = (uint8_t)idx,
                      .tune = (uint8_t)(3 * same % BAND_MINE), .busy = 2, .high = 1};      /* not the tune another one plays */
}

static void band_press(unsigned k, uint32_t now)
{
    BandPlayer *p = &band.deck[band_wagon][k];
    int rests = 0;
    uint32_t lock = plat_lock();
    band_live();
    deck_was = p->state;
    if (!p->state) {
        band_join(k);
        band_take(k);
    } else if (k != band_hand || p->state == BAND_RESTS) {
        p->state = BAND_PLAYS;
        band_take(k);
    } else {
        p->state = BAND_RESTS;
        band_hush(k);
        rests = 1;
    }
    plat_unlock(lock);
    if (rests)
        show_deck("休息 REST", 0, 0, 0, now);
    else
        show_card(item_name(), CARD_ITEM, now);
    band_changed(now);
}

static void band_leave(unsigned k, uint32_t now)
{
    uint32_t lock = plat_lock();
    band_hush(k);
    memset(&band.deck[band_wagon][k], 0, sizeof band.deck[0][0]);
    band_take(k);
    plat_unlock(lock);
    show_deck("再见 BYE", 0, 0, 0, now);
    band_changed(now);
}

/* PRESETS and ALGORITHM: another player on the deck in his hand, with the same tune */
static void band_swap(uint32_t now)
{
    BandPlayer *p = in_hand();
    int kind, idx;
    current_source(&kind, &idx);
    if (!p->state) {
        preview_item();
        return;
    }
    uint32_t lock = plat_lock();
    band_live();
    band_hush(band_hand);
    if (band_book(kind, idx) != band_book(p->kind, p->idx))
        p->high = 1;
    p->bank = bank;
    p->item = items[bank];
    p->kind = (uint8_t)kind;
    p->idx = (uint8_t)idx;
    p->state = BAND_PLAYS;
    plat_unlock(lock);
    band_changed(now);
}

/* KNOB1 which tune, KNOB2 few or many notes, KNOB3 low or high, KNOB4 the speed of the whole band */
static void band_turn(int *knob, uint32_t now)
{
    static const char *const heights[3] = {"低 LOW", "中 MIDDLE", "高 HIGH"};
    BandPlayer *p = in_hand();
    for (unsigned i = 0; i < 4u; ++i) {
        int by = knob[i];
        knob[i] = 0;
        if (!by || (i < 3u && !p->state))
            continue;
        uint32_t lock = plat_lock();
        if (i < 3u)
            band_live();
        if (i == 0) {
            band_hush(band_hand);
            p->tune = (uint8_t)wrap(p->tune, by, p->own_count ? BAND_MINE + 1 : BAND_MINE);
        } else if (i == 1) {
            p->busy = (uint8_t)clamp(p->busy + by, 0, 3);
        } else if (i == 2) {
            p->high = (uint8_t)clamp(p->high + by, 0, 2);
        } else {
            band.speed = (uint8_t)clamp(band.speed + by, 0, BAND_SPEEDS - 1);
        }
        plat_unlock(lock);
        if (i == 0 && p->tune == BAND_MINE)
            show_deck("我的曲子 MY TUNE", 0, 0, 0, now);
        else if (i == 0)
            show_deck("曲子 TUNE ", p->tune + 1, p->tune + 1, BAND_MINE, now);
        else if (i == 1)
            show_deck("音符 NOTES", 0, p->busy + 1, 4, now);
        else if (i == 2)
            show_deck(heights[p->high], 0, p->high + 1, 3, now);
        else
            show_deck("速度 SPEED ", band.speed + 1, band.speed + 1, BAND_SPEEDS, now);
        band_changed(now);
    }
}

static void show_wagon(uint32_t now) { show_deck("车厢 WAGON ", (int)band_wagon + 1, 0, 0, now); }

/* SAVE hooks on another wagon, a copy of this one; held, it unhooks this one */
static void band_hook(uint32_t now)
{
    if (band.wagons == BAND_WAGONS || !band_has_players(&band)) {
        show_wagon(now);
        return;
    }
    uint32_t lock = plat_lock();
    band_live();
    for (unsigned w = band.wagons; w > band_wagon; --w)
        memcpy(band.deck[w], band.deck[w - 1u], sizeof band.deck[0]);
    ++band.wagons;
    ++band_wagon;
    plat_unlock(lock);
    show_wagon(now);
    band_changed(now);
}

static void band_unhook(uint32_t now)
{
    if (band.wagons > 1u) {
        uint32_t lock = plat_lock();
        band_live();
        band_hush(BAND_DECKS);
        for (unsigned w = band_wagon; w + 1u < band.wagons; ++w)
            memcpy(band.deck[w], band.deck[w + 1u], sizeof band.deck[0]);
        --band.wagons;
        memset(band.deck[band.wagons], 0, sizeof band.deck[0]);
        if (band_wagon == band.wagons)
            --band_wagon;
        band_take_any();
        plat_unlock(lock);
        band_changed(now);
    }
    show_wagon(now);
}

/* SELECT walks along the train; the wagon he stops at goes round */
static void band_walk(int by, uint32_t now)
{
    unsigned to = (unsigned)clamp((int)band_wagon + by, 0, (int)band.wagons - 1);
    uint32_t lock = plat_lock();
    band_live();
    if (to != band_wagon) {
        band_hush(BAND_DECKS);
        band_wagon = to;
        band_take_any();
    }
    plat_unlock(lock);
    show_wagon(now);
}

static void band_play(uint32_t now)
{
    uint32_t lock = plat_lock();
    if (band_run == BAND_SONG || (band_run && band.wagons == 1u))
        band_stop();
    else if (band_has_players(&band))
        band_start(BAND_SONG);
    plat_unlock(lock);
    frame_pending = 1;
    (void)now;
}

static void band_rec(uint32_t now)
{
    uint32_t lock = plat_lock();
    int heard = band_heard(), kept = 0;
    if (heard && !in_hand()->state) {
        band_join(band_hand);
        band_take(band_hand);
    }
    if (heard)
        kept = band_keep(band_hand);
    plat_unlock(lock);
    if (kept)
        band_changed(now);
    show_deck(kept ? "我的曲子 MY TUNE" : "弹一弹 PLAY A TUNE", 0, 0, 0, now);
}

/* Hold SEQ: a new, empty song. Held once more before anybody gets on, it brings the old one back. */
static void band_fresh(uint32_t now)
{
    uint32_t lock = plat_lock();
    band_stop();
    int fresh = band_has_players(&band);
    if (fresh) {
        band_spare = band;
        band_clear(&band);
    } else if (band_has_players(&band_spare)) {
        band = band_spare;
    }
    band_wagon = 0;
    band_take_any();
    if (band_has_players(&band))
        band_start(BAND_LOOP);
    plat_unlock(lock);
    show_deck(band_has_players(&band) ? "老歌 OLD SONG" : "新歌 NEW SONG", 0, 0, 0, now);
    band_changed(now);
}

static void band_toggle(uint32_t now)
{
    stop_shows();
    teach_on = 0;
    select_at = song_card_at = 0;
    uint32_t lock = plat_lock();
    band_on = !band_on;
    if (band_on) {
        sound_say(-1);
        band_take_any();
        if (band_has_players(&band))
            band_start(BAND_LOOP);
    }
    plat_unlock(lock);
    if (band_on)
        show_deck("乐队 THE BAND", 0, 0, 0, now);
    else
        show_card(item_name(), CARD_ITEM, now);
}

/* A button while the band is open: 1 if it was one of the band's. */
static int band_button(unsigned button, uint32_t now)
{
    static const int8_t deck_of[NB] = {[B_FX] = 1, [B_SEL] = 2, [B_ENV] = 3, [B_LFO] = 4, [B_EDIT] = 5};
    if (!band_on || !(deck_of[button] || button == B_SAVE || button == B_PLAY || button == B_REC))
        return 0;
    wake_up(now);
    if (deck_of[button]) {
        deck_down = deck_of[button] - 1;
        deck_down_at = now;
        band_press((unsigned)deck_down, now);
    } else if (button == B_SAVE) {
        save_down_at = now ? now : 1u;
    } else if (button == B_PLAY) {
        band_play(now);
    } else {
        band_rec(now);
    }
    return 1;
}

/* What is held long enough takes away; and the picture follows the train. */
static void band_panel(uint32_t buttons, uint32_t now)
{
    static const uint8_t button_of[BAND_DECKS] = {B_FX, B_SEL, B_ENV, B_LFO, B_EDIT};
    if (band_on && deck_down >= 0) {
        if (!(buttons & 1u << button_of[deck_down])) {
            deck_down = -1;
        } else if (deck_was && now - deck_down_at >= HOLD_MS) {      /* one that has just got on stays */
            band_leave((unsigned)deck_down, now);
            deck_down = -1;
        }
    }
    if (band_on && save_down_at) {
        if (!(buttons & 1u << B_SAVE)) {
            save_down_at = 0;
            band_hook(now);
        } else if (now - save_down_at >= HOLD_MS) {
            save_down_at = 0;
            band_unhook(now);
        }
    }
    if (band_seen != band_wagon) {
        band_seen = band_wagon;
        if (band_on)
            band_take(band_hand);
    }
    band_save(now);
}

static uint32_t band_buttons(uint32_t *mid, uint32_t *dark)
{
    static const uint8_t button_of[BAND_DECKS] = {B_FX, B_SEL, B_ENV, B_LFO, B_EDIT};
    uint32_t lit = 1u << B_SEQ | (band_run ? LED_PLAY_GREEN : 0);
    for (unsigned k = 0; k < BAND_DECKS; ++k) {
        unsigned state = band.deck[band_wagon][k].state;
        uint32_t bit = 1u << button_of[k];
        if (!state)
            *dark |= bit;
        else if (state == BAND_PLAYS && k == band_hand)
            lit |= bit;
        else if (state == BAND_PLAYS)
            *mid |= bit;
    }
    if (band_heard())
        *mid |= 1u << B_REC;             /* there is something to keep */
    return lit;
}
