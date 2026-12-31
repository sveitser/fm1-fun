/* Paper cut-out drawing: flat shapes with hard drop shadows, cut slightly differently on every
   stop-motion frame. Shapes are built in a local frame (position, scale, rotation) and filled as
   polygons straight into the 240 x 240 canvas. */

#define SCREEN_W 240
#define SCREEN_H 240
#define MAX_POINTS 64

#include "zh_font_gen.h"

enum {
    C_BG, C_BGN, C_GR, C_GRN, C_LIGHT, C_DARK, C_PINK, C_ORANGE, C_YELLOW, C_BLUE, C_RED, C_SH, C_SHN,
    C_BROWN, C_TAN, C_GREY, C_DGREY, C_PIGPINK, C_GOLD, C_GREEN, C_DGREEN, C_CREAM, C_PURPLE, C_SKY2, C_WOOD, C_ROSE,
    C_SEA, C_SEAL,   /* Under the sea: the water and its lighter shafts, both follow the weather */
    C_COUNT
};

static const uint16_t paper_rgb[C_COUNT] = {
    [C_BG] = RGB(246, 215, 167), [C_BGN] = RGB(70, 64, 120), [C_GR] = RGB(140, 192, 132), [C_GRN] = RGB(78, 107, 90),
    [C_LIGHT] = RGB(255, 247, 234), [C_DARK] = RGB(58, 42, 34), [C_PINK] = RGB(242, 141, 166),
    [C_ORANGE] = RGB(232, 106, 51), [C_YELLOW] = RGB(247, 197, 72), [C_BLUE] = RGB(62, 142, 208),
    [C_RED] = RGB(217, 65, 65), [C_SH] = RGB(185, 143, 98), [C_SHN] = RGB(38, 32, 70),
    [C_BROWN] = RGB(154, 91, 52), [C_TAN] = RGB(217, 160, 102), [C_GREY] = RGB(160, 160, 172),
    [C_DGREY] = RGB(100, 98, 112), [C_PIGPINK] = RGB(244, 170, 178), [C_GOLD] = RGB(228, 166, 52),
    [C_GREEN] = RGB(98, 176, 90), [C_DGREEN] = RGB(58, 120, 62), [C_CREAM] = RGB(242, 227, 198),
    [C_PURPLE] = RGB(138, 108, 200), [C_SKY2] = RGB(250, 228, 190), [C_WOOD] = RGB(196, 132, 80),
    [C_ROSE] = RGB(240, 100, 150),
};

typedef struct { float x, y, sx, sy, c, s, rot; } Xf;

static uint16_t ink_swapped[C_COUNT];
static uint32_t shape_serial;
static int night_mode;

static Xf xf(float x, float y, float sx, float sy, float rot)
{
    return (Xf){x, y, sx, sy, fm_cosf(rot), fm_sinf(rot), rot};
}

static void xf_apply(const Xf *t, float lx, float ly, float *px, float *py)
{
    float X = lx * t->sx, Y = ly * t->sy;
    *px = t->x + X * t->c - Y * t->s;
    *py = t->y + X * t->s + Y * t->c;
}

/* A child frame: placed at (lx, ly) in the parent, turned a little more. */
static Xf xf_child(const Xf *t, float lx, float ly, float rot)
{
    float px, py;
    xf_apply(t, lx, ly, &px, &py);
    return xf(px, py, t->sx, t->sy, t->rot + rot);
}

static float jitter(uint32_t seed)
{
    seed ^= seed >> 15;
    seed *= 0x2c1b3c6du;
    seed ^= seed >> 12;
    seed *= 0x297a2d39u;
    seed ^= seed >> 15;
    return (float)(seed & 0xFFFFu) * (1.0f / 65536.0f) - .5f;
}

static uint8_t sky_time = 255;

/* How much colour the screen shows, 0 (grey) to 100: a grown-up's setting (app.c), saved, so the screen need not shout */
#define COLOUR_FIRST 70u
static uint8_t colour = COLOUR_FIRST;
static uint8_t screen_off;       /* one click below grey: nothing on the screen at all */

static uint16_t muted(int r, int g, int b)
{
    int y = (77 * r + 150 * g + 29 * b) >> 8;
    r = y + (r - y) * (int)colour / 100;
    g = y + (g - y) * (int)colour / 100;
    b = y + (b - y) * (int)colour / 100;
    return RGB((uint8_t)r, (uint8_t)g, (uint8_t)b);
}

static uint16_t paper_ink(int c)
{
    unsigned v = paper_rgb[c], r = v >> 11, g = v >> 5 & 63u, b = v & 31u;
    return muted((int)(r << 3 | r >> 2), (int)(g << 2 | g >> 4), (int)(b << 3 | b >> 2));
}

static void paper_palette(void)
{
    for (unsigned i = 0; i < C_COUNT; ++i)
        ink_swapped[i] = swap16(paper_ink((int)i));
    sky_time = 255;
}

/* The colours for what is drawn next: without colour (somebody resting), faded towards the sky (far away), or as they are */
static uint16_t day_bg;
static void paper_look(int plain, int faded)
{
    uint8_t before = colour;
    unsigned v = swap16(day_bg), f = (unsigned)faded, k = 100u - f;
    if (plain)
        colour = 0;
    for (unsigned i = 0; i < C_COUNT; ++i) {
        unsigned c = paper_ink((int)i);
        c = ((c >> 11) * k + (v >> 11) * f) / 100u << 11 | ((c >> 5 & 63u) * k + (v >> 5 & 63u) * f) / 100u << 5 | ((c & 31u) * k + (v & 31u) * f) / 100u;
        ink_swapped[i] = swap16((uint16_t)c);
    }
    colour = before;
}

/* Knob 1 is the weather. Each zone gives the sky, the grass (snow, in winter) and the shadow colour;
   between zone centres the colours blend, as the weights do. */
static const uint8_t weather_rgb[WX_COUNT][9] = {
    /* sky rgb, grass rgb, shadow rgb */
    {246, 215, 167,  140, 192, 132,  185, 143,  98},   /* sunny */
    {164, 178, 196,  100, 148, 112,  112, 118, 138},   /* rainy */
    {212, 220, 236,  248, 249, 252,  158, 166, 192},   /* snowy */
    {240, 146, 102,  112, 146,  98,  164,  90,  70},   /* sunset */
    { 84,  78, 138,   96, 134, 110,   48,  42,  92},   /* night: a bright twilight blue, so everyone stays easy to see */
};
/* Under the sea the same knob tints the water: water rgb, light-shaft rgb (sunbeams, bubbles, sparkles, sunset, deep sea) */
static const uint8_t sea_rgb[WX_COUNT][6] = {
    { 66, 170, 214,  150, 218, 236},   /* sunbeams: bright turquoise, pale shafts of sun */
    { 56, 136, 200,   92, 168, 222},   /* bubbles */
    { 84, 146, 206,  136, 184, 232},   /* sparkles: a cool, clear blue */
    { 96, 126, 192,  226, 168, 168},   /* sunset: warm pink-orange light reaching down */
    { 44,  70, 142,   64,  96, 168},   /* deep sea: deep blue but not black, so everyone stays easy to see */
};
static float wx_w[WX_COUNT] = {1};
static uint16_t day_gr, day_sh, day_sea, day_seal;

static void set_daylight(int knob)
{
    if (knob < 0) knob = 0;
    if (knob > 100) knob = 100;
    static uint8_t sky_snow = 1;
    if (sky_time == (uint8_t)knob && sky_snow == knob_snow)
        return;
    sky_snow = knob_snow;
    sky_time = (uint8_t)knob;
    weather_weights(knob, wx_w);
    float c[9] = {0};
    for (unsigned i = 0; i < WX_COUNT; ++i)
        for (unsigned k = 0; k < 9; ++k)
            c[k] += (float)weather_rgb[i][k] * wx_w[i];
    for (unsigned k = 0; k < 3; ++k)                 /* heavy snow darkens the sky, a blizzard more */
        c[k] *= 1.0f - (sky_snow > 2u ? .42f : sky_snow > 1u ? .2f : 0) * wx_w[WX_SNOW];
    day_bg = swap16(muted((int)(c[0] + .5f), (int)(c[1] + .5f), (int)(c[2] + .5f)));
    day_gr = swap16(muted((int)(c[3] + .5f), (int)(c[4] + .5f), (int)(c[5] + .5f)));
    day_sh = swap16(muted((int)(c[6] + .5f), (int)(c[7] + .5f), (int)(c[8] + .5f)));
    float w[6] = {0};
    for (unsigned i = 0; i < WX_COUNT; ++i)
        for (unsigned k = 0; k < 6; ++k)
            w[k] += (float)sea_rgb[i][k] * wx_w[i];
    day_sea = swap16(muted((int)(w[0] + .5f), (int)(w[1] + .5f), (int)(w[2] + .5f)));
    day_seal = swap16(muted((int)(w[3] + .5f), (int)(w[4] + .5f), (int)(w[5] + .5f)));
    night_mode = wx_w[WX_NIGHT] > .5f;
}

static uint16_t ink(int color)
{
    if (color == C_BG) return day_bg;
    if (color == C_GR) return day_gr;
    if (color == C_SH) return day_sh;
    if (color == C_SEA) return day_sea;
    if (color == C_SEAL) return day_seal;
    return ink_swapped[color];
}

static void fill_polygon(const float *xs, const float *ys, unsigned n, uint16_t swapped)
{
    /* Precompute non-horizontal edge spans and inverse slopes once (eliminates per-scanline float division). */
    float e_ylo[MAX_POINTS], e_yhi[MAX_POINTS], e_x[MAX_POINTS], e_dx[MAX_POINTS];
    unsigned ne = 0;
    float top = ys[0], bottom = ys[0];
    for (unsigned i = 0, j = n - 1u; i < n; j = i++) {
        float ya = ys[j], yb = ys[i];
        if (yb < top) top = yb;
        if (yb > bottom) bottom = yb;
        if (ya == yb)
            continue;
        if (ya < yb) {
            e_ylo[ne] = ya; e_yhi[ne] = yb;
            e_x[ne] = xs[j]; e_dx[ne] = (xs[i] - xs[j]) / (yb - ya);
        } else {
            e_ylo[ne] = yb; e_yhi[ne] = ya;
            e_x[ne] = xs[i]; e_dx[ne] = (xs[j] - xs[i]) / (ya - yb);
        }
        ++ne;
    }
    int y0 = (int)(top + .5f), y1 = (int)(bottom + .5f);
    if (y0 < 0) y0 = 0;
    if (y1 > SCREEN_H - 1) y1 = SCREEN_H - 1;
    for (int y = y0; y <= y1; ++y) {
        float sy = (float)y + .5f, cross[MAX_POINTS];
        unsigned count = 0;
        for (unsigned e = 0; e < ne; ++e) {
            if (e_ylo[e] <= sy && e_yhi[e] > sy) {
                float x = e_x[e] + (sy - e_ylo[e]) * e_dx[e];
                unsigned k = count++;
                while (k > 0 && cross[k - 1u] > x) {
                    cross[k] = cross[k - 1u];
                    --k;
                }
                cross[k] = x;
            }
        }
        uint16_t *row = &cv_px[y * SCREEN_W];
        for (unsigned i = 0; i + 1u < count; i += 2u) {
            int a = (int)(cross[i] + .5f), b = (int)(cross[i + 1u] + .5f);
            if (a < 0) a = 0;
            if (b > SCREEN_W) b = SCREEN_W;
            for (int x = a; x < b; ++x)
                row[x] = swapped;
        }
    }
}

/* Fill local points as one cut piece. shadow 1: a 4-pixel drop shadow and a bigger wobble. */
static void cut(const Xf *t, const float *pts, unsigned n, int color, int shadow)
{
    float xs[MAX_POINTS], ys[MAX_POINTS];
    if (n > MAX_POINTS) n = MAX_POINTS;
    uint32_t seed = ++shape_serial * 2654435761u;
    float amount = shadow ? 1.6f : .8f;
    for (unsigned i = 0; i < n; ++i) {
        xf_apply(t, pts[2 * i], pts[2 * i + 1], &xs[i], &ys[i]);
        xs[i] += jitter(seed + i * 7u) * amount;
        ys[i] += jitter(seed + i * 7u + 3u) * amount;
    }
    if (shadow) {
        float sx[MAX_POINTS], sy[MAX_POINTS];
        for (unsigned i = 0; i < n; ++i) {
            sx[i] = xs[i] + 4.0f;
            sy[i] = ys[i] + 4.0f;
        }
        fill_polygon(sx, sy, n, ink(C_SH));
    }
    fill_polygon(xs, ys, n, ink(color));
}

static void ellipse(const Xf *t, float cx, float cy, float rx, float ry, int color, int shadow)
{
    float pts[2 * 28];
    float size = (fm_fabsf(rx * t->sx) + fm_fabsf(ry * t->sy)) * .5f;
    unsigned n = (unsigned)fm_clampf(size / 2.2f + 6.0f, 8.0f, 28.0f);
    float inv_n = 1.0f / (float)n;
    for (unsigned i = 0; i < n; ++i) {
        float a = (float)i * inv_n;
        pts[2 * i] = cx + fast_sin_turns(a + .25f) * rx;
        pts[2 * i + 1] = cy + fast_sin_turns(a) * ry;
    }
    cut(t, pts, n, color, shadow);
}

static void circle(const Xf *t, float cx, float cy, float r, int color, int shadow)
{
    ellipse(t, cx, cy, r, r, color, shadow);
}

static void rounded(const Xf *t, float x, float y, float w, float h, float r, int color, int shadow)
{
    float pts[2 * 16];
    float k = fm_minf(r, fm_minf(w, h) * .5f);
    const float corners[4][3] = {{x + w - k, y + k, -.25f}, {x + w - k, y + h - k, 0}, {x + k, y + h - k, .25f}, {x + k, y + k, .5f}};
    unsigned n = 0;
    for (unsigned c = 0; c < 4; ++c)
        for (unsigned j = 0; j < 4; ++j) {
            float a = corners[c][2] + (float)j * (1.0f / 12.0f);
            pts[2 * n] = corners[c][0] + fast_sin_turns(a + .25f) * k;
            pts[2 * n + 1] = corners[c][1] + fast_sin_turns(a) * k;
            ++n;
        }
    cut(t, pts, n, color, shadow);
}

static void poly(const Xf *t, const float *pts, unsigned n, int color, int shadow) { cut(t, pts, n, color, shadow); }

/* A thick stroke: a quad with rounded ends. */
static void stroke(const Xf *t, float x0, float y0, float x1, float y1, float width, int color)
{
    float dx = x1 - x0, dy = y1 - y0, len = fm_sqrtf(dx * dx + dy * dy);
    if (len < .01f)
        len = .01f;
    float nx = -dy / len * width * .5f, ny = dx / len * width * .5f;
    float pts[8] = {x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny};
    cut(t, pts, 4, color, 0);
    if (width * t->sx > 2.5f) {
        ellipse(t, x0, y0, width * .5f, width * .5f, color, 0);
        ellipse(t, x1, y1, width * .5f, width * .5f, color, 0);
    }
}

static void star_shape(const Xf *t, float cx, float cy, float r1, float r2, unsigned points, float turn, int color, int shadow)
{
    float pts[2 * 20];
    if (points > 10u) points = 10u;
    float inv_2p = 1.0f / (float)(points * 2u);
    for (unsigned i = 0; i < points * 2u; ++i) {
        float r = (i & 1u) ? r2 : r1, a = turn - .25f + (float)i * inv_2p;
        pts[2 * i] = cx + fast_sin_turns(a + .25f) * r;
        pts[2 * i + 1] = cy + fast_sin_turns(a) * r;
    }
    cut(t, pts, points * 2u, color, shadow);
}

/* Text in Chinese: characters from zh_font_gen.h, cut to the size beside each Barlow face; ASCII stays Barlow's. */
static unsigned zh_size(const felucca_font_t *f) { return f == &FONT_L ? 2u : f == &FONT_M ? 1u : 0u; }

/* the next character of s (UTF-8, up to three bytes) */
static uint32_t zh_next(const char **s)
{
    const uint8_t *p = (const uint8_t *)*s;
    if (p[0] < 0x80u || !p[1]) { *s += 1; return p[0]; }
    if (p[0] < 0xE0u || !p[2]) { *s += 2; return (p[0] & 31u) << 6 | (p[1] & 63u); }
    *s += 3;
    return (p[0] & 15u) << 12 | (p[1] & 63u) << 6 | (p[2] & 63u);
}

static const ZhGlyph *zh_glyph(unsigned size, uint32_t code)
{
    unsigned lo = zh_first[size], end = zh_first[size + 1u], hi = end;
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2u;
        if (zh_glyphs[mid].code < code) lo = mid + 1u; else hi = mid;
    }
    return lo < end && zh_glyphs[lo].code == code ? &zh_glyphs[lo] : NULL;
}

/* the plain letter under an umlaut (Swiss and German song names), or 0: Barlow draws the letter, zh_text the two dots */
static char umlaut(uint32_t code)
{
    return code == 0xE4u ? 'a' : code == 0xF6u ? 'o' : code == 0xFCu ? 'u' : 0;
}

static int zh_w(const felucca_font_t *f, const char *s)
{
    int w = 0;
    while (*s) {
        uint32_t code = zh_next(&s);
        if (umlaut(code))
            code = (uint8_t)umlaut(code);
        char one[2] = {(char)code, 0};
        const ZhGlyph *g = code < 0x80u ? NULL : zh_glyph(zh_size(f), code);
        w += code < 0x80u ? text_w(f, one) : g ? g->step : 0;
    }
    return w;
}

static void zh_text(int x, int y, const felucca_font_t *f, const char *s, uint16_t rgb)
{
    unsigned size = zh_size(f);
    int top = y + ((int)f->h - (int)zh_cell[size]) / 2, r = rgb >> 11, gr = rgb >> 5 & 63, b = rgb & 31;
    while (*s) {
        uint32_t code = zh_next(&s);
        if (code < 0x80u) {
            char one[2] = {(char)code, 0};
            x = cv_text(x, y, f, one, rgb);
            continue;
        }
        if (umlaut(code)) {
            char one[2] = {umlaut(code), 0};
            int x0 = x, w = text_w(f, one), d = f->h / 8 > 2 ? f->h / 8 : 2;
            x = cv_text(x, y, f, one, rgb);
            for (int side = -1; side <= 1; side += 2)
                for (int j = 0; j < d; ++j)
                    for (int k = 0; k < d; ++k) {
                        int px = x0 + w / 2 + side * d - (side < 0 ? d - 1 : 0) + k, py = y + f->h / 7 + j;
                        if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H)
                            cv_px[py * SCREEN_W + px] = swap16(rgb);
                    }
            continue;
        }
        const ZhGlyph *g = zh_glyph(size, code);
        if (!g)
            continue;
        /* each pixel's grey is unpacked from the odds beside the four before it: see unsqueeze in tools/make_zh_font.py */
        const uint8_t *in = zh_bits + g->at;
        uint32_t code_x = in[0] | (uint32_t)in[1] << 8 | (uint32_t)in[2] << 16;
        uint8_t row[42] = {0};                 /* the greys above, and from k on the left ones of this row; [0] is outside */
        in += 3;
        for (int j = 0; j < g->h; ++j) {
            unsigned left = 0, corner = 0;
            for (int k = 0; k < g->w; ++k) {
                unsigned above = row[k + 1];
                const uint8_t *odds = zh_odds[left | above << 2 | corner << 4 | (k + 1 < g->w ? (unsigned)row[k + 2] : 0u) << 6];
                unsigned slot = code_x & 255u;
                int a = slot < odds[0] ? 0 : slot < odds[1] ? 1 : slot < odds[2] ? 2 : 3;
                unsigned from = a ? odds[a - 1] : 0u, to_odds = a < 3 ? odds[a] : 256u;
                code_x = (to_odds - from) * (code_x >> 8) + slot - from;
                while (code_x < 4096u)
                    code_x = code_x << 8 | *in++;
                corner = above;
                row[k + 1] = (uint8_t)a;
                left = (unsigned)a;
                int px = x + g->x + k, py = top + g->y + j;
                if (!a || px < 0 || px >= SCREEN_W || py < 0 || py >= SCREEN_H)
                    continue;
                uint16_t *to = &cv_px[py * SCREEN_W + px];
                int bg = swap16(*to), nr = (r * a + (bg >> 11) * (3 - a)) / 3,
                    ng = (gr * a + (bg >> 5 & 63) * (3 - a)) / 3, nb = (b * a + (bg & 31) * (3 - a)) / 3;
                *to = swap16((uint16_t)(nr << 11 | ng << 5 | nb));
            }
        }
        x += g->step;
    }
}

static void text_center(int cx, int cy, const felucca_font_t *font, const char *s, int color)
{
    zh_text(cx - zh_w(font, s) / 2, cy - font->h / 2, font, s, paper_ink(color));
}

/* A speech bubble or banner: a cut-paper card with a word on it. */
static void word_card(float cx, float cy, float scale, const char *word, int paper, int inkc)
{
    const felucca_font_t *font = zh_w(&FONT_L, word) < 170 ? &FONT_L : &FONT_M;
    float w = (float)zh_w(font, word) + 26.0f, h = (float)font->h + 14.0f;
    Xf t = xf(cx, cy, scale, scale, 0);
    rounded(&t, -w * .5f, -h * .5f, w, h, h * .5f, paper, 1);
    if (scale > .55f)
        text_center((int)cx, (int)cy + 1, font, word, inkc);
}
