/* sra_engine_desktop.c — Cross-platform real-time engine for sra_desktop */

#include "sra_engine.h"
#include "midi_msg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Locking helpers                                                      */
/* ------------------------------------------------------------------ */

static void eng_lock(SraEngine *eng) {
#ifdef _WIN32
    EnterCriticalSection(&eng->cs);
#else
    pthread_mutex_lock(&eng->cs);
#endif
}

static void eng_unlock(SraEngine *eng) {
#ifdef _WIN32
    LeaveCriticalSection(&eng->cs);
#else
    pthread_mutex_unlock(&eng->cs);
#endif
}

static const char *basename_of(const char *path) {
    const char *s1 = strrchr(path, '/');
    const char *s2 = strrchr(path, '\\');
    const char *s  = (s1 > s2) ? s1 : s2;
    return s ? (s + 1) : path;
}

/* ------------------------------------------------------------------ */
/* libsracore callbacks                                                 */
/* ------------------------------------------------------------------ */

static void cb_timer(SraCore *sra, void *userdata) {
    SraEngine *eng = (SraEngine *)userdata;
#ifdef _WIN32
    LARGE_INTEGER tick;
    QueryPerformanceCounter(&tick);
    sracore_set_now_usec(sra,
        (long)((tick.QuadPart * 1000000LL / eng->freq.QuadPart) % 1000000000LL));
#else
    struct timespec ts;
    (void)eng;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    sracore_set_now_usec(sra,
        (long)((ts.tv_sec % 1000L) * 1000000L + ts.tv_nsec / 1000L));
#endif
}

static void cb_error(SraCore *sra, int code, void *userdata) {
    SraEngine *eng = (SraEngine *)userdata;
    (void)sra;
    if (eng) eng->last_error_code = code;
}

/* ------------------------------------------------------------------ */
/* Output drain                                                         */
/* ------------------------------------------------------------------ */

void midi_out_flush(SraEngine *eng) {
    SRABYTE buf[3];
    int n;
    while ((n = sracore_drain_output(eng->sra, buf)) > 0) {
        if (eng->midi)  midi_device_send(eng->midi, buf, n);
        if (eng->synth) synth_feed_midi(eng->synth, buf, n);
    }
}

/* ------------------------------------------------------------------ */
/* MIDI input callbacks / reader threads                                */
/* ------------------------------------------------------------------ */

#ifdef _WIN32

static void win_midi_data_cb(void *userdata, DWORD dwParam1, int is_ctrl) {
    SraEngine *eng = (SraEngine *)userdata;
    SRABYTE status = (SRABYTE)(dwParam1 & 0xFF);
    SRABYTE d1     = (SRABYTE)((dwParam1 >> 8) & 0xFF);
    SRABYTE d2     = (SRABYTE)((dwParam1 >> 16) & 0xFF);

    if (status >= 0xF0) return;

    eng_lock(eng);
    if (is_ctrl)
        sracore_midi_ctrl_in(eng->sra, status, d1, d2);
    else
        sracore_midi_in(eng->sra, status, d1, d2);
    midi_out_flush(eng);
    eng_unlock(eng);
}

#else /* Linux ALSA rawmidi reader */
#include <poll.h>

static void midi_read_loop(SraEngine *eng, snd_rawmidi_t *handle, int is_ctrl) {
    unsigned char b;
    unsigned char msg[3];
    int got      = 0;
    int expected = 0;
    int in_sysex = 0;
    struct pollfd pfd;

    if (!handle) return;
    snd_rawmidi_nonblock(handle, 1);
    snd_rawmidi_poll_descriptors(handle, &pfd, 1);

    while (!eng->midi_stop_requested) {
        int pr = poll(&pfd, 1, 50);
        if (pr <= 0) continue;

        while (!eng->midi_stop_requested &&
               snd_rawmidi_read(handle, &b, 1) == 1) {
            if (b == 0xf0) { in_sysex = 1; got = 0; continue; }
            if (b == 0xf7) { in_sysex = 0; got = 0; continue; }
            if (in_sysex)  continue;

            if (b >= 0x80) {
                unsigned char type = b & 0xf0;
                if (b >= 0xf8) continue;
                if (b >= 0xf0) { got = 0; continue; }
                msg[0]   = b;
                got      = 1;
                expected = (type == 0xc0 || type == 0xd0) ? 2 : 3;
            } else {
                if (got == 0) continue;
                msg[got++] = b;
                if (got == expected) {
                    SRABYTE d2 = (expected == 3) ? (SRABYTE)msg[2] : 0;
                    eng_lock(eng);
                    if (is_ctrl)
                        sracore_midi_ctrl_in(eng->sra, (SRABYTE)msg[0], (SRABYTE)msg[1], d2);
                    else
                        sracore_midi_in(eng->sra, (SRABYTE)msg[0], (SRABYTE)msg[1], d2);
                    midi_out_flush(eng);
                    eng_unlock(eng);
                    got = 1;
                }
            }
        }
    }
}

static void *midi_in_thread_func(void *arg) {
    SraEngine *eng = (SraEngine *)arg;
    midi_read_loop(eng, eng->midi->h_in, 0);
    return NULL;
}

static void *midi_ctrl_thread_func(void *arg) {
    SraEngine *eng = (SraEngine *)arg;
    midi_read_loop(eng, eng->midi->h_ctrl, 1);
    return NULL;
}

#endif

/* ------------------------------------------------------------------ */
/* Real-time engine thread                                              */
/* ------------------------------------------------------------------ */

#ifdef _WIN32
static DWORD WINAPI engine_thread_func(LPVOID param) {
#else
static void *engine_thread_func(void *param) {
#endif
    SraEngine *eng = (SraEngine *)param;
    while (!eng->stop_requested) {
        int ahead;
        eng_lock(eng);
        sracore_step(eng->sra);
        midi_out_flush(eng);
        ahead = sracore_is_ahead(eng->sra);
        eng_unlock(eng);

        if (ahead) {
#ifdef _WIN32
            Sleep(1);
#else
            struct timespec req = { 0, 1000000L }; /* 1 ms */
            nanosleep(&req, NULL);
#endif
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Lifecycle                                                            */
/* ------------------------------------------------------------------ */

void engine_init(SraEngine *eng, MidiDevice *midi, SynthEngine *synth) {
    memset(eng, 0, sizeof(*eng));
    eng->midi  = midi;
    eng->synth = synth;
    eng->sra   = sracore_create();
#ifdef _WIN32
    InitializeCriticalSection(&eng->cs);
    QueryPerformanceFrequency(&eng->freq);
#else
    pthread_mutex_init(&eng->cs, NULL);
#endif
}

static void start_midi_readers(SraEngine *eng) {
#ifdef _WIN32
    midi_device_open(eng->midi, (void *)win_midi_data_cb, eng);
#else
    eng->midi_stop_requested = 0;
    midi_device_open(eng->midi, NULL, NULL);
    if (eng->midi->h_in &&
        pthread_create(&eng->midi_in_tid, NULL, midi_in_thread_func, eng) == 0) {
        eng->in_thread_started = 1;
    }
    if (eng->midi->h_ctrl &&
        pthread_create(&eng->midi_ctrl_tid, NULL, midi_ctrl_thread_func, eng) == 0) {
        eng->ctrl_thread_started = 1;
    }
#endif
}

static void stop_midi_readers(SraEngine *eng) {
#ifdef _WIN32
    midi_device_close(eng->midi);
#else
    eng->midi_stop_requested = 1;
    if (eng->in_thread_started) {
        pthread_join(eng->midi_in_tid, NULL);
        eng->in_thread_started = 0;
    }
    if (eng->ctrl_thread_started) {
        pthread_join(eng->midi_ctrl_tid, NULL);
        eng->ctrl_thread_started = 0;
    }
    midi_device_close(eng->midi);
#endif
}

int engine_start(SraEngine *eng, int key_ch, int offset, int split_point) {
    SraCallbacks cb = {0};
    int err;

    cb.on_error = cb_error;
    cb.on_timer = cb_timer;
    cb.userdata = eng;

    sracore_set_callbacks(eng->sra, &cb);
    sracore_set_channel(eng->sra, key_ch, offset);
    sracore_set_split_point(eng->sra, split_point);

    if ((err = sracore_init(eng->sra)) != 0)
        return err;

    start_midi_readers(eng);

    eng->stop_requested = 0;
#ifdef _WIN32
    SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
    eng->engine_thread_h = CreateThread(NULL, 0, engine_thread_func, eng, 0, &eng->engine_tid);
    if (!eng->engine_thread_h) return 999;
#else
    if (pthread_create(&eng->engine_tid, NULL, engine_thread_func, eng) != 0)
        return 999;
#endif
    eng->threads_started = 1;
    return 0;
}

void engine_reopen_midi(SraEngine *eng) {
    if (!eng) return;
    stop_midi_readers(eng);
    start_midi_readers(eng);
}

void engine_destroy(SraEngine *eng) {
    if (!eng) return;
    if (eng->threads_started) {
        eng->stop_requested = 1;
#ifdef _WIN32
        if (eng->engine_thread_h) {
            WaitForSingleObject(eng->engine_thread_h, 1000);
            CloseHandle(eng->engine_thread_h);
            eng->engine_thread_h = NULL;
        }
#else
        pthread_join(eng->engine_tid, NULL);
#endif
        eng->threads_started = 0;
    }
    stop_midi_readers(eng);

    if (eng->sra) {
        sracore_destroy(eng->sra);
        eng->sra = NULL;
    }
#ifdef _WIN32
    DeleteCriticalSection(&eng->cs);
#else
    pthread_mutex_destroy(&eng->cs);
#endif
}

/* ------------------------------------------------------------------ */
/* Thread-safe GUI wrappers                                             */
/* ------------------------------------------------------------------ */

void engine_get_status(SraEngine *eng, SraStatus *out) {
    if (!eng || !eng->sra || !out) return;
    eng_lock(eng);
    sracore_get_status(eng->sra, out);
    eng_unlock(eng);
}

int engine_command(SraEngine *eng, SraCommand cmd) {
    int r;
    if (!eng || !eng->sra) return 0;
    eng_lock(eng);
    r = sracore_command(eng->sra, cmd);
    midi_out_flush(eng);
    eng_unlock(eng);
    return r;
}

int engine_set_tempo(SraEngine *eng, int bpm) {
    int r;
    if (!eng || !eng->sra) return 0;
    eng_lock(eng);
    r = sracore_set_tempo(eng->sra, bpm);
    midi_out_flush(eng);
    eng_unlock(eng);
    return r;
}

void engine_set_chord(SraEngine *eng, int root, int bass, ChordTypeId type) {
    if (!eng || !eng->sra) return;
    eng_lock(eng);
    sracore_set_chord(eng->sra, root, bass, type);
    midi_out_flush(eng);
    eng_unlock(eng);
}

void engine_midi_in(SraEngine *eng, SRABYTE status, SRABYTE d1, SRABYTE d2) {
    if (!eng || !eng->sra) return;
    eng_lock(eng);
    sracore_midi_in(eng->sra, status, d1, d2);
    midi_out_flush(eng);
    eng_unlock(eng);
}

void engine_set_channel(SraEngine *eng, int key_ch, int offset) {
    if (!eng || !eng->sra) return;
    eng_lock(eng);
    sracore_set_channel(eng->sra, key_ch, offset);
    eng_unlock(eng);
}

void engine_set_split_point(SraEngine *eng, int split_point) {
    if (!eng || !eng->sra) return;
    eng_lock(eng);
    sracore_set_split_point(eng->sra, split_point);
    eng_unlock(eng);
}

int engine_load_style_file(SraEngine *eng, const char *path) {
    FILE *fp;
    long  sz;
    unsigned char *buf;
    int ok;

    if (!eng || !eng->sra || !path || !path[0]) return 0;

    fp = fopen(path, "rb");
    if (!fp) return 0;
    fseek(fp, 0, SEEK_END);
    sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 0 || sz > 4 * 1024 * 1024) {
        fclose(fp);
        return 0;
    }

    buf = (unsigned char *)malloc((size_t)sz);
    if (!buf) {
        fclose(fp);
        return 0;
    }
    if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
        free(buf);
        fclose(fp);
        return 0;
    }
    fclose(fp);

    eng_lock(eng);
    eng->last_error_code = 0;
    ok = sracore_load_style_memory(eng->sra, buf, (size_t)sz, SRA_SRC_AUTO);
    if (ok) {
        snprintf(eng->style_filename, sizeof(eng->style_filename), "%s",
                 basename_of(path));
        snprintf(eng->style_path, sizeof(eng->style_path), "%s", path);
    }
    midi_out_flush(eng);
    eng_unlock(eng);

    free(buf);
    return ok;
}

int engine_load_default_style(SraEngine *eng) {
    int ok;
    if (!eng || !eng->sra) return 0;
    eng_lock(eng);
    eng->last_error_code = 0;
    ok = sracore_load_style(eng->sra, 0);
    if (ok) {
        snprintf(eng->style_filename, sizeof(eng->style_filename), "style0.mid");
        snprintf(eng->style_path, sizeof(eng->style_path), "style0.mid");
    }
    midi_out_flush(eng);
    eng_unlock(eng);
    return ok;
}
