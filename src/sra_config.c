/* sra_config.c — INI persistence for sra_desktop */

#include "sra_config.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Keycodes matching FLTK Enumerations.H */
#define KEY_BACKSPACE 0xff08
#define KEY_TAB       0xff09
#define KEY_ESCAPE    0xff1b
#define KEY_LEFT      0xff51
#define KEY_UP        0xff52
#define KEY_RIGHT     0xff53
#define KEY_DOWN      0xff54
#define KEY_KP_BASE   0xff80
#define KEY_F_BASE    0xffbd

static const char *kShortcutIniKeys[SC_COUNT] = {
    "key_start", "key_sync", "key_fade", "key_bpm_down", "key_bpm_up", "key_reset",
    "key_ie_a", "key_ie_b", "key_ie_c", "key_ie_d",
    "key_main_a", "key_main_b", "key_main_c", "key_main_d",
    "key_fill_a", "key_fill_b", "key_fill_c", "key_fill_d",
    "key_break",
    "key_drum", "key_bass", "key_acc", "key_mbass",
    "key_chord_sharp", "key_chord_natural", "key_chord_flat",
    "key_pad_1", "key_pad_2", "key_pad_3", "key_pad_4",
    "key_pad_5", "key_pad_6", "key_pad_7", "key_pad_8",
    "key_pad_9", "key_pad_10", "key_pad_11", "key_pad_12",
    "key_cpad_1", "key_cpad_2", "key_cpad_3", "key_cpad_4",
    "key_cpad_5", "key_cpad_6", "key_cpad_7", "key_cpad_8",
    "key_cpad_9", "key_cpad_10", "key_cpad_11", "key_cpad_12",
    "key_transpose_up", "key_transpose_down",
    "key_octave_shift", "key_lower_octave_shift",
    "key_chord_mode", "key_fill_switch", "key_on_bass", "key_clock"
};

static const int kDefaultShortcuts[SC_COUNT] = {
    ' ', KEY_BACKSPACE, '0', '-', '=', KEY_ESCAPE,
    KEY_F_BASE + 1, KEY_F_BASE + 2, KEY_F_BASE + 3, KEY_F_BASE + 4,
    '1', '2', '3', '4',
    'q', 'w', 'e', 'r',
    KEY_TAB,
    KEY_F_BASE + 9, KEY_F_BASE + 10, KEY_F_BASE + 11, KEY_F_BASE + 12,
    't', 'g', 'b',
    'y', 'u', 'i', 'o',
    'h', 'j', 'k', 'l',
    'n', 'm', ',', '.',
    'a', 's', 'd', 'f',
    'z', 'x', 'c', 'v',
    0, 0, 0, 0,
    KEY_RIGHT, KEY_LEFT, KEY_UP, KEY_DOWN,
    '\\', '[', ']', '~'
};

static int str_eq_ci(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return (*a == '\0' && *b == '\0');
}

static int parse_key_name(const char *v) {
    if (!v || !v[0] || str_eq_ci(v, "None")) return 0;
    if (str_eq_ci(v, "Space"))     return ' ';
    if (str_eq_ci(v, "BackSpace")) return KEY_BACKSPACE;
    if (str_eq_ci(v, "Tab"))       return KEY_TAB;
    if (str_eq_ci(v, "Esc") || str_eq_ci(v, "Escape")) return KEY_ESCAPE;
    if (str_eq_ci(v, "Left"))      return KEY_LEFT;
    if (str_eq_ci(v, "Up"))        return KEY_UP;
    if (str_eq_ci(v, "Right"))     return KEY_RIGHT;
    if (str_eq_ci(v, "Down"))      return KEY_DOWN;
    if ((v[0] == 'F' || v[0] == 'f') && isdigit((unsigned char)v[1])) {
        int fn = atoi(v + 1);
        if (fn >= 1 && fn <= 12) return KEY_F_BASE + fn;
    }
    if ((v[0] == 'K' || v[0] == 'k') && (v[1] == 'P' || v[1] == 'p') &&
        v[2] >= '0' && v[2] <= '9' && v[3] == '\0') {
        return KEY_KP_BASE + v[2];
    }
    if (v[1] == '\0') {
        unsigned char c = (unsigned char)v[0];
        if (c >= 'A' && c <= 'Z') return tolower(c);
        if (c == '<') return ',';
        if (c == '>') return '.';
        if (c == '+') return '=';
        if (c == '`') return '~';
        return (int)c;
    }
    return 0;
}

static void format_key_name(int code, char *out, size_t sz) {
    if (code == 0)                 snprintf(out, sz, "None");
    else if (code == ' ')          snprintf(out, sz, "Space");
    else if (code == KEY_BACKSPACE)snprintf(out, sz, "BackSpace");
    else if (code == KEY_TAB)      snprintf(out, sz, "Tab");
    else if (code == KEY_ESCAPE)   snprintf(out, sz, "Esc");
    else if (code == KEY_LEFT)     snprintf(out, sz, "Left");
    else if (code == KEY_UP)       snprintf(out, sz, "Up");
    else if (code == KEY_RIGHT)    snprintf(out, sz, "Right");
    else if (code == KEY_DOWN)     snprintf(out, sz, "Down");
    else if (code >= KEY_F_BASE + 1 && code <= KEY_F_BASE + 12)
        snprintf(out, sz, "F%d", code - KEY_F_BASE);
    else if (code >= KEY_KP_BASE + '0' && code <= KEY_KP_BASE + '9')
        snprintf(out, sz, "KP%c", (char)(code - KEY_KP_BASE));
    else if (code >= 'a' && code <= 'z')
        snprintf(out, sz, "%c", (char)toupper(code));
    else if (code >= 33 && code <= 126)
        snprintf(out, sz, "%c", (char)code);
    else
        snprintf(out, sz, "None");
}

void config_defaults(DesktopConfig *cfg) {
    memset(cfg, 0, sizeof(*cfg));
    cfg->melody_channel = 0;
    cfg->ctrl_offset    = 0;
    cfg->split_point    = 60;
    cfg->on_bass        = 1;
    cfg->reverb_level   = 90;
    cfg->reverb_room    = 40;
    cfg->chorus_level   = 40;
#ifdef _WIN32
    snprintf(cfg->audio_driver, sizeof(cfg->audio_driver), "wasapi");
    cfg->audio_periods = 2;
#else
    snprintf(cfg->audio_driver, sizeof(cfg->audio_driver), "alsa");
    cfg->audio_periods = 3;
#endif
    snprintf(cfg->audio_device, sizeof(cfg->audio_device), "default");
    cfg->audio_period_size = 128;
    cfg->wasapi_exclusive  = 0;
    cfg->soundfont_path[0] = '\0';
    cfg->style_path[0]     = '\0';
    cfg->chord_offset      = 0;
    cfg->nns_mode          = 0;
    memcpy(cfg->shortcuts, kDefaultShortcuts, sizeof(kDefaultShortcuts));
}

static char *trim_ws(char *s) {
    char *e;
    while (*s && isspace((unsigned char)*s)) s++;
    e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = '\0';
    return s;
}

static int find_port_by_name(const MidiPortInfo ports[], int count, const char *name) {
    int i;
    if (!name || !name[0] || strcmp(name, "None") == 0) return -1;
    for (i = 0; i < count; i++) {
        if (strcmp(ports[i].name, name) == 0) return i;
    }
    for (i = 0; i < count; i++) {
        if (strstr(ports[i].name, name) != NULL) return i;
    }
    return -1;
}

int config_load_ini(const char *path, MidiDevice *dev, DesktopConfig *cfg) {
    FILE *fp;
    char line[768];

    if (!path || !dev || !cfg) return 0;
    fp = fopen(path, "r");
    if (!fp) return 0;

    while (fgets(line, sizeof(line), fp)) {
        char *eq, *k, *v;
        char *p = trim_ws(line);
        if (!*p || *p == '#' || *p == ';' || *p == '[') continue;
        eq = strchr(p, '=');
        if (!eq) continue;
        *eq = '\0';
        k = trim_ws(p);
        v = trim_ws(eq + 1);

        if (strcmp(k, "midi_ch") == 0) {
            int ch = atoi(v);
            if (ch >= 1 && ch <= 16) cfg->melody_channel = ch - 1;
        } else if (strcmp(k, "ctrl_offset") == 0) {
            int off = atoi(v);
            if (off >= -2 && off <= 2) cfg->ctrl_offset = off;
        } else if (strcmp(k, "split_point") == 0) {
            int sp = atoi(v);
            if (sp >= 1 && sp <= 127) cfg->split_point = sp;
        } else if (strcmp(k, "on_bass") == 0) {
            cfg->on_bass = atoi(v) ? 1 : 0;
        } else if (strcmp(k, "reverb_level") == 0) {
            int rv = atoi(v);
            if (rv >= 0 && rv <= 100) cfg->reverb_level = rv;
        } else if (strcmp(k, "reverb_room") == 0) {
            int rr = atoi(v);
            if (rr >= 0 && rr <= 100) cfg->reverb_room = rr;
        } else if (strcmp(k, "chorus_level") == 0) {
            int cl = atoi(v);
            if (cl >= 0 && cl <= 100) cfg->chorus_level = cl;
        } else if (strcmp(k, "audio_driver") == 0 && v[0]) {
            snprintf(cfg->audio_driver, sizeof(cfg->audio_driver), "%s", v);
        } else if (strcmp(k, "audio_device") == 0 && v[0]) {
            snprintf(cfg->audio_device, sizeof(cfg->audio_device), "%s", v);
        } else if (strcmp(k, "audio_period_size") == 0) {
            int ps = atoi(v);
            if (ps >= 32 && ps <= 4096) cfg->audio_period_size = ps;
        } else if (strcmp(k, "audio_periods") == 0) {
            int pr = atoi(v);
            if (pr >= 2 && pr <= 16) cfg->audio_periods = pr;
        } else if (strcmp(k, "wasapi_exclusive") == 0) {
            cfg->wasapi_exclusive = atoi(v) ? 1 : 0;
        } else if (strcmp(k, "soundfont_path") == 0) {
            snprintf(cfg->soundfont_path, sizeof(cfg->soundfont_path), "%s", v);
        } else if (strcmp(k, "style_path") == 0) {
            snprintf(cfg->style_path, sizeof(cfg->style_path), "%s", v);
        } else if (strcmp(k, "chord_offset") == 0) {
            int co = atoi(v);
            if (co >= -5 && co <= 5) cfg->chord_offset = co;
        } else if (strcmp(k, "nns_mode") == 0) {
            cfg->nns_mode = atoi(v) ? 1 : 0;
        } else if (strncmp(k, "custom_chord_", 13) == 0) {
            int idx = atoi(k + 13);
            if (idx >= 0 && idx < 12) {
                int r = 0, t = 0, b = -1;
                if (sscanf(v, "%d,%d,%d", &r, &t, &b) == 3 &&
                    r >= 0 && r < 12 && t >= 0 && b >= -1 && b < 12) {
                    cfg->custom_chords[idx].active  = 1;
                    cfg->custom_chords[idx].root    = r;
                    cfg->custom_chords[idx].type_id = t;
                    cfg->custom_chords[idx].bass    = b;
                }
            }
        } else if (strcmp(k, "midi_in") == 0) {
            dev->in_index = find_port_by_name(dev->in_ports, dev->in_count, v);
        } else if (strcmp(k, "midi_out") == 0) {
            dev->out_index = find_port_by_name(dev->out_ports, dev->out_count, v);
        } else if (strcmp(k, "midi_ctrl") == 0) {
            dev->ctrl_index = find_port_by_name(dev->in_ports, dev->in_count, v);
        } else {
            for (int i = 0; i < SC_COUNT; i++) {
                if (strcmp(k, kShortcutIniKeys[i]) == 0) {
                    cfg->shortcuts[i] = parse_key_name(v);
                    break;
                }
            }
        }
    }
    fclose(fp);
    return 1;
}

int config_save_ini(const char *path, const MidiDevice *dev, const DesktopConfig *cfg) {
    FILE *fp;
    const char *in_name   = (dev->in_index   >= 0 && dev->in_index   < dev->in_count)  ? dev->in_ports[dev->in_index].name   : "None";
    const char *out_name  = (dev->out_index  >= 0 && dev->out_index  < dev->out_count) ? dev->out_ports[dev->out_index].name : "None";
    const char *ctrl_name = (dev->ctrl_index >= 0 && dev->ctrl_index < dev->in_count)  ? dev->in_ports[dev->ctrl_index].name : "None";

    if (!path || !dev || !cfg) return 0;
    fp = fopen(path, "w");
    if (!fp) return 0;

    fprintf(fp, "# sra_desktop configuration\n\n");
    fprintf(fp, "[MIDI]\n");
    fprintf(fp, "midi_ch = %d\n", cfg->melody_channel + 1);
    fprintf(fp, "ctrl_offset = %d\n", cfg->ctrl_offset);
    fprintf(fp, "split_point = %d\n", cfg->split_point);
    fprintf(fp, "on_bass = %d\n", cfg->on_bass);
    fprintf(fp, "midi_in = %s\n", in_name);
    fprintf(fp, "midi_out = %s\n", out_name);
    fprintf(fp, "midi_ctrl = %s\n", ctrl_name);

    fprintf(fp, "\n[Audio]\n");
    fprintf(fp, "audio_driver = %s\n", cfg->audio_driver);
    fprintf(fp, "audio_device = %s\n", cfg->audio_device);
    fprintf(fp, "audio_period_size = %d\n", cfg->audio_period_size);
    fprintf(fp, "audio_periods = %d\n", cfg->audio_periods);
    fprintf(fp, "wasapi_exclusive = %d\n", cfg->wasapi_exclusive);
    fprintf(fp, "reverb_level = %d\n", cfg->reverb_level);
    fprintf(fp, "reverb_room = %d\n", cfg->reverb_room);
    fprintf(fp, "chorus_level = %d\n", cfg->chorus_level);
    fprintf(fp, "soundfont_path = %s\n", cfg->soundfont_path);

    fprintf(fp, "\n[Style & Chords]\n");
    fprintf(fp, "style_path = %s\n", cfg->style_path);
    fprintf(fp, "chord_offset = %d\n", cfg->chord_offset);
    fprintf(fp, "nns_mode = %d\n", cfg->nns_mode);
    for (int i = 0; i < 12; i++) {
        if (cfg->custom_chords[i].active) {
            fprintf(fp, "custom_chord_%d = %d,%d,%d\n", i,
                    cfg->custom_chords[i].root,
                    cfg->custom_chords[i].type_id,
                    cfg->custom_chords[i].bass);
        }
    }

    fprintf(fp, "\n[Shortcuts]\n");
    for (int i = 0; i < SC_COUNT; i++) {
        char kname[16];
        format_key_name(cfg->shortcuts[i], kname, sizeof(kname));
        fprintf(fp, "%s = %s\n", kShortcutIniKeys[i], kname);
    }
    fclose(fp);
    return 1;
}
