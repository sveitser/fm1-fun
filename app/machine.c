/* The music machine: a little band that makes up its own music, in the sound picked now. Its tune is a loop of two bars that
   slowly rewrites itself, a note here and there: the "déjà vu" of Marbles by Emilie Gillet, an idea, not its code. Every note
   it plays is a white key, and what is played on the keys goes into the loop and comes round again. The weather picks the
   scale. Runs on the audio clock. */
#define MACHINE_TUNE MACHINE_OWNER
#define MACHINE_BASS (MACHINE_OWNER + 1)
#define MACHINE_DRUM (MACHINE_OWNER + 2)     /* five of them */
#define MACHINE_CLOUD (MACHINE_OWNER + 7)    /* three */
#define MC_STEPS 32u                     /* two bars of sixteenths */
#define MC_BEATS (unsigned)MACHINE_BEATS
#define MC_BASSES (unsigned)MACHINE_BASSES

volatile int machine_on, machine_beat, machine_bass, machine_cloud, machine_speed = 1, machine_kept;
volatile uint32_t machine_lit;
volatile unsigned machine_bars, machine_changes;

/* nine notes low to high for each weather, all of them white keys, and the roots of four bars of chords */
static const uint8_t mc_scale[WX_COUNT][9] = {
    {60, 62, 64, 67, 69, 72, 74, 76, 79},       /* sun: C major pentatonic */
    {57, 60, 62, 64, 67, 69, 72, 74, 76},       /* rain: A minor pentatonic */
    {60, 64, 65, 67, 71, 72, 76, 77, 79},       /* snow: glittering, on F */
    {57, 60, 62, 65, 67, 69, 72, 74, 77},       /* sunset: D, wistful */
    {57, 59, 60, 64, 65, 69, 71, 72, 76},       /* night: a Japanese scale on A */
};
static const uint8_t mc_roots[WX_COUNT][4] = {{48, 45, 41, 43}, {45, 41, 48, 43}, {41, 43, 41, 48}, {50, 43, 50, 45}, {45, 41, 50, 45}};

/* how likely each drum is on each sixteenth, 0 to 9; the five drums of the kit, as its lit keys go up */
static const uint8_t mc_kits[MC_BEATS] = {KIT_ROCK, KIT_LATIN, KIT_BODY, KIT_BONGO};
static const char mc_beats[MC_BEATS][5][17] = {
    {"9010003080200100", "0000900100009002", "7060707060707061", "0000000000000012", "1000000000000000"},
    {"9000000490020048", "0080002000800070", "9000700080007030", "7274727472747274", "0000900000009000"},
    {"9000001090300000", "0000900000009000", "0070007000700072", "0002000000400020", "0000000300000300"},
    {"9000200080002000", "0020006000200071", "0300050003000503", "9003003000903000", "6050605060506050"},
};
static const char mc_bass_lines[5][17] = {"1..1..1...1.8.5.", "1...1...1...1.5.", "1.8.1.8.1.8.5.8.", "1.....1.5.....8.", "1..1....5..5..8."};

static uint8_t mc_tune[MC_STEPS];                        /* a MIDI note, or 0 */
static uint16_t mc_hits[2][5];
static uint32_t mc_yours;                                /* steps played on the keys: kept as they were played */
static uint32_t mc_left, mc_gate, mc_bass_gate, mc_seed = 0x6d2b79f5u, mc_skip;
static unsigned mc_step, mc_line;
static int mc_kind, mc_idx, mc_kit;

static float mc_chance(void) { return vrand(&mc_seed) * .5f + .5f; }

static const uint8_t *mc_notes(void) { return mc_scale[knob_night >= 100u ? 4 : knob_night / 20u]; }
static unsigned mc_root(void) { return mc_roots[knob_night >= 100u ? 4 : knob_night / 20u][machine_bars & 3u]; }

/* so many white keys up from a white key */
static int mc_white(int note, int up)
{
    static const uint8_t white[7] = {0, 2, 4, 5, 7, 9, 11};
    int d = 0;
    while (d < 6 && white[d] != note % 12)
        ++d;
    d += up;
    return note - note % 12 + 12 * (d / 7) + white[d % 7];
}

static int mc_in_chord(int note)
{
    int root = (int)mc_root();
    for (int i = 0; i < 6; i += 2)
        if ((mc_white(root, i) - note) % 12 == 0)
            return 1;
    return 0;
}

/* The note nearest the wanted one that the scale has; on a beat, that the chord has too. */
static int mc_fit(int want, int on_beat)
{
    const uint8_t *s = mc_notes();
    int best = s[0], far = 1000;
    for (unsigned i = 0; i < 9; ++i) {
        int d = s[i] > want ? s[i] - want : want - s[i];
        if (on_beat && !mc_in_chord(s[i]))
            d += 40;
        if (d < far) {
            far = d;
            best = s[i];
        }
    }
    return best;
}

/* make up one step: a small walk from the note before it, home again when it has gone far, now and then a leap */
static void mc_invent(unsigned i)
{
    float often = i % 8u == 0 ? .92f : i % 4u == 0 ? .7f : i % 2u == 0 ? .5f : .1f;
    mc_yours &= ~(1u << i);
    if (mc_chance() > often) {
        mc_tune[i] = 0;
        return;
    }
    int before = 0;
    for (unsigned k = 1; k < MC_STEPS && !before; ++k)
        before = mc_tune[(i + MC_STEPS - k) % MC_STEPS];
    if (!before)
        before = 67;
    float walk = vrand(&mc_seed) * (mc_chance() < .15f ? 12.0f : 5.0f) + (67.0f - (float)before) * .25f;
    mc_tune[i] = (uint8_t)mc_fit(before + (int)(walk + (walk < 0 ? -.5f : .5f)), 0);
}

static void mc_new_beat(void)
{
    for (unsigned bar = 0; bar < 2; ++bar)
        for (unsigned d = 0; d < 5; ++d) {
            mc_hits[bar][d] = 0;
            for (unsigned i = 0; i < 16; ++i)
                if ((float)(mc_beats[machine_beat % (int)MC_BEATS][d][i] - '0') > mc_chance() * 8.4f)
                    mc_hits[bar][d] |= (uint16_t)(1u << i);
        }
}

/* a new tune: two bars alike, but for how the second ends */
static void machine_new_tune(void)
{
    memset(mc_tune, 0, sizeof mc_tune);
    mc_yours = 0;
    for (unsigned i = 0; i < 16; ++i)
        mc_invent(i);
    for (unsigned i = 0; i < 16; ++i)
        mc_tune[16 + i] = mc_tune[i];
    for (unsigned i = 26; i < MC_STEPS; ++i)
        mc_invent(i);
    mc_line = (unsigned)(mc_chance() * 4.99f);
    mc_new_beat();
    ++machine_changes;
}

void machine_set_source(int kind, int idx)
{
    mc_kit = -1;
    if (kind == SRC_DRUM && idx != KIT_STEEL) {          /* a box of drums picked: the band plays that kit, and a music box the tune */
        mc_kit = idx;
        kind = SRC_INST;
        idx = INST_MUSICBOX;
    }
    mc_kind = kind;
    mc_idx = idx;
}

static void machine_stop(void)
{
    if (!machine_on)
        return;
    machine_on = 0;
    machine_lit = 0;
    sound_note_off(MACHINE_TUNE);
    sound_friends_off(31);
    sound_note_off(MACHINE_BASS);
    for (int i = 0; i < 3; ++i)
        sound_note_off(MACHINE_CLOUD + i);
}

static void machine_start(int kind, int idx, uint32_t dice)
{
    mc_seed = (mc_seed ^ dice * 2654435761u) | 1u;
    machine_set_source(kind, idx);
    machine_beat = (int)(mc_chance() * ((float)MC_BEATS - .01f));
    machine_bass = (int)(mc_chance() * ((float)MC_BASSES - .01f));
    machine_cloud = 0;
    machine_kept = 0;
    machine_speed = 1;
    machine_bars = 0;
    machine_new_tune();
    mc_step = 0;
    mc_left = mc_gate = mc_bass_gate = 0;
    mc_skip = MC_STEPS;
    machine_on = 1;
}

static uint32_t mc_length(unsigned step)
{
    static const uint16_t bpm[3] = {80, 104, 132};
    float sixteenth = SAMPLE_RATE * 15.0f / (float)bpm[machine_speed % 3];
    return (uint32_t)(sixteenth * (step & 1u ? .9f : 1.1f));        /* a little swing */
}

/* a key played while it runs: into the loop, at the nearest step */
void machine_key(int note)
{
    if (!machine_on)
        return;
    unsigned at = (mc_step + MC_STEPS - 1u) % MC_STEPS;      /* the step sounding now */
    if (mc_left < mc_length(at) / 2u) {
        at = mc_step;
        mc_skip = at;                                      /* it has just been heard: not twice */
    }
    mc_tune[at] = (uint8_t)note;
    mc_yours |= 1u << at;
}

static void mc_play(void)
{
    unsigned i = mc_step, in_bar = i & 15u;
    uint32_t length = mc_length(i);
    if (!machine_kept && i != mc_skip && mc_chance() < .035f) {     /* déjà vu, but not quite */
        mc_invent(i);
        ++machine_changes;
    }
    if (in_bar == 0 && machine_cloud)
        for (int k = 0; k < 3; ++k) {
            sound_note_off(MACHINE_CLOUD + k);
            note_pan = .5f * (float)(k - 1);
            sound_note_on(MACHINE_CLOUD + k, SRC_INST, INST_CLOUD, mc_white((int)mc_root() + 12, 2 * k), .34f, 0);
        }
    note_pan = 0;
    if (mc_tune[i] && i != mc_skip) {
        int note = mc_yours >> i & 1u ? mc_tune[i] : mc_fit(mc_tune[i], in_bar % 8u == 0);
        float loud = (in_bar % 4u == 0 ? .8f : .64f) + .08f * vrand(&mc_seed);
        unsigned rest = 1;
        while (rest < 6u && !mc_tune[(i + rest) % MC_STEPS])
            ++rest;
        sound_note_off(MACHINE_TUNE);
        sound_friends_off(31);
        sound_note_on(MACHINE_TUNE, mc_kind, mc_idx, note, loud * friends_norm(), 1);
        sound_friends_on(31, mc_kind, mc_idx, note, loud);
        mc_gate = length * rest * 4u / 5u;
        machine_lit = note >= 53 && note < 53 + NKEYS ? 1u << (note - 53) : 0;
    }
    if (i == mc_skip)
        mc_skip = MC_STEPS;
    char b = mc_bass_lines[mc_line][in_bar];
    if (machine_bass < (int)MC_BASSES && b != '.') {
        static const uint8_t who[MC_BASSES] = {INST_ACID, INST_BASS, INST_GUGGE};
        int root = (int)mc_root(), low = machine_bass == 2 ? 12 : 0;      /* the tuba sounds two octaves down by itself */
        sound_note_off(MACHINE_BASS);
        sound_note_on(MACHINE_BASS, SRC_INST, who[machine_bass], (b == '8' ? root + 12 : b == '5' ? mc_white(root, 4) : root) + 12 - low,
                      (in_bar == 0 ? .8f : .58f) + .1f * mc_chance(), 1);
        mc_bass_gate = length * 3u / 2u;
    }
    if (machine_beat < (int)MC_BEATS) {
        static const uint8_t key[5] = {60, 62, 64, 65, 67};
        int kit = mc_kit >= 0 ? mc_kit : mc_kits[machine_beat], fill = (machine_bars & 3u) == 3u && in_bar >= 12u;
        for (unsigned d = 0; d < 5; ++d)
            if (mc_hits[i >> 4][d] >> in_bar & 1u || (fill && (d == 1u || d == 3u) && mc_chance() < .45f))
                sound_note_on(MACHINE_DRUM + (int)d, SRC_DRUM, kit, key[d],
                              (in_bar % 4u == 0 ? .62f : .42f) + .1f * mc_chance(), 0);
    }
    mc_step = (i + 1u) % MC_STEPS;
    if (in_bar == 15u)
        ++machine_bars;
    mc_left = length;
}

static void machine_tick(unsigned frames)
{
    if (!machine_on)
        return;
    if (mc_gate) {
        mc_gate = mc_gate > frames ? mc_gate - frames : 0;
        if (!mc_gate) {
            sound_note_off(MACHINE_TUNE);
            sound_friends_off(31);
            machine_lit = 0;
        }
    }
    if (mc_bass_gate) {
        mc_bass_gate = mc_bass_gate > frames ? mc_bass_gate - frames : 0;
        if (!mc_bass_gate)
            sound_note_off(MACHINE_BASS);
    }
    if (mc_left > frames)
        mc_left -= frames;
    else
        mc_play();
}

/* What a button does to it: each has one thing of its own. */
void machine_turn(int what)
{
    switch (what) {
    case MACHINE_DICE: machine_new_tune(); break;
    case MACHINE_BEAT:
        machine_beat = (machine_beat + 1) % (int)(MC_BEATS + 1u);
        mc_new_beat();
        break;
    case MACHINE_LOW:
        machine_bass = (machine_bass + 1) % (int)(MC_BASSES + 1u);
        sound_note_off(MACHINE_BASS);
        break;
    case MACHINE_SPEED: machine_speed = (machine_speed + 1) % 3; break;
    case MACHINE_CLOUDS:
        machine_cloud = !machine_cloud;
        for (int k = 0; k < 3; ++k) {
            sound_note_off(MACHINE_CLOUD + k);
            if (machine_cloud)
                sound_note_on(MACHINE_CLOUD + k, SRC_INST, INST_CLOUD, mc_white((int)mc_root() + 12, 2 * k), .34f, 0);
        }
        break;
    default: machine_kept = !machine_kept; break;
    }
}

void machine_run(int run, int kind, int idx, uint32_t dice)
{
    if (run)
        machine_start(kind, idx, dice);
    else
        machine_stop();
}
