/* Wanjufang (玩具房), a Mandarin fork of Playroom: a toy firmware for the M-VAVE FM-1.
   PRESET picks a bank of sounds (animals, dinosaurs, vehicles, instruments, synths, drums, sea, space, monsters, Fasnacht), ALGORITHM picks who plays,
   SELECT picks a song, PLAY plays it in that sound, REC plays along with it (the next key lights up).
   SEQ opens the band, where he builds a song of his own: players on the decks of a wagon, and wagons in a train.
   K1-K4 are Weather, Friends, Silly and Echo, or, with GLO lit, a synth's Detune, Feedback, Cutoff and Wobble.
   Every other button is a toy sound, and tears up the song while one plays. The band's song is the one thing saved. */
#include <stddef.h>
#include "fastmath.h"
#include "sound.h"

enum { BANK_ANIMALS, BANK_DINOS, BANK_VEHICLES, BANK_INSTRUMENTS, BANK_SYNTHS, BANK_DRUMS, BANK_SEA, BANK_SPACE, BANK_MONSTERS, BANK_FASNACHT, BANK_COUNT };   /* Fasnacht last: one turn left of the animals */
static const char *const bank_names[BANK_COUNT] = {"动物", "恐龙", "交通工具", "乐器", "合成器", "打鼓", "海底世界", "太空", "怪兽", "狂欢节"};
static const uint8_t bank_sizes[BANK_COUNT] = {ANIMAL_COUNT, DINO_COUNT, VEH_COUNT, INST_BANK, SYNTH_COUNT, KIT_BANK, SEA_COUNT, SPACE_COUNT, MON_COUNT, FAS_COUNT};

#define NAP_MS 60000u
#define SONG_IDLE_MS (30u * 60000u)
#define DEEP_NAP_MS 120000u          /* two minutes into a nap: lowest backlight, every light off */
#define MASH_COUNT 6
#define MASH_WINDOW_MS 800u
#define PARTY_MS 2600u

static uint8_t bank, items[BANK_COUNT], song;
static int show_load;            /* the engine's load on screen (the grown-ups' corner) */
#define GROWN_UP_MS 3000u
static int grown_up;             /* both OCT buttons held long enough */
static uint8_t saved_colour, saved_off;
static unsigned teach_pos;
static int teach_on;                    /* REC: play along with the song SELECT shows */
static int octave, chord_mode;          /* chord_mode: ARP makes every key play a chord */                     /* OCT- and OCT+: -2 .. +2 octaves for the panel keys */
static const char *const octave_names[5] = {"很低", "低音", "中音", "高音", "很高"};
static uint32_t select_at;             /* last SELECT turn: PLAY blinks to say "press me" */
static uint32_t panel_buttons, panel_keys;
static uint32_t last_input, last_touch, party_at, nap_at;
static uint32_t mash_times[MASH_COUNT];
static unsigned mash_cursor;
static int sleeping, deep_sleep;
#define HOLD_MS 700u
static uint32_t rec_down_at, seq_down_at;      /* REC and SEQ do something else when held; 0 once that has happened */

/* Light runs out along the keys from every note you play. */
#define RIPPLES 4u
#define RIPPLE_MS 34u
static struct { uint32_t at; uint8_t key; } ripples[RIPPLES];
static unsigned ripple_cursor;
static uint32_t previous_lights = UINT32_MAX, previous_keys = UINT32_MAX, previous_mid = UINT32_MAX, previous_dim = UINT32_MAX,
                previous_button_mid = UINT32_MAX, previous_button_dim = UINT32_MAX;

/* The order ALGORITHM turns through: the favourites first. A bank without one goes in its own order. */
static const uint8_t animal_order[ANIMAL_COUNT] = {
    AN_PONY, AN_RHINO, AN_LION, AN_HIPPO, AN_GIRAFFE, AN_ELEPHANT, AN_DOG, AN_CAT, AN_DUCK, AN_COW, AN_FROG, AN_PIG, AN_SHEEP,
    AN_CHICK, AN_ROOSTER, AN_BIRD, AN_OWL, AN_DONKEY, AN_GOAT,
};
static const uint8_t vehicle_order[VEH_COUNT] = {
    VEH_PLANE, VEH_TRAIN, VEH_CAR, VEH_FIRE, VEH_POLICE, VEH_ROCKET, VEH_TRACTOR, VEH_BOAT, VEH_BIKE,
};
static const uint8_t *const bank_order[BANK_COUNT] = {[BANK_ANIMALS] = animal_order, [BANK_VEHICLES] = vehicle_order};

static int wrap(int value, int step, int count) { return ((value + step) % count + count) % count; }

/* where the bank's item stands in its order */
static int item_place(void)
{
    int place = 0;
    if (!bank_order[bank])
        return items[bank];
    while (bank_order[bank][place] != items[bank])
        ++place;
    return place;
}

/* what plays when a box's item is picked */
static void source_of(int box, int item, int *kind, int *idx)
{
    switch (box) {
    case BANK_ANIMALS: *kind = SRC_ANIMAL; *idx = item; break;
    case BANK_DINOS: *kind = SRC_ANIMAL; *idx = ANIMAL_COUNT + item; break;   /* a dinosaur's roar is one more animal call */
    case BANK_INSTRUMENTS: *kind = SRC_INST; *idx = item; break;
    case BANK_SYNTHS: *kind = SRC_INST; *idx = INST_SYNTH + item; break;
    case BANK_DRUMS: *kind = SRC_DRUM; *idx = item; break;
    case BANK_SEA: *kind = SRC_SEA; *idx = item; break;
    case BANK_FASNACHT:
        *kind = item == FAS_DRUM ? SRC_DRUM : SRC_INST;
        *idx = item == FAS_DRUM ? KIT_BASEL : item == FAS_PICCOLO ? INST_PICCOLO : item == FAS_GUGGE ? INST_GUGGE : INST_WAGGIS;
        break;
    case BANK_SPACE: *kind = SRC_SPACE; *idx = item; break;
    case BANK_MONSTERS: *kind = SRC_MONSTER; *idx = item; break;
    default: *kind = SRC_VEHICLE; *idx = item; break;
    }
}

static void current_source(int *kind, int *idx) { source_of(bank, items[bank], kind, idx); }

/* a kit whose five sounds sit on the drum keys (the steel drum plays every key) */
static int on_drum_keys(void)
{
    int kind, idx;
    current_source(&kind, &idx);
    return kind == SRC_DRUM && idx != KIT_STEEL;
}

static void start_party(uint32_t now);
static void load_settings(void);
static void synth_reset(void);
static void band_load(void);
static uint32_t band_buttons(uint32_t *mid, uint32_t *dark);

#include "display.c"

static const char *item_name(void)
{
    int kind, idx;
    current_source(&kind, &idx);
    return bank == BANK_DINOS ? dino_names[items[bank]] : bank == BANK_FASNACHT ? fas_names[items[bank]] : bank == BANK_SYNTHS ? synth_names[items[bank]] : kind == SRC_ANIMAL ? animal_names[idx] : kind == SRC_INST ? instrument_names[idx] :
           kind == SRC_VEHICLE ? vehicle_names[idx] : kind == SRC_SEA ? sea_names[idx] :
           kind == SRC_SPACE ? space_names[idx] :
           kind == SRC_MONSTER ? monster_names[idx] : kit_names[idx];
}


void app_init(void)
{
    bank = BANK_ANIMALS;
    for (unsigned i = 0; i < BANK_COUNT; ++i)
        items[i] = bank_order[i] ? bank_order[i][0] : 0;
    song = 0;
    teach_pos = 0;
    teach_on = 0;
    octave = 0;
    chord_mode = 0;
    select_at = 0;
    knob_size = 50;
    knob_friends = 0;
    knob_silly = 0;
    knob_night = 10;
    knob_snow = 1;
    knob_echo = 0;
    panel_buttons = panel_keys = 0;
    sleeping = 0;
    mash_cursor = 0;
    memset(mash_times, 0, sizeof mash_times);
    party_at = nap_at = 0;
    rec_down_at = seq_down_at = 0;
    memset(ripples, 0, sizeof ripples);
    ripple_cursor = 0;
    cc_state = CC_OFF;
    cc_lit = 0;
    grown_up = 0;
    synth_reset();
    load_settings();
    sound_reset();
    band_load();
    plat_cpu2_set(1);
}

/* With the screen off the picture is black and the backlight at its lowest: the FM-1 cannot switch it off and on again. */
static void backlight(uint32_t level)
{
    plat_backlight(screen_off && !grown_up ? PLAT_BACKLIGHT_MIN : level);
}

static void wake_up(uint32_t now)
{
    last_input = last_touch = now;
    if (!sleeping)
        return;
    sleeping = 0;
    deep_sleep = 0;
    backlight(PLAT_BACKLIGHT_FULL);
    uint32_t lock = plat_lock();
    toy_start(TOY_WAKE);
    plat_unlock(lock);
    frame_pending = 1;
}

/* The song, the band and Copycat take turns: starting one stops the others. */
static void stop_shows(void)
{
    copycat_stop();
    uint32_t lock = plat_lock();
    if (song_playing)
        song_stop();
    if (band_run)
        band_stop();
    plat_unlock(lock);
}

static void fall_asleep(uint32_t now)
{
    stop_shows();
    band_on = 0;
    synth_reset();
    sleeping = 1;
    nap_at = now;   /* the nap is silent: Zz on screen only */
    backlight(8);
    frame_pending = 1;
}

static void start_party(uint32_t now)
{
    party_at = now ? now : 1u;
    uint32_t lock = plat_lock();
    toy_start(TOY_PARTY);
    plat_unlock(lock);
    frame_pending = 1;
}

static void preview_item(void)
{
    int kind, idx;
    current_source(&kind, &idx);
    uint32_t lock = plat_lock();
    if (song_playing || band_run) { /* the song itself shows off the new sound */
        plat_unlock(lock);
        return;
    }
    sound_preview(kind, idx, kind == SRC_DRUM && idx != KIT_STEEL ? 60 : 65 + 12 * octave);
    plat_unlock(lock);
}

/* the friendly voice says who it is, in the three boxes whose names a small child knows; the others play a note instead */
static void say_item(void)
{
    static const int8_t first[BANK_COUNT] = {[BANK_ANIMALS] = VOICE_ANIMALS + 1, [BANK_DINOS] = VOICE_DINOS + 1, [BANK_VEHICLES] = VOICE_VEHICLES + 1};
    uint32_t lock = plat_lock();
    sound_say(first[bank] ? first[bank] - 1 + items[bank] : -1);
    plat_unlock(lock);
    preview_item();
}

static void key_down(unsigned key, unsigned velocity, uint32_t now)
{
    int kind, idx, note = 53 + (int)key;
    current_source(&kind, &idx);
    float v = .45f + .55f * (float)velocity / 127.0f;
    uint32_t lock = plat_lock();
    sound_note_on((int)key, kind, idx, note + 12 * octave, v * friends_norm(), 0);
    sound_friends_on((int)key, kind, idx, note + 12 * octave, v);
    if (chord_mode && kind != SRC_DRUM) {
        /* a chord that always fits the C major keys: the 3rd and 5th up the white-key scale; black keys get a major chord */
        static const int8_t scale[7] = {0, 2, 4, 5, 7, 9, 11};
        int pc = note % 12, third = 4, fifth = 7;
        for (int i = 0; i < 7; ++i)
            if (scale[i] == pc) {
                third = (scale[(i + 2) % 7] - pc + 12) % 12;
                fifth = (scale[(i + 4) % 7] - pc + 12) % 12;
            }
        sound_note_on(CHORD_OWNER + (int)key, kind, idx, note + 12 * octave + third, v * .7f * friends_norm(), 0);
        sound_note_on(CHORD_OWNER + 30 + (int)key, kind, idx, note + 12 * octave + fifth, v * .7f * friends_norm(), 0);
    }
    if (band_on)
        band_key((int)key, note + 12 * octave);
    int playing = song_playing;
    plat_unlock(lock);
    if (!band_on)
        frame_pending = 1;            /* it may take a card away, or show the next note */
    ripples[ripple_cursor++ % RIPPLES].at = now ? now : 1u;
    ripples[(ripple_cursor - 1u) % RIPPLES].key = (uint8_t)key;
    copycat_key(key, now);
    song_card_at = 0;                 /* playing brings you back to your sound */
    if (teach_on && !playing) {
        const Song *s = &songs[song];
        if (note == song_note(s, teach_pos)) {
            ++teach_pos;
            if (teach_pos >= s->count)
                teach_pos = 0;        /* and round again */
        }
    }
    mash_times[mash_cursor++ % MASH_COUNT] = now ? now : 1u;
    unsigned recent = 0;
    for (unsigned i = 0; i < MASH_COUNT; ++i)
        recent += mash_times[i] && now - mash_times[i] < MASH_WINDOW_MS;
    if (cc_state == CC_OFF && !band_on && recent >= MASH_COUNT && now - party_at > PARTY_MS) {
        start_party(now);
        memset(mash_times, 0, sizeof mash_times);
    }
}

/* While a song plays, seven of the toy buttons tear it up for as long as they are held (MANGLE_* in sound.h) */
static const int8_t mangle_of[NB] = {
    [B_FX] = MANGLE_STUTTER + 1, [B_SEL] = MANGLE_FAST + 1, [B_ENV] = MANGLE_TAPE + 1, [B_LFO] = MANGLE_WOBBLE + 1,
    [B_EDIT] = MANGLE_SCRAMBLE + 1, [B_SAVE] = MANGLE_BACK + 1, [B_SEQ] = MANGLE_CRUNCH + 1,
};

static void mangle_song(uint32_t buttons)
{
    unsigned fx = 0;
    if (song_playing)
        for (unsigned i = 0; i < NB; ++i)
            if (mangle_of[i] && buttons & 1u << i)
                fx |= 1u << (mangle_of[i] - 1);
    song_fx = (uint8_t)fx;
}

static void press_toy(unsigned button, uint32_t now)
{
    static const uint8_t toy_of[NB] = {
        [B_FX] = TOY_BOING, [B_SEL] = TOY_POP, [B_ENV] = TOY_WHOOSH, [B_LFO] = TOY_SIREN, [B_EDIT] = TOY_HONK,
        [B_HOME] = TOY_YAWN, [B_SAVE] = TOY_TADA, [B_ARP] = TOY_SPARKLE,
        [B_REC] = TOY_ZAP, [B_OCTDN] = TOY_SLIDE_DOWN, [B_OCTUP] = TOY_SLIDE_UP,
    };
    int kind = toy_of[button];
    if (song_playing && mangle_of[button]) {
        wake_up(now);
        return;
    }
    if (button == B_HOME) {
        if (!sleeping)
            fall_asleep(now);
        return;
    }
    wake_up(now);
    uint32_t lock = plat_lock();
    toy_start(kind);
    plat_unlock(lock);
}

static void shift_octave(int step, uint32_t now)
{
    wake_up(now);
    octave = clamp(octave + step, -2, 2);
    show_card(octave_names[octave + 2], CARD_ITEM, now);
    preview_item();
}

static void toggle_song(uint32_t now)
{
    int kind, idx;
    current_source(&kind, &idx);
    uint32_t lock = plat_lock();
    if (song_playing) {
        song_stop();
    } else {
        song_index = song;            /* always start the song SELECT shows */
        song_start(kind, idx);
    }
    int playing = song_playing;
    plat_unlock(lock);
    if (playing) {
        teach_pos = 0;
    }
    frame_pending = 1;
}

/* a playing song carries on in whatever sound is picked now */
static void follow_sound(void)
{
    int kind, idx;
    current_source(&kind, &idx);
    uint32_t lock = plat_lock();
    if (song_playing)
        song_set_source(kind, idx);
    plat_unlock(lock);
}

static void turn_knob(volatile uint8_t *value, int steps, const char *label, uint32_t now)
{
    *value = (uint8_t)clamp((int)*value + steps * 4, 0, 100);
    show_meter(label, *value, now);
}

static void update_lights(uint32_t now, uint32_t buttons, uint32_t keys)
{
    uint32_t all_keys = (1u << NKEYS) - 1u;
    uint32_t lit = keys, mid = 0, dim = all_keys;
    int glow = 1;
    uint32_t lock = plat_lock();
    int playing = song_playing;
    unsigned pos = song_pos, index = song_index;
    uint32_t sung = band_lit, button_mid = 0, dark = 0;
    plat_unlock(lock);
    if (sleeping) {
        unsigned at = (now / 160u) % (2u * NKEYS - 2u);
        unsigned k = at < NKEYS ? at : 2u * NKEYS - 2u - at;
        mid = 1u << k;
        dim = 0;
    } else if (now - party_at < PARTY_MS) {
        uint32_t seed = (now / 80u) * 2654435761u;
        for (unsigned i = 0; i < NKEYS; ++i) {
            seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
            if (seed & 1u) lit |= 1u << i;
        }
    } else if (cc_state != CC_OFF) {
        lit |= cc_lit;
        mid = cc_state == CC_TURN ? copycat_pad_mask() : 0;   /* only the keys that count glow */
        dim = 0;
    } else if (band_on) {
        lit |= sung;                      /* the player in his hand shows its notes */
        if (on_drum_keys()) {
            mid |= DRUM_KEYS;
            dim = 0;
        }
    } else if (playing) {
        const Song *s = &songs[index];
        int now_key = song_note(s, pos) - 53, next_key = song_note(s, pos + 1u) - 53;
        if (now_key >= 0 && now_key < NKEYS) lit |= 1u << now_key;
        if (next_key >= 0 && next_key < NKEYS && next_key != now_key) mid |= 1u << next_key;
    } else if (teach_on) {
        int target = song_note(&songs[song], teach_pos) - 53;
        if (target >= 0 && target < NKEYS)
            lit |= 1u << target;          /* steady and full: Brian preferred solid to blinking */
        dim = 0;
        glow = 0;
    } else if (on_drum_keys()) {
        mid |= DRUM_KEYS;                 /* only the drum keys glow; the rest are dark and silent */
        dim = 0;
    } else {
        for (unsigned i = 0; i < RIPPLES; ++i) {
            unsigned reach = (now - ripples[i].at) / RIPPLE_MS;
            if (!ripples[i].at || reach < 1u || reach > 8u)
                continue;
            uint32_t ring = (1u << ripples[i].key) << reach | (1u << ripples[i].key) >> reach;
            if (reach <= 4u)
                lit |= ring & all_keys;
            else
                mid |= ring & all_keys;
        }
    }
    uint32_t toys_lit = buttons & ~(1u << B_PLAY);
    if (octave < 0) toys_lit |= 1u << B_OCTDN;      /* a lit OCT button says the keys are shifted */
    if (octave > 0) toys_lit |= 1u << B_OCTUP;
    if (chord_mode) toys_lit |= 1u << B_ARP;        /* a lit ARP says chords are on */
    if (band_on && !sleeping) toys_lit |= band_buttons(&button_mid, &dark);
    if (synth_on) toys_lit |= 1u << B_GLO;          /* a lit GLO says the knobs are a synth */
    if (teach_on || cc_state != CC_OFF) toys_lit |= 1u << B_REC;          /* a lit REC says you're playing along */
    uint32_t button_dim = (((1u << NB) - 1u) & ~(1u << B_PLAY)) | LED_PLAY_GREEN;
    button_dim &= ~dark;
    if (sleeping)
        button_dim = 0;
    if (playing)
        toys_lit |= LED_PLAY_GREEN;
    else if (select_at && now - select_at < 6000u && ((now / 250u) & 1u) == 0)
        toys_lit |= LED_PLAY_GREEN;           /* a song was just picked: PLAY blinks green until pressed */
    if (deep_sleep) {
        toys_lit = lit = mid = dim = button_mid = 0;
        button_dim = 0;
        glow = 0;
    }
    if (toys_lit != previous_lights || lit != previous_keys || mid != previous_mid || dim != previous_dim ||
        button_mid != previous_button_mid || button_dim != previous_button_dim) {
        plat_lights(toys_lit, lit, button_dim, dim, glow);
        plat_lights_mid(button_mid & ~toys_lit, mid & ~lit);
        previous_lights = toys_lit;
        previous_keys = lit;
        previous_mid = mid;
        previous_dim = dim;
        previous_button_mid = button_mid;
        previous_button_dim = button_dim;
    }
}

/* The grown-ups' corner: hold both OCT buttons for three seconds, keep holding, and turn SELECT for less or more colour
   on the screen, or, one click below grey, no picture at all. It is saved when they let go. HOME, meanwhile, shows or hides the sound engine's load. */
#define SETTINGS_MAGIC 0x574A4631u      /* "WJF1" */
typedef struct { uint32_t magic; uint8_t colour, screen_off, spare[2]; } Settings;

static void load_settings(void)
{
    Settings s;
    colour = saved_colour = COLOUR_FIRST;
    screen_off = saved_off = 0;
    if (plat_store_load(OBJ_SETTINGS, &s, sizeof s) == (int)sizeof s && s.magic == SETTINGS_MAGIC && s.colour <= 100u) {
        colour = saved_colour = s.colour;
        screen_off = saved_off = s.screen_off == 1u;
    }
}

static void grown_ups(uint32_t buttons, uint32_t now)
{
    static uint32_t since;
    static int octave_before;
    uint32_t both = (1u << B_OCTDN) | (1u << B_OCTUP);
    if (!(buttons & both))
        octave_before = octave;
    if ((buttons & both) != both) {
        since = 0;
        if (grown_up && (colour != saved_colour || screen_off != saved_off)) {
            Settings s = {.magic = SETTINGS_MAGIC, .colour = colour, .screen_off = screen_off};
            if (plat_store_save(OBJ_SETTINGS, &s, sizeof s) == 0) {
                saved_colour = colour;
                saved_off = screen_off;
            }
        }
        if (grown_up) {
            grown_up = 0;
            frame_pending = 1;
            backlight(PLAT_BACKLIGHT_FULL);
        }
    } else if (!since) {
        since = now ? now : 1u;
    } else if (!grown_up && now - since > GROWN_UP_MS) {
        grown_up = 1;
        octave = octave_before;       /* the two buttons were not about the octave */
        backlight(PLAT_BACKLIGHT_FULL);
        frame_pending = 1;
    }
}

/* GLO switches the four knobs over: from weather, friends, silly and echo to a synth's detune, feedback, cutoff and
   wobble, and back. GLO stays lit meanwhile and does nothing else; the sound glides back to clean when it goes off, and
   the synth's knobs stay where they were until a nap. */
static void synth_reset(void)
{
    static const uint8_t first[SYNTH_KNOBS] = {25, 30, 55, 0};      /* heard at once, and room to go either way */
    synth_on = 0;
    for (unsigned i = 0; i < SYNTH_KNOBS; ++i)
        synth_knob[i] = first[i];
}

static void synth_turn(int *knob, uint32_t now)
{
    for (unsigned i = 0; synth_on && i < SYNTH_KNOBS; ++i) {
        if (!knob[i])
            continue;
        synth_knob[i] = (uint8_t)clamp((int)synth_knob[i] + 5 * knob[i], 0, 100);
        knob[i] = 0;
        show_synth((int)i, now);
    }
}

static void toggle_play_along(uint32_t now)
{
    if (cc_state != CC_OFF) {
        copycat_stop();
        show_card("再见！", CARD_ITEM, now);
        return;
    }
    teach_on = !teach_on;
    teach_pos = 0;
    select_at = 0;
    song_card_at = 0;
    show_card(teach_on ? "跟我弹！" : "随便弹！", CARD_ITEM, now);
    frame_pending = 1;
}

static void start_copycat(uint32_t now)
{
    wake_up(now);
    stop_shows();
    teach_on = 0;
    select_at = song_card_at = 0;
    copycat_start(now);
}

#include "band_panel.c"

static void panel_input(void)
{
    touch_poll();
    uint32_t now = plat_ms();
    uint32_t buttons = plat_buttons();
    grown_ups(buttons, now);
    uint32_t pressed = buttons & ~panel_buttons;
    uint32_t keys = touch_keys();
    uint32_t changed = keys ^ panel_keys;
    int preset = plat_enc(EN_PRESET), algo = plat_enc(EN_ALGO), select = plat_enc(EN_SELECT);
    int knob[4];
    for (unsigned i = 0; i < 4; ++i)
        knob[i] = plat_enc(EN_K1 + i);
    int turned = preset || algo || select || knob[0] || knob[1] || knob[2] || knob[3];

    if (turned)
        wake_up(now);
    if (synth_on)
        turned = preset || algo || select;       /* no click: the knobs themselves are heard */
    synth_turn(knob, now);
    if (band_on)
        band_turn(knob, now);
    if (grown_up && select) {
        int step = clamp((screen_off ? -1 : (int)colour / 5) + select, -1, 20);
        screen_off = step < 0;
        colour = (uint8_t)(screen_off ? 0 : 5 * step);
        paper_palette();
        frame_pending = 1;
        select = 0;
    }
    if (turned) {
        uint32_t lock = plat_lock();
        sound_click();
        plat_unlock(lock);
    }
    if (preset) {
        bank = (uint8_t)wrap(bank, preset, BANK_COUNT);
        follow_sound();
        song_card_at = 0;
        show_card(bank_names[bank], CARD_BANK, now);
        if (band_on)
            band_swap(now);
        else
            say_item();
        frame_pending = 1;
    }
    if (algo) {
        int place = wrap(item_place(), algo, bank_sizes[bank]);
        items[bank] = bank_order[bank] ? bank_order[bank][place] : (uint8_t)place;
        follow_sound();
        song_card_at = 0;
        show_card(item_name(), CARD_ITEM, now);
        if (band_on)
            band_swap(now);
        else
            say_item();
        frame_pending = 1;
    }
    if (select && band_on) {
        band_walk(select, now);
    } else if (select) {
        song = (uint8_t)wrap(song, select, SONG_COUNT);
        select_at = now ? now : 1u;
        song_card_at = select_at;     /* the song card stays while you turn, then hides itself */
        teach_pos = 0;
        frame_pending = 1;
        uint32_t lock = plat_lock();
        int playing = song_playing;
        plat_unlock(lock);
        if (playing) {
            toggle_song(now);
            toggle_song(now);
        }
    }
    /* K1 weather, K2 friends, K3 silly, K4 echo (Brian's order) */
    if (knob[0]) {
        /* five weathers, one per click: no in-between stops. Snow has three clicks: snow, heavy snow, a blizzard */
        static const char *const weather_names[5] = {"晴天", "下雨", "下雪", "日落", "夜晚"};
        static const char *const snow_names[3] = {"下雪", "大雪", "暴风雪"};
        int zone = (int)knob_night / 20, stop = zone + (zone > 2 ? 2 : zone == 2 ? (int)knob_snow - 1 : 0);
        stop = clamp(stop + (knob[0] > 0 ? 1 : -1), 0, 6);
        zone = stop < 2 ? stop : stop > 4 ? stop - 2 : 2;
        knob_snow = (uint8_t)(zone == 2 ? stop - 1 : 1);
        knob_night = (uint8_t)(10 + zone * 20);
        static const char *const space_weather[5] = {"晴天", "流星雨", "星尘", "日落", "夜晚"};
        static const char *const sea_weather[5] = {"阳光", "泡泡", "闪闪", "日落", "深海"};
        show_meter(bank == BANK_SPACE ? space_weather[zone] : bank == BANK_SEA ? sea_weather[zone] : zone == 2 ? snow_names[knob_snow - 1] : weather_names[zone], (unsigned)(6 + stop * 14), now);
    }
    if (knob[1]) {
        /* friends, one per click, up to four */
        static const char *const friend_names[5] = {"没朋友", "1个朋友", "2个朋友", "3个朋友", "4个朋友"};
        knob_friends = (uint8_t)clamp((int)knob_friends + (knob[1] > 0 ? 1 : -1), 0, 4);
        show_meter(friend_names[knob_friends], knob_friends * 25u, now);
        frame_pending = 1;
    }
    if (knob[2]) turn_knob(&knob_silly, knob[2], "搞怪", now);
    if (knob[3]) turn_knob(&knob_echo, knob[3], "回声", now);

    for (unsigned i = 0; i < NB; ++i) {
        if (!(pressed & (1u << i)))
            continue;
        if (band_button(i, now))
            continue;
        if (i == B_PLAY) {
            wake_up(now);
            uint32_t lock = plat_lock();
            song_index = song;
            plat_unlock(lock);
            select_at = 0;
            song_card_at = 0;
            if (cc_state != CC_OFF)
                stop_shows();         /* PLAY always stops what is going */
            else
                toggle_song(now);
        } else if (i == B_REC) {
            wake_up(now);
            rec_down_at = now ? now : 1u;
        } else if (i == B_SEQ && !song_playing) {
            wake_up(now);
            seq_down_at = now ? now : 1u;
        } else if (i == B_OCTDN || i == B_OCTUP) {
            shift_octave(i == B_OCTUP ? 1 : -1, now);
        } else if (i == B_HOME && grown_up) {
            show_load = !show_load;
            frame_pending = 1;
        } else if (i == B_GLO) {
            wake_up(now);
            synth_on = !synth_on;
            show_synth(-1, now);
        } else if (i == B_ARP) {
            wake_up(now);
            chord_mode = !chord_mode;
            show_card(chord_mode ? "和弦" : "单音", CARD_ITEM, now);
            frame_pending = 1;
        } else {
            press_toy(i, now);
        }
    }
    /* A tap on REC plays along and a hold starts Copycat; a tap on SEQ opens or closes the band and a hold empties it. */
    if (rec_down_at && !(buttons & (1u << B_REC))) {
        rec_down_at = 0;
        toggle_play_along(now);
    } else if (rec_down_at && now - rec_down_at >= HOLD_MS) {
        rec_down_at = 0;
        start_copycat(now);
    }
    if (seq_down_at && !(buttons & (1u << B_SEQ))) {
        seq_down_at = 0;
        band_toggle(now);
    } else if (seq_down_at && now - seq_down_at >= HOLD_MS) {
        seq_down_at = 0;
        if (band_on)
            band_fresh(now);
        else
            band_toggle(now);
    }
    band_panel(buttons, now);
    mangle_song(buttons);
    copycat_tick(now);

    for (unsigned i = 0; changed && i < NKEYS; ++i) {
        uint32_t bit = 1u << i;
        if (!(changed & bit))
            continue;
        changed &= ~bit;
        if (keys & bit) {
            wake_up(now);
            unsigned velocity = touch_vel(i);
            key_down(i, velocity ? velocity : 90u, now);
        } else {
            uint32_t lock = plat_lock();
            sound_note_off((int)i);
            if (band_on)
                band_key_off((int)i);
            sound_friends_off((int)i);
            sound_note_off(CHORD_OWNER + (int)i);
            sound_note_off(CHORD_OWNER + 30 + (int)i);
            plat_unlock(lock);
        }
    }

    uint32_t lock = plat_lock();
    int playing = song_playing || band_run;
    plat_unlock(lock);
    if (buttons || keys)
        last_touch = now;
    if (playing && now - last_touch > SONG_IDLE_MS)
        fall_asleep(now);             /* a song goes round for ever: nobody has touched it for half an hour */
    if (playing || keys)
        last_input = now;
    if (!sleeping && now - last_input > NAP_MS)
        fall_asleep(now);
    if (sleeping && !deep_sleep && now - nap_at > DEEP_NAP_MS) {
        deep_sleep = 1;               /* the FM-1 has no screen-off: dim it as far as it goes */
        backlight(PLAT_BACKLIGHT_MIN);
        frame_pending = 1;
    }

    /* Headphone stereo & expressive key pressure (aftertouch). */
    int hp = plat_headphones();
    sound_set_headphones(hp == 1);
    uint8_t max_press = 0;
    if (keys) {
        uint32_t plock = plat_lock();
        for (unsigned i = 0; i < NKEYS; ++i) {
            if (!(keys & (1u << i)))
                continue;
            uint8_t pr = touch_down(i) ? touch_pressure(i) : 0;
            if (pr > max_press)
                max_press = pr;
            float pf = (float)pr * (1.0f / 127.0f);
            sound_set_pressure((int)i, pf);
            if (chord_mode) {
                sound_set_pressure(CHORD_OWNER + (int)i, pf);
                sound_set_pressure(CHORD_OWNER + 30 + (int)i, pf);
            }
            for (int f = 1; f <= (int)knob_friends && f <= 4; ++f)
                sound_set_pressure(FRIEND_OWNER + 32 * f + (int)i, pf);
        }
        plat_unlock(plock);
    }
    active_pressure = max_press;      /* a finger always wavers: this must not redraw the screen */

    update_lights(now, buttons, keys);
    panel_buttons = buttons;
    panel_keys = keys;
}

void app_input_only(void)
{
    panel_input();
}

void app_ui_init(void)
{
    touch_on(1);
    backlight(PLAT_BACKLIGHT_FULL);
    last_input = last_touch = plat_ms();
    display_reset();
    show_card(bank_names[bank], CARD_BANK, plat_ms());
}

void app_frame(void)
{
    panel_input();
    display_frame();
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    uint32_t now = plat_ms();
    if (!strcmp(what, "canvas_cuts")) *got = (int)cv_cuts;
    else if (!strcmp(what, "bank")) *got = bank;
    else if (!strcmp(what, "item")) *got = item_place();
    else if (!strcmp(what, "song")) *got = song;
    else if (!strcmp(what, "playing")) *got = song_playing;
    else if (!strcmp(what, "playing_song")) *got = (int)song_index;
    else if (!strcmp(what, "teach")) *got = (int)teach_pos;
    else if (!strcmp(what, "teach_on")) *got = teach_on;
    else if (!strcmp(what, "song_card")) *got = song_card_at && now - song_card_at < SONG_CARD_MS;
    else if (!strcmp(what, "octave")) *got = octave;
    else if (!strcmp(what, "copycat")) *got = cc_state;
    else if (!strcmp(what, "copy_len")) *got = (int)cc_len;
    else if (!strcmp(what, "copy_rig")) {           /* tests: the game asks for C D E G A C D E */
        for (unsigned i = 0; i < CC_MAX; ++i)
            cc_steps[i] = (uint8_t)(i % CC_PADS);
        *got = 0;
    }
    else if (!strcmp(what, "colour")) *got = colour;
    else if (!strcmp(what, "screen_off")) *got = screen_off;
    else if (!strcmp(what, "grown_up")) *got = grown_up;
    else if (!strcmp(what, "synth")) *got = synth_on;
    else if (!strcmp(what, "detune")) *got = synth_knob[SYNTH_DETUNE];
    else if (!strcmp(what, "feedback")) *got = synth_knob[SYNTH_FEEDBACK];
    else if (!strcmp(what, "cutoff")) *got = synth_knob[SYNTH_CUTOFF];
    else if (!strcmp(what, "band")) *got = band_on;
    else if (!strcmp(what, "band_run")) *got = band_run;
    else if (!strcmp(what, "band_wagon")) *got = (int)band_wagon + 1;
    else if (!strcmp(what, "band_wagons")) *got = band.wagons;
    else if (!strcmp(what, "band_hand")) *got = (int)band_hand + 1;
    else if (!strcmp(what, "band_speed")) *got = band.speed + 1;
    else if (!strcmp(what, "band_step")) *got = (int)band_step;
    else if (!strcmp(what, "band_state")) *got = in_hand()->state;
    else if (!strcmp(what, "band_tune")) *got = in_hand()->tune + 1;
    else if (!strcmp(what, "band_busy")) *got = in_hand()->busy + 1;
    else if (!strcmp(what, "band_high")) *got = in_hand()->high + 1;
    else if (!strcmp(what, "band_own")) *got = in_hand()->own_count;
    else if (!strcmp(what, "band_unsaved")) *got = band_unsaved;
    else if (!strcmp(what, "band_crew")) {
        *got = 0;
        for (unsigned k = 0; k < BAND_DECKS; ++k)
            *got += band.deck[band_wagon][k].state != BAND_EMPTY;
    }
    else if (!strcmp(what, "wobble")) *got = synth_knob[SYNTH_WOBBLE];
    else if (!strcmp(what, "changes")) { *got = (int)changes; changes = 0; }
    else if (!strcmp(what, "loops")) *got = (int)song_loops;
    else if (!strcmp(what, "lit_keys")) *got = __builtin_popcount(previous_keys);
    else if (!strcmp(what, "chords")) *got = chord_mode;
    else if (!strcmp(what, "sleeping")) *got = sleeping + deep_sleep;
    else if (!strcmp(what, "party")) *got = party_at && now - party_at < PARTY_MS;
    else if (!strcmp(what, "friends")) *got = knob_friends;
    else if (!strcmp(what, "silly")) *got = knob_silly;
    else if (!strcmp(what, "night")) *got = knob_night;
    else if (!strcmp(what, "echo")) *got = knob_echo;
    else if (!strcmp(what, "snow")) *got = knob_snow;
    else if (!strcmp(what, "song_pos")) *got = (int)song_pos;
    else if (!strcmp(what, "song_fx")) *got = song_fx;
    else if (!strcmp(what, "slow")) *got = song_slowed();
    else if (!strcmp(what, "toys")) *got = sound_active_toys();
    else if (!strcmp(what, "voices")) *got = sound_active_voices();
    else if (!strcmp(what, "notes")) *got = (int)note_serial;
    else if (!strcmp(what, "saying")) *got = say_clip;
    else if (!strcmp(what, "show_load")) *got = show_load;
    else if (!strcmp(what, "say_soft")) *got = say_soft;
    else if (!strcmp(what, "pressure")) *got = active_pressure;
    else if (!strcmp(what, "redraws")) { *got = (int)redraws; redraws = 0; }
    else return sound_expect(what, got);
    return 1;
}
#endif
