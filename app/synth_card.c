/* GLO's card: the synth's four knobs, while one of them is turned. */
static void synth_card(uint32_t now)
{
    static const char *const names[SYNTH_KNOBS] = {"走音 DETUNE ", "反馈 FEEDBACK ", "滤波 CUTOFF ", "摇摆 WOBBLE "};
    if (!synth_at || age_s(synth_at, now) >= 2.2f)
        return;
    Xf screen = xf(0, 0, 1, 1, 0);
    char line[40];
    unsigned n = put_text(line, 0, synth_shown < 0 ? (synth_on ? "合成器 SYNTH ON" : "合成器 SYNTH OFF") : names[synth_shown]);
    if (synth_shown >= 0)
        n = put_num(line, n, synth_knob[synth_shown]);
    line[n] = 0;
    rounded(&screen, 12, 6, 216, synth_on ? 62 : 36, 12, C_LIGHT, 1);
    text_center(120, 24, &FONT_S, line, C_DARK);
    for (int i = 0; synth_on && i < SYNTH_KNOBS; ++i) {           /* the four knobs, left to right as on the panel */
        float x = 24.0f + 50.0f * (float)i, full = 42.0f * (float)synth_knob[i] * .01f;
        rounded(&screen, x, 44, 42, 14, 4, C_CREAM, 0);
        if (full >= 4.0f)
            rounded(&screen, x, 44, full, 14, 4, i == synth_shown ? C_ORANGE : C_GREY, 0);
    }
}
