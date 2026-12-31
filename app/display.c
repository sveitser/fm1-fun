/* The screen: a still paper picture of whoever is singing. This is a toy to listen to, so nothing on the screen
   answers a note, a song or a toy button. Only rain, snow and their cousins at sea and in space move, 8 times a second. */

#define STRIP_H 12
#define STEP_MS 125u                    /* a picture this often while it rains or snows */
#define STILL_MS 250u                   /* and otherwise, to take a card away when its time is up */

enum { CARD_BANK, CARD_ITEM, CARD_SONG };

#include "paper.c"
#include "characters.c"
#include "objects.c"
#include "vehicles.c"
#include "sea.c"
#include "space.c"
#include "monsters.c"

static PLAT_POOL uint16_t previous_image[SCREEN_W * SCREEN_H];
static PLAT_POOL uint16_t transfer_strip[SCREEN_W * STRIP_H];
static int have_previous, frame_pending;
static uint32_t last_step = UINT32_MAX;

#include "fasnacht.c"
#include "songpics.c"

static const char *card_text;
static uint8_t card_kind;
static uint32_t card_at, deck_at;       /* deck_at: the band's own card (train.c) */
static uint32_t song_card_at;           /* SELECT turned: the song card shows, then hides itself */
#define SONG_CARD_MS 3000u
static const char *meter_label;
static uint8_t meter_value;
static uint32_t meter_at;

static void show_card(const char *text, int kind, uint32_t now)
{
    card_text = text;
    card_kind = (uint8_t)kind;
    card_at = now ? now : 1u;
    deck_at = 0;
    frame_pending = 1;
}

/* GLO's synth: which knob was turned (-1: GLO itself), shown with all four, so that it is easy to see what is at nothing */
static int synth_shown;
static uint32_t synth_at;

static void show_synth(int knob, uint32_t now)
{
    synth_shown = knob;
    synth_at = now ? now : 1u;
    meter_at = card_at = deck_at = 0;
    frame_pending = 1;
}

static void show_meter(const char *label, unsigned value, uint32_t now)
{
    meter_label = label;
    meter_value = (uint8_t)value;
    meter_at = now ? now : 1u;
    synth_at = 0;
    frame_pending = 1;
}

static float wrapf(float x, float m) { return x - fm_floorf(x / m) * m; }
static float age_s(uint32_t at, uint32_t now) { return at ? (float)(now - at) * .001f : 99.0f; }

#include "copycat.c"

/* ---- the stage behind the cast ---- */

static void sky(void)
{
    Xf screen = xf(0, 0, 1, 1, 0);
    if (night_mode) {
        unsigned stars = 4u + (unsigned)(wx_w[WX_NIGHT] * 8.0f);
        for (unsigned i = 0; i < stars; ++i) {
            uint32_t h = i * 2654435761u;
            float x = 12.0f + (float)(h % 216u), y = 10.0f + (float)((h >> 8) % 90u);
            star_shape(&screen, x, y, 4, 1.6f, 4, 0, C_LIGHT, 0);
        }
        circle(&screen, 198, 40, 17, C_YELLOW, 0);
        circle(&screen, 207, 34, 15, C_BG, 0);
    } else {
        /* the sun rides high when it is sunny and sinks low and orange at sunset; rain and snow hide it */
        if (wx_w[WX_SUN] > .5f)
            circle(&screen, 190, 42, 18, C_YELLOW, 1);
        else if (wx_w[WX_SUNSET] > .5f)
            circle(&screen, 194, 150, 26, C_ORANGE, 0);
        int grey = wx_w[WX_RAIN] > .5f, snow = wx_w[WX_SNOW] > .5f;
        unsigned clouds = grey ? 3u : snow ? 2u : 1u;
        for (unsigned i = 0; i < clouds; ++i) {
            float x = 52.0f + (float)i * 100.0f, y = grey ? 30.0f + (float)(i & 1u) * 10.0f : 52.0f;
            float k = grey ? 1.5f : 1.0f;
            ellipse(&screen, x, y, 20 * k, 9 * k, grey ? C_GREY : C_LIGHT, 0);
            ellipse(&screen, x + 14 * k, y - 6 * k, 13 * k, 9 * k, grey ? C_DGREY : C_LIGHT, 0);
        }
    }
}

static void ground(int style)
{
    Xf screen = xf(0, 0, 1, 1, 0);
    if (style == 0) {
        float hill[] = {0, 190, 60, 178, 120, 174, 180, 178, 240, 188, 244, 244, -4, 244};
        poly(&screen, hill, 7, C_GR, 0);
        if (wx_w[WX_RAIN] > .5f)                    /* puddles */
            for (unsigned i = 0; i < 3; ++i)
                ellipse(&screen, 34.0f + (float)i * 86.0f, 218.0f + (float)(i & 1u) * 10.0f, 20, 4, C_BLUE, 0);
        else if (wx_w[WX_SNOW] < .5f)               /* flowers, buried in the snow */
            for (unsigned i = 0; i < 6; ++i)
                circle(&screen, 18.0f + (float)i * 42.0f, 214.0f + (float)(i & 1u) * 12.0f, 3, i & 1u ? C_PINK : C_YELLOW, 0);
    } else {
        rounded(&screen, -4, 200, 248, 48, 0, style == 1 ? C_WOOD : C_GR, 0);
        stroke(&screen, 0, 200, 240, 200, 3, C_SH);
    }
}

/* ---- the weather, the one thing that moves ---- */

static int weather_moves(void) { return !band_on && (wx_w[WX_RAIN] > .1f || wx_w[WX_SNOW] > .1f); }

static void weather(uint32_t now, float t)
{
    Xf screen = xf(0, 0, 1, 1, 0);
    /* Weather in front of everyone: rain streaks and drifting snowflakes; in space, a meteor shower and star dust */
    if (bank == BANK_SPACE && wx_w[WX_RAIN] > .1f) {
        unsigned n = (unsigned)(7.0f * wx_w[WX_RAIN]);
        for (unsigned i = 0; i < n; ++i) {
            uint32_t h = (i + 1u) * 2654435761u;
            float u = wrapf((float)now * (.0007f + (float)(h & 3u) * .0002f) + (float)(h >> 8 & 255u) * (1.0f / 256.0f), 1.0f);
            float x = 260.0f - u * 300.0f + (float)(h % 120u), y = -20.0f + u * 200.0f + (float)(h >> 16 & 63u);
            stroke(&screen, x, y, x + 22.0f, y - 14.0f, 3, (i & 1u) ? C_ORANGE : C_PINK);
            star_shape(&screen, x, y, 6, 2.5f, 4, u, C_YELLOW, 0);
        }
    } else if (bank == BANK_SPACE && wx_w[WX_SNOW] > .1f) {
        unsigned n = (unsigned)(24.0f * wx_w[WX_SNOW] * (float)knob_snow);
        for (unsigned i = 0; i < n; ++i) {
            uint32_t h = (i + 1u) * 2246822519u;
            float x = wrapf((float)(h % 240u) + (float)now * (.004f + (float)(h & 3u) * .002f), 240.0f);
            float y = 10.0f + (float)(h >> 8 & 127u) * 1.5f + fm_sin_turns(t * .2f + (float)i * .13f) * 6.0f;
            float r = 2.0f + 2.0f * (.5f + .5f * fm_sin_turns(t * 1.5f + (float)i * .37f));
            star_shape(&screen, x, y, r, r * .4f, 4, 0, (i % 3u) ? C_LIGHT : C_PINK, 0);
        }
    } else if (bank == BANK_SEA && wx_w[WX_RAIN] > .1f) {           /* under the sea, rain is a stream of bubbles */
        unsigned n = (unsigned)(26.0f * wx_w[WX_RAIN]);
        for (unsigned i = 0; i < n; ++i) {
            uint32_t h = (i + 1u) * 2654435761u;
            float y = 240.0f - wrapf((float)(h >> 8 & 255u) + (float)now * (.05f + (float)(h & 3u) * .015f), 250.0f);
            float x = (float)(h % 240u) + fm_sin_turns(t * .6f + (float)i * .23f) * 6.0f;
            float r = 4.0f + (float)(h >> 4 & 3u) * 1.6f;
            circle(&screen, x, y, r, C_LIGHT, 0);
            circle(&screen, x, y, r - 1.6f, C_SEAL, 0);
            circle(&screen, x - r * .35f, y - r * .35f, r * .25f + .6f, C_LIGHT, 0);
        }
    } else if (bank == BANK_SEA && wx_w[WX_SNOW] > .1f) {           /* and snow is a glittery drift of sparkles */
        unsigned n = (unsigned)(26.0f * wx_w[WX_SNOW] * (float)knob_snow);
        static const uint8_t glints[4] = {C_LIGHT, C_YELLOW, C_LIGHT, C_PINK};
        for (unsigned i = 0; i < n; ++i) {
            uint32_t h = (i + 1u) * 2246822519u;
            float x = wrapf((float)(h % 240u) + (float)now * (.003f + (float)(h & 3u) * .0015f) + fm_sin_turns(t * .15f + (float)i * .19f) * 10.0f, 240.0f);
            float y = 20.0f + wrapf((float)(h >> 8 & 255u) + (float)now * .006f, 190.0f);
            float r = 1.5f + 2.5f * (.5f + .5f * fm_sin_turns(t * 1.2f + (float)i * .37f));
            if (i % 3u)
                star_shape(&screen, x, y, r + 2.0f, (r + 2.0f) * .4f, 4, 0, glints[i & 3u], 0);
            else
                circle(&screen, x, y, 1.5f, C_LIGHT, 0);
        }
    } else if (wx_w[WX_RAIN] > .1f) {
        unsigned n = (unsigned)(34.0f * wx_w[WX_RAIN]);
        for (unsigned i = 0; i < n; ++i) {
            uint32_t h = (i + 1u) * 2654435761u;
            float y = wrapf((float)(h >> 8 & 255u) + (float)now * .32f, 260.0f) - 20.0f;
            float x = wrapf((float)(h % 240u) - y * .2f + 240.0f, 240.0f);
            stroke(&screen, x, y, x - 3.0f, y + 12.0f, 2, C_LIGHT);
        }
    }
    if (wx_w[WX_SNOW] > .1f && bank != BANK_SPACE && bank != BANK_SEA) {
        static const uint8_t flakes[3] = {30, 110, 240};
        static const float slant[3] = {0, .3f, .95f}, rush[3] = {1, 1.5f, 2.3f};
        unsigned power = (unsigned)clamp(knob_snow, 1, 3) - 1u, n = (unsigned)((float)flakes[power] * wx_w[WX_SNOW]);
        float gust = power == 2u ? .75f + .25f * fm_sin_turns(t * .23f) : 1.0f;
        if (power == 2u)                             /* the storm itself, streaking past */
            for (unsigned i = 0; i < 34u; ++i) {
                uint32_t h = (i + 9u) * 2654435761u;
                float x = 260.0f - wrapf((float)(h % 300u) + (float)now * (.42f + (float)(h >> 9 & 7u) * .03f), 300.0f), y = (float)(h >> 16 & 255u) - x * .22f + 20.0f;
                stroke(&screen, x, y, x + 20.0f + (float)(h >> 24 & 15u), y - 8.0f, 2, C_LIGHT);
            }
        if (power) {                                 /* it piles up along the front of the stage */
            float deep = (power == 2u ? 40.0f : 18.0f) * wx_w[WX_SNOW];
            for (int i = 0; i < 6; ++i)
                ellipse(&screen, (float)i * 48.0f, 243, 38, deep * (i & 1 ? 1.0f : .75f), C_LIGHT, 0);
        }
        for (unsigned i = 0; i < n; ++i) {
            uint32_t h = (i + 1u) * 2246822519u;
            float y = wrapf((float)(h >> 8 & 255u) + (float)now * (.025f + (float)(h & 7u) * .004f) * rush[power], 250.0f) - 8.0f;
            float x = (float)(h % 240u) + fm_sin_turns(t * .3f + (float)i * .17f) * 8.0f;
            if (power)                               /* the wind blows it across */
                x = wrapf(x - (y + (float)now * .05f) * slant[power] * gust, 250.0f) - 5.0f;
            circle(&screen, x, y, 2.0f + (float)(h >> 3 & 1u) + (i % 4u ? 0 : (float)power * 1.6f), C_LIGHT, 0);
        }
    }
    if (sleeping) {
        text_center(180, 98, &FONT_M, "Z", C_LIGHT);
        text_center(196, 72, &FONT_L, "Z", C_LIGHT);
    }
}

/* ---- the cards that name things ---- */

/* While a song plays or you play along (REC), a thin banner at the top names it.
   Play along also shows which key is next. */
static void song_banner(void)
{
    uint32_t lock = plat_lock();
    int playing = song_playing;
    unsigned pos = song_pos, index = song_index;
    plat_unlock(lock);
    if (!playing && !teach_on)
        return;
    if (!playing) {
        pos = teach_pos;
        index = song;
    }
    const Song *sg = &songs[index];
    Xf screen = xf(0, 0, 1, 1, 0);
    rounded(&screen, -10, -12, 260, playing ? 40 : 62, 14, C_GRN, 1);
    const felucca_font_t *f = zh_w(&FONT_B, sg->name) < 224 ? &FONT_B : &FONT_S;
    text_center(120, playing ? 13 : 9, playing ? f : &FONT_S, sg->name, C_LIGHT);
    if (!playing) {
        static const char *const note_names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        char line[24] = "按 ";
        const char *nn = note_names[song_note(sg, pos) % 12];
        unsigned n = 4;                              /* 按 is three bytes, then a space */
        while (*nn && n < sizeof line - 1u) line[n++] = *nn++;
        line[n] = 0;
        text_center(120, 33, &FONT_M, line, C_LIGHT);
    }
}

/* SELECT: a big card with the song's picture and name, until it hides itself or you play. */
static void song_card(uint32_t now)
{
    float a = age_s(song_card_at, now);
    if (!song_card_at || a * 1000.0f >= (float)SONG_CARD_MS)
        return;
    Xf c = xf(120, 120, 1, 1, 0);
    rounded(&c, -96, -96, 192, 192, 22, C_ORANGE, 1);
    Pose p = {0};
    Xf pic = xf(120, 102, .86f, .82f, 0);
    draw_song_picture(&pic, song, 0, &p);
    const felucca_font_t *f = (uint8_t)songs[song].name[0] > 127u ? &FONT_M : &FONT_B;     /* FONT_M is capitals only */
    text_center(120, 176, f, songs[song].name, C_LIGHT);
}

static unsigned put_text(char *b, unsigned n, const char *s)
{
    while (*s && n < 38u)
        b[n++] = *s++;
    return n;
}

static unsigned put_num(char *b, unsigned n, uint32_t v)
{
    char d[10];
    unsigned k = 0;
    do d[k++] = (char)('0' + v % 10u); while ((v /= 10u) && k < 10u);
    while (k && n < 38u)
        b[n++] = d[--k];
    return n;
}

#include "synth_card.c"

static void cards(uint32_t now)
{
    if (cc_state != CC_OFF)
        copycat_banner();
    else
        song_banner();
    float ca = age_s(card_at, now);
    float limit = card_kind == CARD_BANK ? 1.2f : card_kind == CARD_SONG ? 1.6f : 1.2f;
    if (card_text && ca < limit) {
        if (band_on)
            word_card(120, 216, 1, card_text, card_kind == CARD_BANK ? C_LIGHT : C_YELLOW, C_DARK);       /* below the train */
        else if (card_kind == CARD_BANK)
            word_card(120, 112, 1, card_text, C_LIGHT, C_DARK);
        else if (card_kind == CARD_SONG)
            word_card(120, 112, 1, card_text, C_ORANGE, C_LIGHT);
        else
            word_card(120, 30, 1, card_text, C_YELLOW, C_DARK);
    }
    song_card(now);
    synth_card(now);
    float ma = age_s(meter_at, now);
    if (meter_label && ma < 1.1f) {
        Xf screen = xf(0, 0, 1, 1, 0);
        rounded(&screen, 16, 8, 208, 34, 17, C_LIGHT, 1);
        zh_text(30, 17, &FONT_S, meter_label, paper_ink(C_DARK));
        for (unsigned i = 0; i < 10; ++i)
            circle(&screen, 104.0f + (float)i * 11.0f, 25, 4, (unsigned)meter_value >= i * 10u + 5u ? C_ORANGE : C_CREAM, 0);
    }
}

/* ---- the cast on stage ---- */

static Pose pose_now(void)
{
    Pose p = {.eyes_shut = (uint8_t)sleeping, .sleepy = wx_w[WX_NIGHT] > .5f};
    p.googly = knob_silly > 25 ? (float)(knob_silly - 25) * (1.0f / 75.0f) : 0;
    return p;
}

/* Friends (K2): up to four smaller copies of the sound you're playing, standing in front of the stage.
   They sing along a moment after each note. */
static void friends_layer(const Pose *ps)
{
    int count = knob_friends;
    if (count <= 0) return;
    int kind, idx;
    current_source(&kind, &idx);
    static const float spot[4][3] = {{30, 208, .42f}, {210, 208, -.42f}, {80, 226, .32f}, {160, 226, -.32f}};
    float zero[NKEYS] = {0};
    for (int f = count; f >= 1; --f) {
        const float *at = spot[f - 1];
        float sc = fm_fabsf(at[2]), y = at[1];
        if (bank == BANK_FASNACHT) {
            Xf x = xf(at[0], y, at[2], sc, 0);
            draw_fasnacht(&x, items[BANK_FASNACHT], 0, ps);
        } else if (kind == SRC_ANIMAL) {
            Xf x = xf(at[0], y, at[2], sc, 0);
            draw_animal(&x, idx, ps);
        } else if (kind == SRC_INST) {
            float k = sc * .75f;
            Xf x = xf(at[0], y - 62.0f * k, k, k, 0);
            draw_instrument(&x, idx, zero, 0, 0, 0);
        } else if (kind == SRC_VEHICLE) {
            float k = sc * .8f;
            Xf x = xf(at[0], y - 50.0f * k, at[2] * .8f, k, 0);
            draw_vehicle(&x, idx, 0, 0, ps);
        } else if (kind == SRC_MONSTER) {
            float k = sc * .62f;
            Xf x = xf(at[0], y - 60.0f * k, at[2] * .62f, k, 0);
            draw_monster(&x, idx, 0, 0, ps);
        } else if (kind == SRC_SPACE) {
            float k = sc * .68f;
            Xf x = xf(at[0], y - 50.0f * k, at[2] * .68f, k, 0);
            draw_space(&x, idx, 0, 0, ps);
        } else if (kind == SRC_SEA) {
            float k = sc * .72f;
            Xf x = xf(at[0], y - 50.0f * k, at[2] * .72f, k, 0);
            draw_sea(&x, idx, 0, 0, ps);
        } else {
            float k = sc * .72f;
            Xf x = xf(at[0], y - 70.0f * k, k, k, 0);
            draw_kit(&x, idx, zero, zero, 0);
        }
    }
}

static void stage_animals(void)
{
    sky();
    ground(0);
    Pose p = pose_now();
    int animal = items[BANK_ANIMALS];
    Xf body = xf(120 + (animal == AN_RHINO ? 10.0f : animal == AN_ELEPHANT ? 6.0f : animal == AN_GIRAFFE ? 14.0f : 0), 198.0f, 1, 1, 0);
    draw_animal(&body, animal, &p);
    friends_layer(&p);
    if (wx_w[WX_RAIN] > .5f && !sleeping) {        /* rainy: the star of the show holds up an umbrella */
        static const uint8_t heights[ANIMAL_COUNT] = {110, 90, 95, 95, 100, 70, 80, 125, 90, 132, 70, 108, 120, 115, 105, 110, 108, 98, 118};
        /* in the animal's own frame (feet at y = 0, facing left): the arm starts at the chest and ends in a paw */
        float sx, sy, hx, hy, top = -(float)heights[animal] - 22.0f;
        int arm, paw;
        if (animal == AN_FROG) {
            sx = -34; sy = -36; hx = -46; hy = -62; arm = C_GREEN; paw = C_GREEN;
        } else if (animal == AN_OWL) {
            sx = 28; sy = -52; hx = 40; hy = -90; arm = birds[animal].wing; paw = birds[animal].wing;
        } else if (animal == AN_DUCK || animal == AN_BIRD || animal == AN_CHICK || animal == AN_ROOSTER) {
            float h = (float)heights[animal];
            sx = -6; sy = -h * .42f; hx = 2; hy = -h * .72f; arm = birds[animal].wing; paw = birds[animal].wing;
        } else if (!quads[animal].body_rx) {                                     /* side-on (side.c): it stands on their back */
            sx = sy = 0; hx = 14; hy = -88; arm = paw = -1;
        } else {
            const Quad *q = &quads[animal];
            float cy = -q->leg_h - q->body_ry * .55f;
            sx = -q->body_rx * .5f; sy = cy + q->body_ry * .2f;
            hx = -q->body_rx * .12f; hy = cy - q->body_ry * 1.25f;
            arm = q->leg; paw = q->hoof ? q->hoof : q->leg;
        }
        float cx = hx + 10.0f, r = 52.0f;
        Xf u = xf_child(&body, cx, top, -.08f);
        float canopy[2 * 13];
        for (unsigned i = 0; i <= 12u; ++i) {
            canopy[2 * i] = -fast_sin_turns((float)i / 24.0f + .25f) * r;
            canopy[2 * i + 1] = -fast_sin_turns((float)i / 24.0f) * r * .7f + r * .35f;
        }
        stroke(&body, cx, top - r * .35f, hx, hy + 10.0f, 3.5f, C_DARK);      /* the shaft, down into the paw */
        stroke(&body, hx, hy + 10.0f, hx + 7.0f, hy + 16.0f, 3.5f, C_DARK);   /* and its little hook */
        poly(&u, canopy, 13, C_RED, 1);
        for (int i = -1; i <= 1; i += 2) {
            const float stripe[6] = {0, -r * .35f, (float)i * r * .35f, r * .35f, (float)i * r * .12f, r * .35f};
            poly(&u, stripe, 3, C_YELLOW, 0);
        }
        circle(&u, 0, -r * .35f - 3, 3, C_DARK, 0);
        if (arm >= 0) {                                                          /* the arm, a paper strip with its shadow */
            float dx = hx - sx, dy = hy - sy, len = fm_sqrtf(dx * dx + dy * dy) + .01f;
            float nx = -dy / len * 5.5f, ny = dx / len * 5.5f;
            const float strip[8] = {sx + nx, sy + ny, hx + nx, hy + ny, hx - nx, hy - ny, sx - nx, sy - ny};
            poly(&body, strip, 4, arm, 1);
            circle(&body, sx, sy, 5.5f, arm, 0);
        }
        if (paw >= 0)
            circle(&body, hx, hy, 7.5f, paw, 1);                                     /* the paw, gripping the handle */
    }
}

/* Dinosaurs: a smoking volcano, a far-off hill and big ferns */
static void stage_dinos(void)
{
    sky();
    ground(0);
    Xf screen = xf(0, 0, 1, 1, 0);
    int who = items[BANK_DINOS];
    const float volcano[12] = {142, 196, 178, 112, 186, 116, 198, 111, 206, 114, 250, 196};
    poly(&screen, volcano, 6, C_BROWN, 0);
    const float lava[14] = {178, 112, 186, 116, 198, 111, 206, 114, 212, 130, 196, 124, 186, 138};
    poly(&screen, lava, 7, C_RED, 0);
    for (int i = 0; i < 3; ++i) {                                                    /* and its smoke */
        float u = .1f + (float)i / 3.0f;
        circle(&screen, 192.0f + u * 14.0f, 104.0f - u * 30.0f, 5.0f + u * 9.0f, C_LIGHT, 0);
    }
    for (int side = 0; side < 2; ++side) {                                           /* ferns */
        Xf fern = xf(side ? 226.0f : 14.0f, 206, side ? -1.0f : 1.0f, 1, 0);
        for (int i = 0; i < 5; ++i) {
            Xf leaf = xf_child(&fern, 0, 0, side ? .7f - .4f * (float)i : -.7f + .4f * (float)i);
            ellipse(&leaf, 0, -26, 5, 27, i & 1 ? C_DGREEN : C_GREEN, 0);
        }
    }
    Pose p = pose_now();
    float s = (who == DINO_BRACHIO ? .88f : who == DINO_DIPLO ? .98f : .95f);
    Xf body = xf((who == DINO_BRACHIO || who == DINO_QUETZ ? 128.0f : 116.0f), 206.0f, s, s, 0);
    draw_dino(&body, who, &p);
    friends_layer(&p);
}

/* Fasnacht: the old town and its Münster, and a great painted lantern */
static void stage_fasnacht(void)
{
    sky();
    Xf screen = xf(0, 0, 1, 1, 0);
    int who = items[BANK_FASNACHT];
    static const uint8_t house[5] = {C_CREAM, C_TAN, C_PINK, C_LIGHT, C_GOLD};
    for (int i = 0; i < 6; ++i) {
        float x = (float)i * 42.0f - 6.0f, h = 52.0f + (float)(i * 29 % 23);
        if (i == 1 || i == 2) continue;                                              /* the Münster stands here */
        rounded(&screen, x, 200 - h, 40, h, 1, house[i % 5], 0);
        const float roof[6] = {x - 3, 201 - h, x + 43, 201 - h, x + 20, 178 - h};
        poly(&screen, roof, 3, i & 1 ? C_BROWN : C_RED, 0);
        for (int k = 0; k < 4; ++k)
            rounded(&screen, x + 7.0f + 17.0f * (float)(k & 1), 208 - h + 22.0f * (float)(k / 2), 9, 12, 1, night_mode ? C_YELLOW : C_BLUE, 0);
    }
    Xf m0 = xf(76, 200, 1.02f, 1.02f, 0);
    draw_minster(&m0);
    rounded(&screen, -4, 198, 248, 50, 0, C_DGREY, 0);
    for (int i = 0; i < 14; ++i)                                                     /* cobbles */
        rounded(&screen, (float)(i % 7) * 38.0f - (float)(i / 7) * 16.0f, 211.0f + 14.0f * (float)(i / 7), 26, 6, 3, C_GREY, 0);
    Xf lamp = xf(208, 128, 1, 1, 0);
    stroke(&lamp, 0, 34, 0, 86, 5, C_WOOD);                                          /* the lantern the clique carries */
    rounded(&lamp, -24, -34, 48, 70, 6, C_YELLOW, 1);
    rounded(&lamp, -24, -34, 48, 12, 4, C_RED, 0);
    rounded(&lamp, -24, 24, 48, 12, 4, C_BLUE, 0);
    circle(&lamp, 0, 1, 14, C_ORANGE, 0);
    circle(&lamp, -5, -2, 2.4f, C_DARK, 0);
    circle(&lamp, 5, -2, 2.4f, C_DARK, 0);
    stroke(&lamp, -7, 5, 0, 9, 2.4f, C_DARK);
    stroke(&lamp, 0, 9, 7, 5, 2.4f, C_DARK);
    Pose p = pose_now();
    float s = .98f;
    Xf body = xf(118.0f, 212.0f, s, s, 0);
    draw_fasnacht(&body, who, 0, &p);
    friends_layer(&p);
}

static void stage_instruments(void)
{
    sky();
    ground(1);
    static const float quiet[8];
    float s = .95f;
    Pose fp = pose_now();
    fp.googly = 0;
    Xf obj = xf(120, 138.0f, s, s, 0);
    draw_instrument(&obj, bank == BANK_SYNTHS ? INST_SYNTH + items[bank] : items[BANK_INSTRUMENTS], quiet, 0, 0, 0);
    friends_layer(&fp);
    Pose p = pose_now();
    if (p.googly > 0) {                           /* silly: the instrument comes alive with stick-on googly eyes */
        Xf e = xf_child(&obj, 0, -6, 0);
        eyes(&e, -16, 16, 0, 6, &p);
    }
}

static void stage_vehicles(void)
{
    sky();
    Xf screen = xf(0, 0, 1, 1, 0);
    int idx = items[BANK_VEHICLES];
    /* each vehicle gets its own ground */
    switch (idx) {
    case VEH_BOAT: {                       /* water all the way down, with waves rolling by */
            rounded(&screen, -4, 188, 248, 60, 0, C_BLUE, 0);
            for (int i = -1; i < 7; ++i)
            circle(&screen, (float)i * 40.0f, 189, 11, C_BLUE, 0);   /* scalloped crest */
        for (int row = 0; row < 3; ++row)
            for (int i = -1; i < 6; ++i)
                rounded(&screen, (float)i * 48.0f + (float)row * 17.0f,
                        204.0f + (float)row * 13.0f, 20, 3, 2, C_LIGHT, 0);
        break;
    }
    case VEH_TRAIN: {                      /* tracks: a gravel bed, sleepers and a shiny rail */
        ground(0);
            rounded(&screen, -4, 196, 248, 18, 0, C_GREY, 0);
            for (int i = -1; i < 11; ++i)
            rounded(&screen, (float)i * 24.0f, 199, 14, 9, 1, C_BROWN, 0);
        stroke(&screen, -4, 197, 244, 197, 4, C_DGREY);
        stroke(&screen, -4, 196, 244, 196, 1.5f, C_LIGHT);
        break;
    }
    case VEH_PLANE: {                      /* high in the sky: clouds drift past below, the hills far away */
            float hills[] = {-4, 226, 50, 218, 110, 222, 170, 214, 244, 222, 244, 244, -4, 244};
        poly(&screen, hills, 7, C_GR, 0);
            for (int i = -1; i < 4; ++i) {
            float x = (float)i * 96.0f + 30.0f, y = 206.0f + (float)(i & 1) * 8.0f;
            ellipse(&screen, x, y, 26, 10, C_LIGHT, 0);
            ellipse(&screen, x + 16, y - 7, 15, 10, C_LIGHT, 0);
        }
        break;
    }
    case VEH_ROCKET: {                     /* a launch pad on the grass, with a little tower */
        ground(0);
            rounded(&screen, 70, 192, 100, 10, 3, C_DGREY, 1);
        rounded(&screen, 84, 200, 8, 14, 1, C_DGREY, 0);
        rounded(&screen, 148, 200, 8, 14, 1, C_DGREY, 0);
        rounded(&screen, 188, 96, 10, 98, 2, C_RED, 1);
        for (int i = 0; i < 4; ++i)
            stroke(&screen, 188, 106.0f + (float)i * 24.0f, 198, 118.0f + (float)i * 24.0f, 2, C_LIGHT);
        stroke(&screen, 188, 130, 160, 130, 3, C_RED);
            break;
    }
    case VEH_TRACTOR: {                    /* a farm field: brown furrows */
        ground(0);
            rounded(&screen, -4, 196, 248, 52, 0, C_BROWN, 0);
            for (int row = 0; row < 3; ++row)
            for (int i = -1; i < 6; ++i)
                rounded(&screen, (float)i * 48.0f + (float)row * 16.0f, 203.0f + (float)row * 12.0f, 34, 4, 2, C_SH, 0);
        break;
    }
    default: {                             /* car, fire truck and bike: a road with dashes */
        ground(0);
            rounded(&screen, -4, 194, 248, 26, 0, C_DGREY, 0);
            for (int i = -1; i < 6; ++i)
            rounded(&screen, (float)i * 48.0f + 20.0f, 205, 24, 4, 2, C_YELLOW, 0);
        break;
    }
    }
    Pose p = pose_now();
    float s = .82f, lift = idx == VEH_PLANE ? 60.0f : 0;         /* the plane flies */
    float base = idx == VEH_BOAT ? 205.0f : idx == VEH_ROCKET ? 192.0f : idx == VEH_TRAIN ? 195.0f : 194.0f;
    Xf body = xf(120, base - 50.0f * s - lift, s, s, 0);
    draw_vehicle(&body, idx, 0, 0, &p);
    friends_layer(&p);
}

/* Under the sea: the sky stays up top, the sea fills the rest, with sand, weed and bubbles. */
static void stage_sea(void)
{
    /* Under the sea the weather knob changes the water, not the sky: sunbeams reach down from the surface,
       a stream of bubbles, drifting sparkles, a warm sunset glow, or the deep sea with little glowing lights. */
    Xf screen = xf(0, 0, 1, 1, 0);
    int idx = items[BANK_SEA];
    rounded(&screen, -4, -4, 248, 252, 0, C_SEA, 0);
    if (wx_w[WX_SUN] > .5f || wx_w[WX_SUNSET] > .5f) {                             /* shafts of light from the surface */
        float lean = wx_w[WX_SUNSET] > .5f ? 46.0f : 22.0f;
        static const float at[4] = {30, 96, 150, 204}, wide[4] = {9, 13, 8, 11};
        for (int i = 0; i < 4; ++i) {
            float x = at[i], w = wide[i];
            float shaft[8] = {x - w, 8, x + w, 8, x + w * 1.6f + lean, 206, x - w * .4f + lean, 206};
            poly(&screen, shaft, 4, C_SEAL, 0);
        }
    }
    rounded(&screen, -4, -4, 248, 18, 0, C_SEAL, 0);                               /* the shiny underside of the surface */
    if (wx_w[WX_SUN] > .5f)                                                         /* the sun, wobbly through the water */
        ellipse(&screen, 186, 10, 22, 8, C_YELLOW, 0);
    else if (wx_w[WX_SUNSET] > .5f)
        ellipse(&screen, 186, 10, 26, 8, C_ORANGE, 0);
    else if (night_mode)                                                            /* the moon, wobbly through the water */
        ellipse(&screen, 186, 10, 14, 6, C_CREAM, 0);
    rounded(&screen, -4, 206, 248, 40, 0, C_TAN, 0);
    for (int i = -1; i < 7; ++i)
        circle(&screen, (float)i * 40.0f + 20.0f, 14, 9, C_SEAL, 0);             /* ripples on the surface */
    for (int w = 0; w < 4; ++w) {                                                  /* seaweed */
        static const float at[4] = {18, 64, 186, 226};
        float x = at[w], y = 212.0f;
        for (int k = 0; k < 4; ++k) {
            float y1 = y - 16.0f, sway = fm_sin_turns((float)k * .15f + (float)w * .25f) * (3.0f + 2.0f * (float)k);
            stroke(&screen, x, y, at[w] + sway, y1, 6, (w & 1) ? C_DGREEN : C_GREEN);
            x = at[w] + sway;
            y = y1;
        }
    }
    if (night_mode)                                                                 /* deep sea: little lights */
        for (unsigned i = 0; i < 14u; ++i) {
            uint32_t h = (i + 3u) * 2654435761u;
            float glow = .5f + .5f * fm_sin_turns((float)i * .37f);
            float x = 10.0f + (float)(h % 220u);
            float y = 24.0f + (float)((h >> 8) % 170u);
            static const uint8_t lights[4] = {C_YELLOW, C_LIGHT, C_PINK, C_GREEN};
            if (glow > .3f) {
                circle(&screen, x, y, 3.0f + 4.0f * glow, C_SEAL, 0);
                circle(&screen, x, y, 1.5f + 2.0f * glow, lights[i & 3u], 0);
            }
        }
    for (unsigned i = 0; i < 3u; ++i) {                                             /* bubbles */
        uint32_t h = (i + 1u) * 2654435761u;
        float y = 214.0f - wrapf((float)(h >> 8 & 255u), 140.0f);
        float x = 20.0f + (float)(h % 200u);
        float r = 3.0f + (float)(h >> 4 & 3u);
        circle(&screen, x, y, r, C_LIGHT, 0);
        circle(&screen, x, y, r * .6f, C_SEA, 0);
    }
    Pose p = pose_now();
    float s = .82f;
    float base = idx == SEA_CRAB ? 186.0f : 140.0f;
    Xf body = xf(120, base, s, s, 0);
    draw_sea(&body, idx, 0, 0, &p);
    friends_layer(&p);
}

/* Monsters: the usual sky and grass, with spotty purple rocks and toadstools */
static void stage_monsters(void)
{
    sky();
    ground(0);
    Xf screen = xf(0, 0, 1, 1, 0);
    int idx = items[BANK_MONSTERS];
    ellipse(&screen, 26, 196, 26, 16, C_PURPLE, 1);                                  /* a spotty rock */
    circle(&screen, 18, 190, 4, C_PINK, 0);
    circle(&screen, 32, 198, 3, C_PINK, 0);
    rounded(&screen, 204, 180, 8, 20, 3, C_CREAM, 0);                                /* a toadstool */
    ellipse(&screen, 208, 180, 20, 11, C_RED, 1);
    circle(&screen, 202, 176, 3, C_LIGHT, 0);
    circle(&screen, 214, 178, 3, C_LIGHT, 0);
    Pose p = pose_now();
    float s = .8f;
    Xf body = xf(120, 150.0f, s, s, 0);
    draw_monster(&body, idx, 0, 0, &p);
    friends_layer(&p);
}

/* Outer space: deep blue all over, stars, a far-off Earth and a grey moon to stand on. */
static void stage_space(void)
{
    Xf screen = xf(0, 0, 1, 1, 0);
    int idx = items[BANK_SPACE];
    rounded(&screen, -4, -4, 248, 248, 0, C_BGN, 0);
    for (unsigned i = 0; i < 18u; ++i) {                                          /* stars */
        uint32_t h = (i + 7u) * 2654435761u;
        float x = 8.0f + (float)(h % 224u), y = 8.0f + (float)((h >> 8) % 170u);
        float r = 2.0f + (float)(h >> 20 & 3u);
        star_shape(&screen, x, y, r, r * .4f, 4, 0, (i % 5u) ? C_LIGHT : C_YELLOW, 0);
    }
    circle(&screen, 204, 36, 16, C_BLUE, 0);                                        /* Earth, far away */
    ellipse(&screen, 198, 30, 7, 5, C_GREEN, 0);
    ellipse(&screen, 210, 42, 5, 4, C_GREEN, 0);
    if (wx_w[WX_SUN] > .5f)                                                         /* the sun, far off but bright */
        star_shape(&screen, 36, 34, 22, 15, 10, 0, C_YELLOW, 0);
    else if (wx_w[WX_SUNSET] > .5f)                                                 /* sunset: it sinks behind the moon */
        circle(&screen, 40, 200, 26, C_ORANGE, 0);
    rounded(&screen, -4, 204, 248, 44, 0, C_GREY, 0);                               /* the moon's ground */
    for (int i = 0; i < 4; ++i) {
        static const float cx[4] = {28, 92, 160, 214};
        ellipse(&screen, cx[i], 218.0f + (float)(i & 1) * 10.0f, 14.0f - (float)(i & 1) * 4.0f, 4, C_DGREY, 0);
    }
    Pose p = pose_now();
    float s = .8f;
    float base = idx == SPACE_ROBOT || idx == SPACE_ALIEN ? 148.0f : idx == SPACE_ASTRONAUT ? 142.0f : 124.0f;
    Xf body = xf(120, base, s, s, 0);
    draw_space(&body, idx, 0, 0, &p);
    friends_layer(&p);
}

static void stage_drums(void)
{
    sky();
    ground(2);
    static const float quiet[NKEYS];
    Pose p = pose_now();
    Xf kit = xf(120, 132, 1, 1, 0);
    draw_kit(&kit, items[BANK_DRUMS], quiet, quiet, 0);
    friends_layer(&p);
}

#include "train.c"

/* The draw buffer keeps an RGB565 copy so stable parts of the LCD stay quiet. */
static uint32_t redraws, changes;       /* pictures drawn, and those that differed from the last, for the tests */

static void present_display(void)
{
    int changed = 0;
    for (int top = 0; top < SCREEN_H; top += STRIP_H) {
        int left = SCREEN_W, right = 0;
        if (!have_previous) {
            left = 0;
            right = SCREEN_W;
        } else {
            for (int row = top; row < top + STRIP_H; ++row) {
                const uint32_t *line32 = (const uint32_t *)&cv_px[row * SCREEN_W];
                const uint32_t *prev32 = (const uint32_t *)&previous_image[row * SCREEN_W];
                int lim_l = left >> 1;
                for (int w = 0; w < lim_l; ++w)
                    if (line32[w] != prev32[w]) {
                        left = w << 1;
                        break;
                    }
                int lim_r = right >> 1;
                for (int w = (SCREEN_W >> 1) - 1; w >= lim_r; --w)
                    if (line32[w] != prev32[w]) {
                        right = (w + 1) << 1;
                        break;
                    }
            }
        }
        if (left >= right)
            continue;
        changed = 1;
        int width = right - left;
        lcd_sync();
        for (int row = 0; row < STRIP_H; ++row) {
            int offset = (top + row) * SCREEN_W + left;
            memcpy(&transfer_strip[row * width], &cv_px[offset], (unsigned)width * sizeof(uint16_t));
            memcpy(&previous_image[offset], &cv_px[offset], (unsigned)width * sizeof(uint16_t));
        }
        lcd_blit((unsigned)left, (unsigned)top, (unsigned)width, STRIP_H, transfer_strip);
    }
    have_previous = 1;
    changes += (uint32_t)changed;
}

void app_splash(void)
{
    load_settings();
    lcd_fill(0, 0, SCREEN_W, SCREEN_H, screen_off ? RGB(0, 0, 0) : muted(246, 215, 167));
}

static void display_reset(void)
{
    paper_palette();
    have_previous = 0;
    frame_pending = 1;
    last_step = UINT32_MAX;
    card_at = meter_at = synth_at = deck_at = 0;
    card_text = meter_label = NULL;
}

#include "version_gen.h"         /* APP_BUILD: the version in fm1.toml's id_prefix, written by build.sh */
#define VERSION_MS 6000u

static void display_frame(void)
{
    uint32_t now = plat_ms();
    uint32_t step = now / (weather_moves() ? STEP_MS : STILL_MS);
    int black = screen_off && !grown_up;
    static int card_was;
    int card = band_on && band_card_up(now);
    if (!frame_pending && (step == last_step || deep_sleep || black))
        return;                       /* in a deep nap the screen holds its last picture */
    if (!frame_pending && band_on && card == card_was && now > VERSION_MS + 500u && !show_load && !grown_up)
        return;                       /* a whole train takes a while to draw: only when it is another one */
    card_was = card;
    frame_pending = 0;
    last_step = step;
    ++redraws;
    shape_serial = 0;
    if (black) {
        cv_begin(SCREEN_W, SCREEN_H, 0);
        present_display();
        return;
    }
    float t = (float)(now % 3600000u) * .001f;
    set_daylight(knob_night);
    cv_begin(SCREEN_W, SCREEN_H, swap16(day_bg));
    if (band_on)
        stage_train();
    else switch (bank) {
    case BANK_ANIMALS: stage_animals(); break;
    case BANK_DINOS: stage_dinos(); break;
    case BANK_FASNACHT: stage_fasnacht(); break;
    case BANK_SYNTHS:
    case BANK_INSTRUMENTS: stage_instruments(); break;
    case BANK_DRUMS: stage_drums(); break;
    case BANK_SEA: stage_sea(); break;
    case BANK_SPACE: stage_space(); break;
    case BANK_MONSTERS: stage_monsters(); break;
    default: stage_vehicles(); break;
    }
    if (!band_on)
        weather(now, t);
    cards(now);
    if (band_on)
        deck_card(now);
    if (now < VERSION_MS) {           /* just switched on: which version this is, the two digits after FM-1_7831 */
        Xf screen = xf(0, 0, 1, 1, 0);
        rounded(&screen, 92, 200, 56, 32, 12, C_DARK, 0);
        text_center(120, 216, &FONT_B, APP_BUILD, C_LIGHT);
    }
    if (show_load) {                  /* the engine's load now and its peak in the last two seconds, and dropouts */
        static uint32_t peak_at;
        static unsigned shown_peak;
        if (now - peak_at > 2000u) {
            shown_peak = cpu_peak;
            cpu_peak = cpu_load;
            peak_at = now;
        }
        char line[40];
        unsigned n = 0;
        n = put_text(line, n, "LOAD ");
        n = put_num(line, n, cpu_load);
        n = put_text(line, n, "% PEAK ");
        n = put_num(line, n, shown_peak);
        n = put_text(line, n, "% DROPS ");
        n = put_num(line, n, plat_xruns());
        line[n] = 0;
        Xf screen = xf(0, 0, 1, 1, 0);
        rounded(&screen, 6, 206, 228, 26, 8, C_DARK, 0);
        text_center(120, 212, &FONT_S, line, C_LIGHT);
    }
    if (grown_up) {
        char line[40];
        unsigned n = put_text(line, 0, screen_off ? "SCREEN OFF" : "COLOUR ");
        if (!screen_off) {
            n = put_num(line, n, colour);
            n = put_text(line, n, "%");
        }
        line[n] = 0;
        Xf screen = xf(0, 0, 1, 1, 0);
        rounded(&screen, 40, 100, 160, 40, 10, C_DARK, 0);
        text_center(120, 120, &FONT_B, line, C_LIGHT);
    }
    present_display();
}
