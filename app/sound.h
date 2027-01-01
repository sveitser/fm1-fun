#pragma once
#include <stdint.h>
#include "plat.h"

#define VOICE_COUNT 16
#define TOY_COUNT 2
#define SONG_OWNER 200
#define CHORD_OWNER 100     /* 100..159: the extra notes of a chord, two per key */
#define PREVIEW_OWNER 201
#define TUNE_OWNER 210      /* 210..236: a key played by Copycat */
#define BAND_OWNER 600      /* 600..649: the band, ten for each deck */
#define FRIEND_OWNER 300

/* Drum kits play on two groups of five white keys, C D E F G in each octave: the lit keys. */
#define DRUM_KEYS (0x5A80000u | 0x5A80u)   /* bits 7 9 11 12 14 and 19 21 23 24 26 */

enum { SRC_ANIMAL, SRC_INST, SRC_DRUM, SRC_VEHICLE, SRC_SEA, SRC_SPACE, SRC_MONSTER, SRC_KINDS };
enum { VEH_CAR, VEH_TRAIN, VEH_FIRE, VEH_PLANE, VEH_BOAT, VEH_BIKE, VEH_TRACTOR, VEH_ROCKET, VEH_POLICE, VEH_COUNT };
enum { SEA_WHALE, SEA_DOLPHIN, SEA_FISH, SEA_CRAB, SEA_JELLYFISH, SEA_SUBMARINE, SEA_COUNT };
enum { SPACE_ALIEN, SPACE_ROBOT, SPACE_UFO, SPACE_ASTRONAUT, SPACE_PLANET, SPACE_STAR, SPACE_COUNT };
enum { MON_FUZZY, MON_SLIME, MON_GHOST, MON_DRAGON, MON_YETI, MON_GIGGLE, MON_COUNT };
enum { INST_PIANO, INST_GUITAR, INST_BANJO, INST_VIOLIN, INST_XYLO, INST_FLUTE, INST_TRUMPET, INST_MUSICBOX,
       INST_SAX, INST_BASS, INST_EGUITAR, INST_CLARINET, INST_BANK,
       INST_PICCOLO = INST_BANK, INST_GUGGE, INST_WAGGIS,      /* past INST_BANK: the Fasnacht box */
       INST_SYNTH, INST_SAW = INST_SYNTH, INST_ACID, INST_CLOUD, INST_SCREAM, INST_JELLY, INST_COUNT };   /* and the analog synths */
#define SYNTH_COUNT (INST_COUNT - INST_SYNTH)
enum { KIT_TOY, KIT_BONGO, KIT_POTS, KIT_BODY, KIT_ROCK, KIT_MARCH, KIT_STEEL, KIT_LATIN, KIT_BANK,
       KIT_BASEL = KIT_BANK, KIT_COUNT };
enum { FAS_PICCOLO, FAS_DRUM, FAS_GUGGE, FAS_WAGGIS, FAS_COUNT };          /* Basel Fasnacht, as ALGORITHM turns */
enum { AN_COW, AN_DUCK, AN_CAT, AN_DOG, AN_SHEEP, AN_FROG, AN_BIRD, AN_LION, AN_PIG, AN_PONY, AN_CHICK, AN_OWL,
       AN_ELEPHANT, AN_DONKEY, AN_GOAT, AN_ROOSTER, AN_RHINO, AN_HIPPO, AN_GIRAFFE, ANIMAL_COUNT };
enum { DINO_SPINO, DINO_TREX, DINO_ALLO, DINO_TRIKE, DINO_BRACHIO, DINO_DIPLO, DINO_PTERO, DINO_QUETZ, DINO_COUNT };
#define CALL_COUNT (ANIMAL_COUNT + DINO_COUNT)   /* recorded calls (SRC_ANIMAL): the animals, then the dinosaurs */
enum { TOY_NONE, TOY_BOING, TOY_SPARKLE, TOY_SIREN, TOY_WHOOSH, TOY_PARTY, TOY_POP, TOY_HONK, TOY_ZAP,
       TOY_SLIDE_UP, TOY_SLIDE_DOWN, TOY_TADA, TOY_YAWN, TOY_SNORE, TOY_WAKE, TOY_STAR, TOY_KINDS };
enum { WX_SUN, WX_RAIN, WX_SNOW, WX_SUNSET, WX_NIGHT, WX_COUNT };

/* Where each bank's spoken names start. Only words a three-year-old knows are spoken: animals, dinosaurs and vehicles. */
#include "voice_index_gen.h"

typedef struct {
    const char *name;
    uint16_t unit_ms;          /* one sixteenth */
    uint16_t count;
    const uint8_t *notes;      /* note, length, note, length ... */
} Song;

enum { SONG_TIGERS, SONG_DONKEY, SONG_FRIEND, SONG_NEWYEAR, SONG_JASMINE, SONG_NEWS, SONG_BASEL, SONG_BEAR, SONG_RIDE,
       SONG_HANS, SONG_GOAT, SONG_FARMER, SONG_BOAT, SONG_GRASS, SONG_LANTERN, SONG_STARS, SONG_CROCODILE, SONG_PONY, SONG_TRAIN, SONG_DUCKS,
       SONG_BIRTHDAY, SONG_COUNT };
extern const Song songs[SONG_COUNT];

static inline int song_note(const Song *s, unsigned i) { return s->notes[2u * (i % s->count)]; }
static inline unsigned song_len(const Song *s, unsigned i) { return s->notes[2u * (i % s->count) + 1u]; }

/* Note events for the picture, filled by both the keys and the song player. */
typedef struct { uint8_t note, key, song; } NoteEvent;
extern NoteEvent note_events[16];
extern volatile uint32_t note_serial;

extern const int8_t drum_key_slot[NKEYS];

/* Read by the render, written by the panel. */
extern volatile uint8_t knob_size, knob_silly, knob_night, knob_echo, knob_friends;
extern volatile uint8_t knob_snow;          /* how hard it snows when the weather is snow: 1, 2 or 3 (a blizzard) */
extern volatile uint8_t active_pressure;   /* 0..127 max pressure on held keys */

/* The song player runs on the audio clock. */
/* The band (band.c): a train of wagons, each two bars of music, with up to five players one above the other */
#define BAND_DECKS 5
#define BAND_WAGONS 8
#define BAND_SPEEDS 5
#define BAND_OWN 32                                    /* notes in a tune of his own */
#define BAND_MINE 8                                    /* tune 0 to 7 are ready-made, this one was played on the keys */
enum { BAND_EMPTY, BAND_RESTS, BAND_PLAYS };           /* a deck's state */
enum { BAND_LOOP = 1, BAND_SONG };                     /* band_run: one wagon round and round, or the whole train */
enum { BOOK_TUNES, BOOK_BASS, BOOK_PADS, BOOK_DRUMS }; /* which tunes a sound plays */
typedef struct {
    uint8_t state, bank, item, kind, idx, tune, busy, high, own_count, spare;
    uint16_t own[BAND_OWN];                            /* step 0..31, then the note, then its length in steps less one */
} BandPlayer;
typedef struct {
    uint32_t magic;
    uint8_t wagons, speed, spare[2];
    BandPlayer deck[BAND_WAGONS][BAND_DECKS];
} Band;                                                /* saved as it is */
extern Band band;
extern volatile int band_on, band_run;                 /* the band is open; it plays */
extern volatile unsigned band_wagon, band_hand, band_step;
extern volatile uint32_t band_lit;                     /* the keys of the notes the player in his hand has just played */
int band_book(int kind, int idx);
void band_start(int run);
void band_stop(void);
void band_hush(unsigned deck);
void band_key(int key, int note);
void band_key_off(int key);
int band_heard(void);
int band_keep(unsigned deck);

/* GLO turns the four knobs into a synth for the whole sound (synth_sound.c), each 0..100 */
enum { SYNTH_DETUNE, SYNTH_FEEDBACK, SYNTH_CUTOFF, SYNTH_WOBBLE, SYNTH_KNOBS };
extern volatile uint8_t synth_on, synth_knob[SYNTH_KNOBS];
extern volatile int song_playing;
extern volatile unsigned song_loops;
extern volatile unsigned song_index, song_pos;

/* Tear it up: toy buttons held while a song plays (song_fx, one bit each) pull the song about. */
enum { MANGLE_STUTTER, MANGLE_FAST, MANGLE_TAPE, MANGLE_WOBBLE, MANGLE_SCRAMBLE, MANGLE_BACK, MANGLE_CRUNCH, MANGLE_COUNT };
extern volatile uint8_t song_fx;

/* Engine diagnostics and speech state. */
extern volatile uint32_t cpu_load, cpu_peak;
extern volatile int say_clip, say_soft;

void weather_weights(int knob, float w[WX_COUNT]);
void sound_reset(void);
void sound_note_on(int owner, int kind, int idx, int note, float velocity, int choke);
void sound_note_off(int owner);
float friends_norm(void);
void sound_friends_on(int slot, int kind, int idx, int note, float velocity);
void sound_friends_off(int slot);
void sound_set_pressure(int owner, float press);
void sound_set_headphones(int plugged);
void toy_start(int kind);
void sound_click(void);
void song_set_source(int kind, int idx);
void song_start(int kind, int idx);
void song_stop(void);
void sound_say(int clip);
void sound_preview(int kind, int idx, int note);
int sound_active_voices(void);
int sound_active_toys(void);
float fast_sin_turns(float ph);

#ifdef PLAT_HOST
int sound_expect(const char *what, int *got);
int song_slowed(void);        /* the pitch the song is pulled to, in percent */
#endif
