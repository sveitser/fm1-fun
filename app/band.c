/* The band: a child builds a song out of players. A wagon is two bars and holds up to five players, one on each deck; the
   wagons of the train are played one after another. Nobody has to play a note: every player has eight ready-made tunes
   that all fit together (C, then F and G), with fewer or more notes, lower or higher. What was played on the keys can be
   kept as a ninth. Runs on the audio clock; band_panel.c is the buttons and knobs, train.c the picture. */
#define BD_STEPS 32u                    /* two bars of sixteenths */
#define BD_OWNER(deck) (BAND_OWNER + 10 * (int)(deck))      /* ten voices' owners for each deck */

/* A letter starts a note, c to b from middle C up and C to B an octave higher; - holds it, . is quiet. */
static const char bd_tunes[8][BD_STEPS + 1u] = {
    "c-e-g---e-g-C---a-f-a---g-b-d---", "g---e---g---e---a---f---g---d---", "c-d-e-g-e-d-c---f-g-a-C-b-g-d---",
    "C---b-a-g---e---f---a---b---g---", "e-e-e---e-e-e---f-f-a---g-g-b---", "cegCgec-g-e-c---fafCafa-g-b-g---",
    "c-------g-------a-------g-------", "c--e--g---C---g-a--f--a---b---g-",
};
static const char bd_basses[8][BD_STEPS + 1u] = {
    "c---c---g---c---f---f---g---g---", "c-------c-------f-------g-------", "c-c-g-c-c-c-g-c-f-f-c-f-g-g-d-g-",
    "c--c--g-c--c--g-f--f--a-g--g--b-", "c-C-c-C-c-C-c-C-f-F-f-F-g-G-g-G-", "c-d-e-g-c-d-e-g-f-g-a-f-g-a-b-g-",
    "c-----g-c-------f-----f-g-----g-", "..c-..c-..g-..c-..f-..f-..g-..g-",
};
static const char bd_pads[8][BD_STEPS + 1u] = {             /* chords: each note is the root of one */
    "c---------------f-------g-------", "c-------c-------f-------g-------", "c-----c---------f-----f-g-------",
    "....c-------c---....f-------g---", "c---c---c---c---f---f---g---g---", "c-----------c---f-----------g---",
    "..c-..c-..c-..c-..f-..f-..g-..g-", "c-------........f-------g-------",
};
static const char bd_beats[8][3][17] = {                    /* the low drum, the second, and the one that ticks */
    {"x.......x.......", "....x.......x...", "x.x.x.x.x.x.x.x."}, {"x...x...x...x...", "....x.......x...", "..x...x...x...x."},
    {"x.....x...x.....", "....x.......x..x", "x.x.x.x.x.x.x.x."}, {"x.......x.x.....", "....x..x....x...", "x.xxx.x.x.xxx.x."},
    {"x...............", "........x.......", "x...x...x...x..."}, {"x..x..x.x..x..x.", "....x.......x...", "x.x.x.x.x.x.x.x."},
    {"x.x.....x.x.....", "....x.x.....x.x.", "................"}, {"x.......x.......", "....x.......x...", "x.x.x.x.x.x.x.x."},
};
#define BD_ROLL 0x58889888u              /* the busiest drums: extra taps, and a run at the end of the second bar */
static const uint8_t bd_drum_notes[5] = {60, 62, 64, 65, 67};

Band band = {.wagons = 1, .speed = 2};
volatile int band_on, band_run;
volatile unsigned band_wagon, band_hand, band_step;
volatile uint32_t band_lit;

static int32_t bd_left;                                      /* until the next step */
static uint32_t bd_at, bd_gate[BAND_DECKS], bd_clock;        /* bd_at counts steps for ever; bd_at % 32 is played next */
static uint8_t bd_turn[BAND_DECKS];                          /* the voices take turns, so that a note may fade under the next */
static int bd_first;                                         /* the train has just set off: no next wagon yet */

typedef struct { uint32_t clock, at; uint8_t key, note, length; } Heard;
static Heard bd_heard[BAND_OWN];
static unsigned bd_heard_count;
static uint32_t bd_heard_last;
#define BD_NEW_PHRASE (4u * 44118u)      /* this long without a key, and the next one starts a new phrase */

int band_book(int kind, int idx)
{
    if (kind == SRC_DRUM && idx != KIT_STEEL)
        return BOOK_DRUMS;
    if (kind == SRC_INST && (idx == INST_VIOLIN || idx == INST_CLOUD))
        return BOOK_PADS;
    if (kind == SRC_INST && (idx == INST_BASS || idx == INST_ACID || idx == INST_GUGGE))
        return BOOK_BASS;
    return BOOK_TUNES;
}

static uint32_t bd_sixteenth(void)
{
    static const uint8_t bpm[BAND_SPEEDS] = {72, 88, 104, 120, 140};
    return (uint32_t)(SAMPLE_RATE * 15.0f / (float)bpm[band.speed % BAND_SPEEDS]);
}

static uint32_t bd_length(uint32_t step) { return bd_sixteenth() * (step & 1u ? 94u : 106u) / 100u; }     /* a little swing */

static int bd_letter(char c)
{
    static const uint8_t up[7] = {69, 71, 60, 62, 64, 65, 67};
    return c >= 'a' && c <= 'g' ? up[c - 'a'] : c >= 'A' && c <= 'G' ? up[c - 'A'] + 12 : 0;
}

/* the ready-made note that starts on this step, or 0, and how many steps it lasts */
static int bd_ready(const BandPlayer *p, const char *book, unsigned step, unsigned *length)
{
    int note = bd_letter(book[step]);
    unsigned from = step;
    if (!note && p->busy == 3 && step >= 2u && book[step] == '-' && book[step - 1u] == '-')
        note = bd_letter(book[from = step - 2u]);            /* busy: a long note is struck again */
    if (!note)
        return 0;
    if (p->busy < 2) {                                       /* few: the first note of each beat, or of every two */
        unsigned beat = p->busy ? 4u : 8u;
        for (unsigned i = step - step % beat; i < step; ++i)
            if (bd_letter(book[i]))
                return 0;
    }
    unsigned n = 1;
    while (from + n < BD_STEPS && book[from + n] == '-')
        ++n;
    if (from != step && n < 4u)
        return 0;
    *length = p->busy == 3 && n >= 4u ? (from == step ? 2u : n - 2u) : n;
    return note + 12 * ((int)p->high - 1);
}

static void bd_off(unsigned deck)
{
    for (int j = 0; j < 10; ++j)
        sound_note_off(BD_OWNER(deck) + j);
    bd_gate[deck] = 0;
    bd_turn[deck] ^= 5u;
    if (deck == band_hand)
        band_lit = 0;
}

static void bd_on(unsigned deck, int j, const BandPlayer *p, int note, float loud)
{
    static const float side[BAND_DECKS] = {0, 0, -.3f, .3f, .1f};
    note_pan = side[deck];
    sound_note_on(BD_OWNER(deck) + j + bd_turn[deck], p->kind, p->idx, note, loud, 1);
    note_pan = 0;
}

static void bd_light(unsigned deck, int note)
{
    if (deck == band_hand && note >= 53 && note < 53 + NKEYS)
        band_lit |= 1u << (note - 53);
}

static void bd_drum(unsigned deck, const BandPlayer *p, unsigned d, float loud)
{
    bd_on(deck, (int)d, p, bd_drum_notes[d], loud);
    sound_note_off(BD_OWNER(deck) + (int)d + bd_turn[deck]); /* it rings on by itself, and a roll ends */
}

static void bd_deck(unsigned deck, const BandPlayer *p, unsigned step)
{
    static const uint8_t mapped[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 3, 3, 2};
    int book = band_book(p->kind, p->idx);
    float lean = step % 8u == 0 ? 1.0f : step % 4u == 0 ? .9f : .8f;
    uint32_t sixteenth = bd_sixteenth();
    if (p->tune == BAND_MINE) {                              /* what was played on the keys */
        unsigned longest = 0;
        for (unsigned i = 0, j = 0; i < p->own_count && j < 3u; ++i) {
            unsigned own = p->own[i];
            if (own % BD_STEPS != step)
                continue;
            int note = (int)(own >> 5 & 127u);
            unsigned length = (own >> 12) + 1u;
            if (book == BOOK_DRUMS) {
                bd_drum(deck, p, mapped[note % 12], .62f * lean);
                continue;
            }
            if (!j)
                bd_off(deck);
            bd_on(deck, (int)j++, p, note, .62f * lean);
            bd_light(deck, note);
            longest = length > longest ? length : longest;
        }
        if (longest)
            bd_gate[deck] = longest * sixteenth * 15u / 16u;
        return;
    }
    if (book == BOOK_DRUMS) {
        const char (*beat)[17] = bd_beats[p->tune & 7u];
        for (unsigned d = 0; d < 3u && d <= p->busy; ++d)
            if (beat[d][step % 16u] == 'x')
                bd_drum(deck, p, d, (d == 2u ? .42f : .6f) * lean);
        if (p->busy == 3 && BD_ROLL >> step & 1u)
            bd_drum(deck, p, step > 26u ? 3u : 1u, .36f);
        return;
    }
    unsigned length = 0;
    int note = bd_ready(p, (book == BOOK_PADS ? bd_pads : book == BOOK_BASS ? bd_basses : bd_tunes)[p->tune & 7u], step, &length);
    if (!note)
        return;
    bd_off(deck);
    if (book == BOOK_PADS) {
        static const uint8_t chord[3] = {0, 4, 7};
        for (int j = 0; j < (cpu_load > 70u ? 1 : 3); ++j)   /* the FM-1 is busy: the root alone */
            bd_on(deck, j, p, note + chord[j], .34f);
    } else {
        bd_on(deck, 0, p, note, .62f * lean);
        bd_light(deck, note);
    }
    bd_gate[deck] = length * sixteenth * 15u / 16u;
}

static int bd_empty(unsigned wagon)
{
    for (unsigned k = 0; k < BAND_DECKS; ++k)
        if (band.deck[wagon][k].state)
            return 0;
    return 1;
}

static void bd_play(void)
{
    unsigned step = bd_at % BD_STEPS;
    if (step == 0 && band_run == BAND_SONG && !bd_first) {   /* the next wagon that has anybody in it */
        for (unsigned k = 0; k < BAND_DECKS; ++k)
            bd_off(k);
        unsigned w = band_wagon;
        for (unsigned i = 0; i < band.wagons; ++i) {
            w = (w + 1u) % band.wagons;
            if (!bd_empty(w))
                break;
        }
        band_wagon = w;
    }
    bd_first = 0;
    for (unsigned k = 0; k < BAND_DECKS; ++k) {
        const BandPlayer *p = &band.deck[band_wagon][k];
        if (p->state == BAND_PLAYS)
            bd_deck(k, p, step);
    }
    bd_left += (int32_t)bd_length(step);
    ++bd_at;
    band_step = step;
}

static void band_tick(unsigned frames)
{
    bd_clock += frames;
    if (!band_run)
        return;
    for (unsigned k = 0; k < BAND_DECKS; ++k)
        if (bd_gate[k]) {
            bd_gate[k] = bd_gate[k] > frames ? bd_gate[k] - frames : 0;
            if (!bd_gate[k])
                bd_off(k);
        }
    bd_left -= (int32_t)frames;
    if (bd_left <= 0)
        bd_play();
}

/* BAND_LOOP goes round one wagon, BAND_SONG runs the whole train from its first; from the top, unless it was going already */
void band_start(int run)
{
    int going = band_run != 0 && run == BAND_LOOP;
    if (run == BAND_SONG)
        for (band_wagon = 0; band_wagon + 1u < band.wagons && bd_empty(band_wagon);)
            ++band_wagon;
    band_run = run;
    if (going)
        return;
    for (unsigned k = 0; k < BAND_DECKS; ++k)
        bd_off(k);
    bd_at = (bd_at + BD_STEPS - 1u) / BD_STEPS * BD_STEPS;
    bd_left = 0;
    bd_first = 1;
}

void band_stop(void)
{
    band_run = 0;
    for (unsigned k = 0; k < BAND_DECKS; ++k)
        bd_off(k);
}

/* this deck, or with BAND_DECKS all of them, is quiet at once: a rest, or another wagon */
void band_hush(unsigned deck)
{
    for (unsigned k = 0; k < BAND_DECKS; ++k)
        if (deck == k || deck == BAND_DECKS)
            bd_off(k);
}

/* A key played in the band: remembered, with the step it is nearest to, in case he wants to keep it. */
void band_key(int key, int note)
{
    if (bd_heard_count && bd_clock - bd_heard_last > BD_NEW_PHRASE)
        bd_heard_count = 0;
    bd_heard_last = bd_clock;
    if (bd_heard_count == BAND_OWN) {                        /* full: the oldest goes */
        for (unsigned i = 1; i < BAND_OWN; ++i)
            bd_heard[i - 1u] = bd_heard[i];
        --bd_heard_count;
    }
    uint32_t at = bd_left < (int32_t)bd_sixteenth() / 2 ? bd_at : bd_at - 1u;
    bd_heard[bd_heard_count++] = (Heard){.clock = bd_clock, .at = at, .key = (uint8_t)key, .note = (uint8_t)note};
}

void band_key_off(int key)
{
    for (unsigned i = bd_heard_count; i > 0; --i) {
        Heard *h = &bd_heard[i - 1u];
        if (h->key != key)
            continue;
        uint32_t steps = (bd_clock - h->clock + bd_sixteenth() / 2u) / bd_sixteenth();
        if (!h->length)
            h->length = (uint8_t)(steps < 1u ? 1u : steps > 16u ? 16u : steps);
        bd_heard_last = bd_clock;
        return;
    }
}

int band_heard(void) { return (int)bd_heard_count; }

/* The phrase just played becomes this deck's own tune. It comes where it was played against the others; alone, it starts
   the loop. One shorter than a bar or half a bar goes round until the two bars are full. Returns how many notes. */
int band_keep(unsigned deck)
{
    BandPlayer *p = &band.deck[band_wagon][deck];
    if (!bd_heard_count || !p->state)
        return 0;
    int alone = 1;
    for (unsigned k = 0; k < BAND_DECKS; ++k)
        if (k != deck && band.deck[band_wagon][k].state == BAND_PLAYS)
            alone = 0;
    if (!band_run)
        alone = 1;
    uint32_t sixteenth = bd_sixteenth(), end = bd_heard[bd_heard_count - 1u].clock;
    unsigned first = bd_heard_count - 1u;
    while (first && end - bd_heard[first - 1u].clock < 31u * sixteenth)
        --first;
    const Heard *a = &bd_heard[first];
    uint32_t start = alone ? 0 : a->at, last = 0;
    for (unsigned i = first; i < bd_heard_count; ++i) {
        Heard *h = &bd_heard[i];
        h->at = alone ? (h->clock - a->clock + sixteenth / 2u) / sixteenth : h->at - start;    /* from the first note */
        last = h->at > last ? h->at : last;
    }
    unsigned round = last < 8u ? 8u : last < 16u ? 16u : 32u, kept = 0;
    int notes = (int)(bd_heard_count - first);
    for (uint32_t again = 0; again < BD_STEPS; again += round)
        for (unsigned i = first; i < bd_heard_count && kept < BAND_OWN; ++i) {
            const Heard *h = &bd_heard[i];
            unsigned length = h->length ? h->length : 2u, step = (unsigned)((start + h->at + again) % BD_STEPS);
            length = length > round ? round : length;
            p->own[kept++] = (uint16_t)(step | (unsigned)h->note << 5 | (length - 1u) << 12);
        }
    p->own_count = (uint8_t)kept;
    p->tune = BAND_MINE;
    p->state = BAND_PLAYS;
    bd_heard_count = 0;
    bd_off(deck);
    if (alone)
        band_run = 0;                                        /* from the top, so that his first note comes first */
    band_start(BAND_LOOP);
    return notes;
}
