#ifndef SYNTH_ENGINE_H
#define SYNTH_ENGINE_H

#include <fluidsynth.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    fluid_settings_t     *settings;
    fluid_synth_t        *synth;
    fluid_audio_driver_t *adriver;
    int                   sfont_id;
    int                   initialized;
    char                  driver_name[32];
    char                  device_name[128];
    char                  sf_name[256];
    int                   period_size;
    int                   periods;
    int                   wasapi_exclusive;
    volatile int          sf_loading;
    volatile int          sf_load_failed;
    char                  pending_sf_path[512];
#ifdef _WIN32
    HANDLE                sf_thread;
#else
    pthread_t             sf_thread;
    int                   sf_thread_active;
#endif
} SynthEngine;

/* Enumerate available audio output devices for `driver` into `out_ids` and
   human-readable `out_labels` (may be NULL).  Returns the number found. */
int  synth_probe_devices(const char *driver, char out_ids[][128],
                         char out_labels[][128], int max_count);

/* Initialise FluidSynth with the chosen audio driver, optional device
   ("default" or NULL for system default), buffer period_size & periods:
   - On Linux:   "alsa" (default), "pulseaudio", "pipewire", or "none"
   - On Windows: "wasapi" (default), "dsound", or "none"
   Returns 0 on success, -1 on failure. */
int  synth_init(SynthEngine *se, const char *driver, const char *device,
                int period_size, int periods, int wasapi_exclusive);

/* Tear down audio driver, synth, and settings. */
void synth_destroy(SynthEngine *se);

/* Load a .sf2 or .sf3 SoundFont (unloads any previously loaded one).
   Returns 0 on success, -1 on failure. */
int  synth_load_sf(SynthEngine *se, const char *path);

/* Start loading a .sf2 or .sf3 SoundFont in a background thread.
   Sets se->sf_loading = 1 while running, and se->sf_load_failed on error.
   Returns 0 if background thread started, -1 if busy or invalid. */
int  synth_load_sf_async(SynthEngine *se, const char *path);

/* Feed a 1..3 byte MIDI message from libsracore output into FluidSynth. */
void synth_feed_midi(SynthEngine *se, const unsigned char *msg, int len);

/* Set master gain (0.0 .. 2.0, default ~0.6). */
void synth_set_gain(SynthEngine *se, float gain);

/* Set reverb level (0..100%) and room size (0..100%). */
void synth_set_reverb(SynthEngine *se, int level_pct, int room_pct);

/* Set chorus level (0..100%). */
void synth_set_chorus(SynthEngine *se, int level_pct);

#ifdef __cplusplus
}
#endif

#endif /* SYNTH_ENGINE_H */
