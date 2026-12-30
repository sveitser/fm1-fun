/* The music machine: SEQ starts and stops it, and while it runs, six buttons turn one thing each */
static int machine_button(unsigned button, uint32_t now)
{
    static const int8_t what_of[NB] = {
        [B_FX] = MACHINE_DICE + 1, [B_SEL] = MACHINE_BEAT + 1, [B_ENV] = MACHINE_LOW + 1, [B_LFO] = MACHINE_SPEED + 1,
        [B_EDIT] = MACHINE_CLOUDS + 1, [B_SAVE] = MACHINE_KEEP + 1,
    };
    static const char *const beats[MACHINE_BEATS + 1] = {"摇滚", "拉丁", "拍手", "邦戈鼓", "没有鼓"};
    static const char *const basses[MACHINE_BASSES + 1] = {"酸贝斯", "贝斯", "大号", "没有贝斯"};
    static const char *const speeds[3] = {"慢", "中", "快"};
    if (!machine_on || !what_of[button])
        return 0;
    int what = what_of[button] - 1;
    wake_up(now);
    uint32_t lock = plat_lock();
    machine_turn(what);
    plat_unlock(lock);
    show_card(what == MACHINE_DICE ? "新曲子" : what == MACHINE_BEAT ? beats[machine_beat] : what == MACHINE_LOW ? basses[machine_bass] :
              what == MACHINE_SPEED ? speeds[machine_speed] : what == MACHINE_CLOUDS ? (machine_cloud ? "有云" : "没有云") :
              machine_kept ? "记住" : "变一变", CARD_ITEM, now);
    frame_pending = 1;
    return 1;
}

static void toggle_machine(uint32_t now)
{
    int kind, idx, run = !machine_on;
    current_source(&kind, &idx);
    stop_shows();
    teach_on = 0;
    select_at = song_card_at = 0;
    if (run) {
        uint32_t lock = plat_lock();
        machine_run(1, kind, idx, now);
        plat_unlock(lock);
    }
    show_card(run ? "音乐机！" : "再见！", CARD_ITEM, now);
    frame_pending = 1;
}
