#ifndef SRA_ENGINE_H
#define SRA_ENGINE_H

#include "sra_types.h"
#include "midi_device.h"
#include "synth_engine.h"
#include "libsracore/sracore.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
#ifdef _WIN32
    CRITICAL_SECTION cs;
    HANDLE           engine_thread_h;
    DWORD            engine_tid;
    LARGE_INTEGER    freq;
#else
    pthread_mutex_t  cs;
    pthread_t        engine_tid;
    pthread_t        midi_in_tid;
    pthread_t        midi_ctrl_tid;
    int              in_thread_started;
    int              ctrl_thread_started;
#endif
    volatile int     stop_requested;
    volatile int     midi_stop_requested;
    int              threads_started;
    MidiDevice      *midi;
    SynthEngine     *synth;
    SraCore         *sra;
    char             style_filename[256];
    char             style_path[512];
    int              last_error_code;
} SraEngine;

void engine_init(SraEngine *eng, MidiDevice *midi, SynthEngine *synth);
int  engine_start(SraEngine *eng, int key_ch, int offset, int split_point);
void engine_destroy(SraEngine *eng);

/* Reopen MIDI devices & restart reader threads (after Settings change). */
void engine_reopen_midi(SraEngine *eng);

/* Thread-safe wrappers around libsracore for the GUI thread */
void engine_get_status(SraEngine *eng, SraStatus *out);
int  engine_command(SraEngine *eng, SraCommand cmd);
int  engine_set_tempo(SraEngine *eng, int bpm);
void engine_set_chord(SraEngine *eng, int root, int bass, ChordTypeId type);
void engine_midi_in(SraEngine *eng, SRABYTE status, SRABYTE d1, SRABYTE d2);
void engine_set_channel(SraEngine *eng, int key_ch, int offset);
void engine_set_split_point(SraEngine *eng, int split_point);
int  engine_load_style_file(SraEngine *eng, const char *path);
int  engine_load_default_style(SraEngine *eng);

void midi_out_flush(SraEngine *eng);

#ifdef __cplusplus
}
#endif

#endif /* SRA_ENGINE_H */
