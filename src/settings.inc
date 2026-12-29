// ================================================================== Saved settings
//
// The switches and sliders in Forge's menu are kept in mhgu_recomp_qol.ini in the game's save data (savedata:/, on the
// PC MHGU Recomp's save folder, %APPDATA%\MHGURecomp\save\save_0, beside the game's own save and other plugins'
// settings). It goes through Forge's save-data mount (the game's own, with its lock; unmounting commits) and nn::fs.
// The game's save system isn't up yet in forge_onInit, so the file is read from forge_onUpdate, tried once a second
// until the save can be mounted. Every setting is read where it is used, so a value applied then takes effect at once.
// A feature whose hooks failed stays off: its value from the file is kept for the file only. A change made in the
// menu is written once the values have stayed the same for a moment, so a slider being dragged is written once, after
// it is let go; nothing is written before the file has been read.
//
// Up to 1.18.1 the file was in the game folder (next to mhgurecomp.ini), through ImGui's ImFileOpen. That file is
// still read in forge_onInit (before the hooks: a feature whose hooks fail is switched off below, as before); if the
// save data has no settings file yet, its values are written there. The old file is never written again.
// (Newer recomp Forges open only app:/ and rom:/ files through ImGui: there the old file isn't read, and it has to be
// copied into the save folder by hand.)
// Without either file the defaults apply.

typedef unsigned long long u64;

extern u32 igImFileOpen(const char *filename, const char *mode); // (0: not opened)
extern bool igImFileClose(u32 file);
extern u64 igImFileGetSize(u32 file);
extern u64 igImFileRead(void *data, u64 size, u64 count, u32 file);

// Forge's save-data API: mounts the game's save through its sSavedata manager (counted; 0 while the save system isn't
// up); unmounting commits what was written
extern u8 forge_fs_mountSaveData(void);
extern void forge_fs_unmountSaveData(void);
extern const char *forge_fs_getSaveDataMountPoint(void); // ("savedata")
// nn::fs (the game's SDK)
extern u32 _ZN2nn2fs8OpenFileEPNS0_10FileHandleEPKci(u32 *handle, const char *path, int mode);
extern u32 _ZN2nn2fs11GetFileSizeEPxNS0_10FileHandleE(long long *size, u32 handle);
extern u32 _ZN2nn2fs8ReadFileENS0_10FileHandleExPvj(u32 handle, long long offset, void *buf, u32 size);
extern u32 _ZN2nn2fs10CreateFileEPKcx(const char *path, long long size);
extern u32 _ZN2nn2fs11SetFileSizeENS0_10FileHandleEx(u32 handle, long long size);
extern u32 _ZN2nn2fs9WriteFileENS0_10FileHandleExPKvjRKNS0_11WriteOptionE(u32 handle, long long offset,
                                                                          const void *buf, u32 size, const int *option);
extern void _ZN2nn2fs9CloseFileENS0_10FileHandleE(u32 handle);
#define FS_OPEN_READ 1
#define FS_OPEN_WRITE_APPEND 6 // (write | allow append)
#define FS_WRITE_FLUSH 1
static bool fs_missing(u32 code) { return (code & 0x3FFFFF) == 0x202; } // (nn::fs ResultPathNotFound)

#define SETTINGS_SECTION "[MHGU Recomp QoL]"
#define SETTINGS_MAX_FILE 4096
#define SETTINGS_SAVE_DELAY 30    // frames without a change before it is written (about half a second)
#define SETTINGS_RETRY_DELAY 600  // frames before a failed write is tried again (about 10 s)
#define SETTINGS_MOUNT_DELAY 60   // frames between attempts to read the file while the save system isn't up (1 s)

typedef struct {
    const char *key;
    bool *flag;            // a switch...
    float *value;          // ...or a slider, within min..max
    float min, max;
    const bool *available; // its feature's hooks (NULL: always available)
    u32 *choice;           // ...or one of a list, saved by name (names[*choice])
    const char *const *names;
    u32 count;
} Setting;
#define NO_CHOICE NULL, NULL, 0 // (a switch or a slider)

// In the menu's order. Keys are never renamed: an option merged into another keeps the other's key, and the keys of
// the options merged away (hold_r_single_gather, merge_item_messages, one_notification_per_spot, send_all_trade_cart,
// send_all_meownster_hunters, auto_deliver_subquests, faster_gathering, faster_sprint, reduce_sprint_stamina) are
// skipped in an old file and left out when it is next written.
static const Setting g_settings[] = {
    {"language", NULL, NULL, 0, 0, NULL, &g_language, LANGUAGE_KEYS, CHOICE_COUNT},
    {"no_pickaxe_or_bug_net", &g_toolless, NULL, 0, 0, &g_toolless_hooked, NO_CHOICE},
    {"gather_whole_spot", &g_gather_all, NULL, 0, 0, &g_gather_hooked, NO_CHOICE},
    {"gathering_speed", NULL, &g_gathering_speed, 1.0f, 4.0f, &g_motion_rate_hooked, NO_CHOICE},
    {"full_item_box", &g_full_box, NULL, 0, 0, &g_full_box_ready, NO_CHOICE},
    {"send_all_rewards", &g_send_all, NULL, 0, 0, &g_send_all_ready, NO_CHOICE},
    {"transport_items_in_pouch", &g_carry_items, NULL, 0, 0, &g_carry_items_hooked, NO_CHOICE},
    {"always_combine", &g_combine_always, NULL, 0, 0, &g_combine_hooked, NO_CHOICE},
    {"auto_deliver_goals", &g_auto_deliver_goals, NULL, 0, 0, &g_auto_delivery_ready, NO_CHOICE},
    {"auto_deliver_account_items", &g_auto_deliver_account, NULL, 0, 0, &g_auto_delivery_ready, NO_CHOICE},
    {"deliver_anywhere", &g_deliver_anywhere, NULL, 0, 0, &g_delivery_hooked, NO_CHOICE},
    {"finish_quest_shortcut", &g_finish_quest, NULL, 0, 0, NULL, NO_CHOICE},
    {"skip_end_delay_shortcut", &g_skip_end_delay, NULL, 0, 0, NULL, NO_CHOICE},
    {"no_hot_cool_drinks", &g_no_extreme, NULL, 0, 0, &g_climate_hooked, NO_CHOICE},
    {"auto_display_map", &qol_field_routes.map_enabled, NULL, 0, 0, &g_map_hooked, NO_CHOICE},
    {"mark_large_monsters", &qol_field_routes.boss_enabled, NULL, 0, 0, &g_boss_hooked, NO_CHOICE},
    {"three_hunter_arts", &g_three_arts, NULL, 0, 0, &g_art_slots_hooked, NO_CHOICE},
    {"sprint_speed", NULL, &g_sprint_speed, 1.0f, 2.0f, &g_motion_rate_hooked, NO_CHOICE},
    {"sprint_stamina_use_percent", NULL, &g_sprint_stamina_percent, 0.0f, 100.0f, &g_sprint_stamina_ready, NO_CHOICE},
    {"max_palico_enthusiasm", &g_max_mood, NULL, 0, 0, &g_mood_hooked, NO_CHOICE},
};
#define SETTING_COUNT (sizeof g_settings / sizeof *g_settings)

static float g_setting_saved[SETTING_COUNT]; // what the file holds (read, or last written; the default when absent)
static float g_setting_seen[SETTING_COUNT];  // the values last frame (to wait for a slider to be let go)
static bool g_settings_ready, g_settings_failed;
static bool g_settings_read;   // the save data's file read (or found missing): from here on, changes are written
static bool g_settings_legacy; // the old file in the game folder was read in forge_onInit
static u32 g_settings_wait; // frames the changed values have stayed the same
static char g_settings_path[48]; // "savedata:/mhgu_recomp_qol.ini"
static u32 g_settings_status = T_COUNT; // (a text of lang.inc; T_COUNT: none yet)

static float setting_get(const Setting *s) {
    if (s->choice) return (float)*s->choice;
    return s->flag ? (*s->flag ? 1.0f : 0.0f) : *s->value;
}
static bool setting_available(const Setting *s) { return !s->available || *s->available; }

// The value as the setting would hold it (a list's index, a switch's 1 / 0, a slider within its range)
static float setting_normalize(const Setting *s, float v) {
    if (s->choice) {
        u32 i = v > 0.0f ? (u32)(v + 0.5f) : 0;
        return (float)(i < s->count ? i : 0);
    }
    if (s->flag) return v != 0.0f ? 1.0f : 0.0f;
    if (v < s->min) v = s->min;
    if (v > s->max) v = s->max;
    return v;
}

static void setting_set(const Setting *s, float v) {
    v = setting_normalize(s, v);
    if (s->choice) *s->choice = (u32)v;
    else if (s->flag) *s->flag = v != 0.0f;
    else *s->value = v;
}

// ------------------------------------------------------------------ the file's text

static bool text_same(const char *a, const char *b, u32 n) { // (b: n characters, a: a whole string)
    for (u32 i = 0; i < n; i++)
        if (!a[i] || a[i] != b[i]) return false;
    return !a[n];
}

// "1", "0", "true", "false", "on", "off", or a number such as "1.5" (no exponent); false when it is none of them
static bool text_value(const char *p, u32 n, float *out) {
    if (text_same("true", p, n) || text_same("on", p, n) || text_same("yes", p, n)) return *out = 1.0f, true;
    if (text_same("false", p, n) || text_same("off", p, n) || text_same("no", p, n)) return *out = 0.0f, true;
    u32 i = 0;
    bool negative = n && p[0] == '-';
    if (negative || (n && p[0] == '+')) i++;
    float v = 0.0f, scale = 1.0f;
    bool digits = false, fraction = false;
    for (; i < n; i++) {
        char c = p[i];
        if (c == '.' && !fraction) {
            fraction = true;
        } else if (c >= '0' && c <= '9') {
            digits = true;
            if (fraction) scale *= 0.1f, v += (float)(c - '0') * scale; // (no division: the interpreter's VFP)
            else v = v * 10.0f + (float)(c - '0');
        } else {
            return false;
        }
    }
    if (!digits) return false;
    *out = negative ? -v : v;
    return true;
}

static bool text_same_nocase(const char *a, const char *b, u32 n) { // (as text_same, ASCII letters in either case)
    for (u32 i = 0; i < n; i++) {
        char x = a[i], y = b[i];
        if (x >= 'A' && x <= 'Z') x += 'a' - 'A';
        if (y >= 'A' && y <= 'Z') y += 'a' - 'A';
        if (!a[i] || x != y) return false;
    }
    return !a[n];
}

static bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r'; }

// Applies every "key = value" line of the file it knows; others (comments, sections, old keys) are skipped. After the
// hooks (hooks_done), an unavailable feature's value is kept for the file only: it stays switched off.
static u32 settings_parse(const char *text, u32 size, bool hooks_done) {
    u32 applied = 0;
    for (u32 at = 0; at < size;) {
        u32 end = at;
        while (end < size && text[end] != '\n') end++;
        u32 a = at, b = end;
        at = end + 1;
        while (a < b && is_space(text[a])) a++;
        if (a == b || text[a] == ';' || text[a] == '#' || text[a] == '[') continue;
        u32 eq = a;
        while (eq < b && text[eq] != '=') eq++;
        if (eq == b) continue;
        u32 key_end = eq;
        while (key_end > a && is_space(text[key_end - 1])) key_end--;
        u32 v = eq + 1;
        while (v < b && is_space(text[v])) v++;
        while (b > v && is_space(text[b - 1])) b--;
        for (u32 i = 0; i < SETTING_COUNT; i++) {
            if (!text_same(g_settings[i].key, text + a, key_end - a)) continue;
            float value = 0.0f;
            bool named = false;
            for (u32 k = 0; g_settings[i].names && k < g_settings[i].count && !named; k++)
                if (text_same_nocase(g_settings[i].names[k], text + v, b - v)) value = (float)k, named = true;
            if (named || (!g_settings[i].names && text_value(text + v, b - v, &value))) {
                if (hooks_done && !setting_available(&g_settings[i])) {
                    g_setting_saved[i] = setting_normalize(&g_settings[i], value);
                } else {
                    setting_set(&g_settings[i], value);
                    g_setting_saved[i] = setting_get(&g_settings[i]);
                }
                applied++;
            }
            break;
        }
    }
    return applied;
}

static u32 text_put(char *out, u32 at, const char *s) {
    while (*s && at < SETTINGS_MAX_FILE) out[at++] = *s++;
    return at;
}

// A switch as 1 / 0; a list by name; a slider with two decimals (every slider is 0 or more)
static u32 text_put_value(char *out, u32 at, const Setting *s, float v) {
    if (s->choice) {
        u32 i = v > 0.0f ? (u32)(v + 0.5f) : 0;
        return text_put(out, at, s->names[i < s->count ? i : 0]);
    }
    if (s->flag) return text_put(out, at, v != 0.0f ? "1" : "0");
    if (!(v > 0.0f)) v = 0.0f;
    if (v > 1000000.0f) v = 1000000.0f;
    u32 hundredths = (u32)(v * 100.0f + 0.5f), whole = hundredths / 100;
    char digits[16];
    u32 n = 0;
    do digits[n++] = (char)('0' + whole % 10), whole /= 10; while (whole && n < 10);
    char text[24];
    u32 k = 0;
    while (n) text[k++] = digits[--n];
    text[k++] = '.';
    text[k++] = (char)('0' + hundredths % 100 / 10);
    text[k++] = (char)('0' + hundredths % 10);
    text[k] = 0;
    return text_put(out, at, text);
}

// ------------------------------------------------------------------ reading and writing

// Mounts the save data and builds the file's path; false while the game's save system isn't up
static bool save_begin(void) {
    if (!(forge_fs_mountSaveData() & 1)) return false;
    if (!g_settings_path[0]) {
        const char *m = forge_fs_getSaveDataMountPoint(), *f = ":/" SETTINGS_FILE;
        u32 n = 0;
        while (m && m[n] && n < 16) g_settings_path[n] = m[n], n++;
        while (*f && n < sizeof g_settings_path - 1) g_settings_path[n++] = *f++;
        g_settings_path[n] = 0;
    }
    return true;
}
static void save_end(void) { forge_fs_unmountSaveData(); } // (commits what was written)

// Writes the file into the mounted save data
static u32 save_write_file(const char *text, u32 size) {
    u32 file = 0;
    u32 code = _ZN2nn2fs8OpenFileEPNS0_10FileHandleEPKci(&file, g_settings_path, FS_OPEN_WRITE_APPEND);
    if (fs_missing(code)) {
        code = _ZN2nn2fs10CreateFileEPKcx(g_settings_path, size);
        if (!code) code = _ZN2nn2fs8OpenFileEPNS0_10FileHandleEPKci(&file, g_settings_path, FS_OPEN_WRITE_APPEND);
    }
    if (code) return code;
    static const int flush = FS_WRITE_FLUSH;
    code = _ZN2nn2fs11SetFileSizeENS0_10FileHandleEx(file, size);
    if (!code) code = _ZN2nn2fs9WriteFileENS0_10FileHandleExPKvjRKNS0_11WriteOptionE(file, 0, text, size, &flush);
    _ZN2nn2fs9CloseFileENS0_10FileHandleE(file);
    return code;
}

static bool settings_write(void) {
    static char text[SETTINGS_MAX_FILE];
    float values[SETTING_COUNT];
    u32 at = text_put(text, 0, "; MHGU Recomp QoL settings. Written by the plugin when they change in the Forge menu (Insert).\n"
                                "; Delete this file to go back to the defaults. Switches: 1 on, 0 off.\n"
                                "; Speeds: 1 is off. Stamina use: 100 is off.\n"
                                "; language: auto (the game's; Korean when its text is Korean), eng, chS, chT or kor.\n");
    at = text_put(text, at, SETTINGS_SECTION "\n");
    for (u32 i = 0; i < SETTING_COUNT; i++) {
        const Setting *s = &g_settings[i];
        // (an unavailable feature, switched off this session: its value in the file stays)
        values[i] = setting_available(s) ? setting_get(s) : g_setting_saved[i];
        at = text_put(text, at, s->key);
        at = text_put(text, at, " = ");
        at = text_put_value(text, at, s, values[i]);
        at = text_put(text, at, "\n");
    }
    if (at >= SETTINGS_MAX_FILE) {
        forge_log(LOG_ERROR, "personal-gathering: settings text too long; not saved");
        return false;
    }
    if (!save_begin()) {
        forge_log(LOG_WARN, "personal-gathering: save data not available; settings not saved");
        return false;
    }
    u32 code = save_write_file(text, at);
    save_end();
    if (code) {
        forge_log(LOG_WARN, "personal-gathering: could not write %s (%08X); settings not saved", g_settings_path, code);
        return false;
    }
    for (u32 i = 0; i < SETTING_COUNT; i++) g_setting_saved[i] = values[i];
    return true;
}

// Before the hooks (forge_onInit): the defaults, and the old file in the game folder (up to 1.18.1) over them
static void settings_load(void) {
    for (u32 i = 0; i < SETTING_COUNT; i++) g_setting_saved[i] = setting_get(&g_settings[i]);
    g_settings_status = T_SETTINGS_DEFAULTS;
    u32 file = igImFileOpen(SETTINGS_FILE, "rb");
    if (!file) return;
    static char text[SETTINGS_MAX_FILE];
    u64 size = igImFileGetSize(file);
    u32 want = size > SETTINGS_MAX_FILE ? SETTINGS_MAX_FILE : (u32)size;
    u32 got = want ? (u32)igImFileRead(text, 1, want, file) : 0;
    igImFileClose(file);
    u32 applied = settings_parse(text, got > want ? want : got, false);
    g_settings_legacy = true;
    forge_log(LOG_INFO, "personal-gathering: %u settings read from the old %s in the game folder", applied, SETTINGS_FILE);
}

// From forge_onUpdate, until it has been done: the save data's file over the values so far. Without it, the old file's
// values (if it was there) are written into the save data. False while the save system isn't up yet.
static bool settings_read_save(void) {
    if (!save_begin()) return false;
    static char text[SETTINGS_MAX_FILE];
    u32 file = 0;
    u32 code = _ZN2nn2fs8OpenFileEPNS0_10FileHandleEPKci(&file, g_settings_path, FS_OPEN_READ);
    if (fs_missing(code)) {
        if (g_settings_legacy) {
            save_end();
            bool moved = settings_write();
            g_settings_status = moved ? T_SETTINGS_SAVED : T_SETTINGS_NOT_SAVED;
            g_settings_failed = !moved;
            forge_log(moved ? LOG_INFO : LOG_WARN, "personal-gathering: settings %s from the game folder to %s%s",
                      moved ? "moved" : "could not be moved", g_settings_path,
                      moved ? "; the old file is no longer used" : "");
            return true;
        }
        save_end();
        forge_log(LOG_INFO, "personal-gathering: no %s; default settings", g_settings_path);
        return true;
    }
    if (code) {
        save_end();
        forge_log(LOG_WARN, "personal-gathering: could not open %s (%08X); settings so far kept", g_settings_path, code);
        return true;
    }
    long long size = 0;
    u32 got = 0;
    code = _ZN2nn2fs11GetFileSizeEPxNS0_10FileHandleE(&size, file);
    if (!code && size > 0) {
        got = size > SETTINGS_MAX_FILE ? SETTINGS_MAX_FILE : (u32)size;
        code = _ZN2nn2fs8ReadFileENS0_10FileHandleExPvj(file, 0, text, got);
    }
    _ZN2nn2fs9CloseFileENS0_10FileHandleE(file);
    save_end();
    if (code) {
        forge_log(LOG_WARN, "personal-gathering: could not read %s (%08X); settings so far kept", g_settings_path, code);
        return true;
    }
    u32 applied = settings_parse(text, got, true);
    g_settings_status = T_SETTINGS_LOADED;
    forge_log(LOG_INFO, "personal-gathering: %u settings loaded from %s", applied, g_settings_path);
    return true;
}

// After the hooks (end of forge_onInit): from here on, a change in the menu is written
static void settings_start(void) {
    for (u32 i = 0; i < SETTING_COUNT; i++) g_setting_seen[i] = setting_get(&g_settings[i]);
    g_settings_ready = true;
}

// Every frame: writes the values once they differ from the file's and have stayed the same for a moment
static void settings_update(void) {
    if (!g_settings_ready) return;
    if (!g_settings_read) {
        if (g_settings_wait) {
            g_settings_wait--;
            return;
        }
        g_settings_read = settings_read_save();
        if (!g_settings_read) {
            g_settings_wait = SETTINGS_MOUNT_DELAY;
            return;
        }
        for (u32 i = 0; i < SETTING_COUNT; i++) g_setting_seen[i] = setting_get(&g_settings[i]);
        g_settings_wait = 0;
        return;
    }
    bool moving = false, changed = false;
    for (u32 i = 0; i < SETTING_COUNT; i++) {
        const Setting *s = &g_settings[i];
        if (!setting_available(s)) continue;
        float v = setting_get(s);
        if (v != g_setting_seen[i]) g_setting_seen[i] = v, moving = true;
        if (v != g_setting_saved[i]) changed = true;
    }
    if (moving || !changed) {
        g_settings_wait = 0;
        if (!changed) g_settings_failed = false;
        return;
    }
    if (++g_settings_wait < (g_settings_failed ? SETTINGS_RETRY_DELAY : SETTINGS_SAVE_DELAY)) return;
    g_settings_wait = 0;
    g_settings_failed = !settings_write();
    g_settings_status = g_settings_failed ? T_SETTINGS_NOT_SAVED : T_SETTINGS_SAVED;
}

static void render_settings_status(void) {
    if (g_settings_ready && g_settings_read && g_settings_status < T_COUNT) igTextUnformatted(tr(g_settings_status), NULL);
}
