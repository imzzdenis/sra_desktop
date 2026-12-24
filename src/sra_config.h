#ifndef SRA_CONFIG_H
#define SRA_CONFIG_H

#include "midi_device.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SC_START = 0,
    SC_SYNC,
    SC_FADE,
    SC_BPM_DOWN,
    SC_BPM_UP,
    SC_RESET,
    SC_IE_A, SC_IE_B, SC_IE_C, SC_IE_D,
    SC_MAIN_A, SC_MAIN_B, SC_MAIN_C, SC_MAIN_D,
    SC_FILL_A, SC_FILL_B, SC_FILL_C, SC_FILL_D,
    SC_BREAK,
    SC_DRUM, SC_BASS, SC_ACC, SC_MBASS,
    SC_CHORD_SHARP, SC_CHORD_NATURAL, SC_CHORD_FLAT,
    SC_PAD_1, SC_PAD_2, SC_PAD_3, SC_PAD_4,
    SC_PAD_5, SC_PAD_6, SC_PAD_7, SC_PAD_8,
    SC_PAD_9, SC_PAD_10, SC_PAD_11, SC_PAD_12,
    SC_CPAD_1, SC_CPAD_2, SC_CPAD_3, SC_CPAD_4,
    SC_CPAD_5, SC_CPAD_6, SC_CPAD_7, SC_CPAD_8,
    SC_CPAD_9, SC_CPAD_10, SC_CPAD_11, SC_CPAD_12,
    SC_TRANSPOSE_UP,
    SC_TRANSPOSE_DOWN,
    SC_OCTAVE_SHIFT,
    SC_LOWER_OCTAVE_SHIFT,
    SC_CHORD_MODE,
    SC_TOGGLE_FILL_SWITCH,
    SC_TOGGLE_ON_BASS,
    SC_TOGGLE_CLOCK,
    SC_COUNT
} ShortcutAction;

typedef struct {
    int active;
    int root;    /* 0..11 */
    int type_id; /* ChordTypeId */
    int bass;    /* -1 or 0..11 */
} CustomChordCfg;

typedef struct {
    int  melody_channel;     /* 0..15 (0 = ch 1, 3 = ch 4) */
    int  ctrl_offset;        /* -2..+2 */
    int  split_point;        /* 1..127 (default 60 = C4) */
    int  on_bass;            /* 0 or 1 (default 1) */
    int  reverb_level;       /* 0..100 (default 90) */
    int  reverb_room;        /* 0..100 (default 40) */
    int  chorus_level;       /* 0..100 (default 40) */
    char audio_driver[32];   /* "alsa" / "wasapi" / etc. */
    char audio_device[128];  /* "default" or hardware device name */
    int  audio_period_size;  /* 64, 128, 256, 512, 1024 */
    int  audio_periods;      /* 2, 3, 4 */
    int  wasapi_exclusive;   /* 0 or 1 */
    char soundfont_path[512];
    char style_path[512];
    int  chord_offset;       /* -5..+5 */
    int  nns_mode;           /* 0 or 1 */
    CustomChordCfg custom_chords[12];
    int  shortcuts[SC_COUNT]; /* FLTK keycodes (0 = None) */
} DesktopConfig;

void config_defaults(DesktopConfig *cfg);
int  config_load_ini(const char *path, MidiDevice *dev, DesktopConfig *cfg);
int  config_save_ini(const char *path, const MidiDevice *dev, const DesktopConfig *cfg);

#ifdef __cplusplus
}
#endif

#endif /* SRA_CONFIG_H */
