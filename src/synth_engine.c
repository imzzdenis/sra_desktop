/* synth_engine.c — FluidSynth SF2/SF3 wrapper for sra_desktop
 * Uses ALSA on Linux and low-latency WASAPI on Windows. */

#include "synth_engine.h"
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <alsa/asoundlib.h>
#endif

static const char *basename_of(const char *path) {
    const char *s1 = strrchr(path, '/');
    const char *s2 = strrchr(path, '\\');
    const char *s  = (s1 > s2) ? s1 : s2;
    return s ? (s + 1) : path;
}

struct ProbeCtx {
    char (*ids)[128];
    char (*labels)[128];
    int  count;
    int  max_count;
};

static void probe_option_cb(void *data, const char *name, const char *option) {
    struct ProbeCtx *ctx = (struct ProbeCtx *)data;
    (void)name;
    if (!ctx || !option || ctx->count >= ctx->max_count) return;
    snprintf(ctx->ids[ctx->count], 128, "%s", option);
    if (ctx->labels)
        snprintf(ctx->labels[ctx->count], 128, "%s", option);
    ctx->count++;
}

int synth_probe_devices(const char *driver, char out_ids[][128],
                        char out_labels[][128], int max_count) {
    fluid_settings_t *s;
    char key[64];
    struct ProbeCtx ctx;

    if (!out_ids || max_count <= 0) return 0;
    if (!driver || !driver[0] || strcmp(driver, "none") == 0) {
        snprintf(out_ids[0], 128, "default");
        if (out_labels) snprintf(out_labels[0], 128, "default");
        return 1;
    }

    ctx.ids       = out_ids;
    ctx.labels    = out_labels;
    ctx.count     = 0;
    ctx.max_count = max_count;

#ifndef _WIN32
    if (strcmp(driver, "alsa") == 0) {
        int card = -1;
        snprintf(out_ids[0], 128, "default");
        if (out_labels) snprintf(out_labels[0], 128, "default");
        ctx.count = 1;

        while (snd_card_next(&card) == 0 && card >= 0 && ctx.count < max_count) {
            snd_ctl_t *ctl = NULL;
            char hw[16];
            char *card_name = NULL;
            int dev = -1;

            snprintf(hw, sizeof(hw), "hw:%d", card);
            if (snd_ctl_open(&ctl, hw, 0) < 0) continue;
            snd_card_get_name(card, &card_name);

            while (snd_ctl_pcm_next_device(ctl, &dev) == 0 && dev >= 0 &&
                   ctx.count < max_count) {
                snd_pcm_info_t *pcminfo;
                snd_pcm_info_alloca(&pcminfo);
                snd_pcm_info_set_device(pcminfo, dev);
                snd_pcm_info_set_subdevice(pcminfo, 0);
                snd_pcm_info_set_stream(pcminfo, SND_PCM_STREAM_PLAYBACK);
                if (snd_ctl_pcm_info(ctl, pcminfo) == 0) {
                    const char *dev_name = snd_pcm_info_get_name(pcminfo);
                    snprintf(out_ids[ctx.count], 128, "plughw:%d,%d", card, dev);
                    if (out_labels) {
                        snprintf(out_labels[ctx.count], 128, "plughw:%d,%d - %s (%s)",
                                 card, dev,
                                 card_name ? card_name : hw,
                                 dev_name ? dev_name : "PCM");
                    }
                    ctx.count++;
                }
            }
            if (card_name) free(card_name);
            snd_ctl_close(ctl);
        }
        return ctx.count;
    }
#endif

    s = new_fluid_settings();
    if (!s) {
        snprintf(out_ids[0], 128, "default");
        if (out_labels) snprintf(out_labels[0], 128, "default");
        return 1;
    }

    fluid_settings_setstr(s, "audio.driver", driver);
    snprintf(key, sizeof(key), "audio.%s.device", driver);

    fluid_settings_foreach_option(s, key, &ctx, probe_option_cb);
    delete_fluid_settings(s);

    if (ctx.count == 0) {
        snprintf(out_ids[0], 128, "default");
        if (out_labels) snprintf(out_labels[0], 128, "default");
        ctx.count = 1;
    }
    return ctx.count;
}

int synth_init(SynthEngine *se, const char *driver, const char *device,
               int period_size, int periods, int wasapi_exclusive) {
    if (!se) return -1;
    memset(se, 0, sizeof(*se));
    se->sfont_id = -1;
    se->wasapi_exclusive = wasapi_exclusive ? 1 : 0;

    if (!driver || !driver[0]) {
#ifdef _WIN32
        driver = "wasapi";
#else
        driver = "alsa";
#endif
    }
    if (!device || !device[0]) device = "default";
    if (period_size < 32 || period_size > 4096) period_size = 128;
    if (periods < 2 || periods > 16) {
#ifdef _WIN32
        periods = 2;
#else
        periods = 3;
#endif
    }
    se->period_size = period_size;
    se->periods     = periods;
    snprintf(se->driver_name, sizeof(se->driver_name), "%s", driver);
    snprintf(se->device_name, sizeof(se->device_name), "%s", device);

    if (strcmp(driver, "none") == 0)
        return 0;

    se->settings = new_fluid_settings();
    if (!se->settings) return -1;

    fluid_settings_setstr(se->settings, "audio.driver", driver);
    if (strcmp(device, "default") != 0) {
        char dev_key[64];
        snprintf(dev_key, sizeof(dev_key), "audio.%s.device", driver);
        fluid_settings_setstr(se->settings, dev_key, device);
    }
    fluid_settings_setnum(se->settings, "synth.gain", 0.6);
    fluid_settings_setint(se->settings, "synth.polyphony", 128);
    fluid_settings_setint(se->settings, "audio.period-size", period_size);
    fluid_settings_setint(se->settings, "audio.periods", periods);

#ifdef _WIN32
    if (strcmp(driver, "wasapi") == 0) {
        fluid_settings_setint(se->settings, "audio.wasapi.exclusive-mode",
                              se->wasapi_exclusive);
    }
#endif

    se->synth = new_fluid_synth(se->settings);
    if (!se->synth) {
        synth_destroy(se);
        return -1;
    }

    se->adriver = new_fluid_audio_driver(se->settings, se->synth);
    if (!se->adriver) {
        synth_destroy(se);
        return -1;
    }

    se->initialized = 1;
    return 0;
}

void synth_destroy(SynthEngine *se) {
    if (!se) return;
#ifdef _WIN32
    if (se->sf_thread) {
        WaitForSingleObject(se->sf_thread, INFINITE);
        CloseHandle(se->sf_thread);
        se->sf_thread = NULL;
    }
#else
    if (se->sf_thread_active) {
        pthread_join(se->sf_thread, NULL);
        se->sf_thread_active = 0;
    }
#endif
    if (se->adriver) { delete_fluid_audio_driver(se->adriver); se->adriver = NULL; }
    if (se->synth)   { delete_fluid_synth(se->synth);          se->synth   = NULL; }
    if (se->settings){ delete_fluid_settings(se->settings);    se->settings= NULL; }
    se->sfont_id    = -1;
    se->initialized = 0;
    se->sf_name[0]  = '\0';
}

int synth_load_sf(SynthEngine *se, const char *path) {
    int id;
    if (!se || !se->synth || !path || !path[0]) return -1;

    if (se->sfont_id >= 0) {
        fluid_synth_sfunload(se->synth, se->sfont_id, 1);
        se->sfont_id = -1;
        se->sf_name[0] = '\0';
    }

    id = fluid_synth_sfload(se->synth, path, 1);
    if (id == FLUID_FAILED) return -1;

    const char *bname = basename_of(path);
    se->sfont_id = id;
    if (strcmp(bname, "default.sf3") == 0) {
        snprintf(se->sf_name, sizeof(se->sf_name), "GeneralUser-GS (SF3)");
    } else {
        snprintf(se->sf_name, sizeof(se->sf_name), "%s", bname);
    }
    return 0;
}

#ifdef _WIN32
static DWORD WINAPI sf_load_thread_fn(LPVOID arg) {
#else
static void *sf_load_thread_fn(void *arg) {
#endif
    SynthEngine *se = (SynthEngine *)arg;
    int rc = synth_load_sf(se, se->pending_sf_path);
    se->sf_load_failed = (rc != 0) ? 1 : 0;
    se->sf_loading     = 0;
    return 0;
}

int synth_load_sf_async(SynthEngine *se, const char *path) {
    if (!se || !se->synth || !path || !path[0] || se->sf_loading) return -1;

#ifdef _WIN32
    if (se->sf_thread) {
        WaitForSingleObject(se->sf_thread, INFINITE);
        CloseHandle(se->sf_thread);
        se->sf_thread = NULL;
    }
#else
    if (se->sf_thread_active) {
        pthread_join(se->sf_thread, NULL);
        se->sf_thread_active = 0;
    }
#endif

    snprintf(se->pending_sf_path, sizeof(se->pending_sf_path), "%s", path);
    se->sf_load_failed = 0;
    se->sf_loading     = 1;

#ifdef _WIN32
    se->sf_thread = CreateThread(NULL, 0, sf_load_thread_fn, se, 0, NULL);
    if (!se->sf_thread) {
        se->sf_loading = 0;
        return -1;
    }
#else
    if (pthread_create(&se->sf_thread, NULL, sf_load_thread_fn, se) != 0) {
        se->sf_loading = 0;
        return -1;
    }
    se->sf_thread_active = 1;
#endif
    return 0;
}

void synth_feed_midi(SynthEngine *se, const unsigned char *msg, int len) {
    unsigned char status, type, ch;
    if (!se || !se->synth || se->sfont_id < 0 || !msg || len <= 0) return;

    status = msg[0];
    if (status >= 0xF0) return; /* ignore MIDI Clock / SysEx */

    type = status & 0xF0;
    ch   = status & 0x0F;

    switch (type) {
    case 0x80:
        if (len >= 2) fluid_synth_noteoff(se->synth, ch, msg[1]);
        break;
    case 0x90:
        if (len >= 3) {
            if (msg[2] == 0) fluid_synth_noteoff(se->synth, ch, msg[1]);
            else             fluid_synth_noteon(se->synth, ch, msg[1], msg[2]);
        }
        break;
    case 0xB0:
        if (len >= 3) fluid_synth_cc(se->synth, ch, msg[1], msg[2]);
        break;
    case 0xC0:
        if (len >= 2) fluid_synth_program_change(se->synth, ch, msg[1]);
        break;
    case 0xD0:
        if (len >= 2) fluid_synth_channel_pressure(se->synth, ch, msg[1]);
        break;
    case 0xE0:
        if (len >= 3) {
            int val = ((int)(msg[2] & 0x7F) << 7) | (int)(msg[1] & 0x7F);
            fluid_synth_pitch_bend(se->synth, ch, val);
        }
        break;
    default:
        break;
    }
}

void synth_set_gain(SynthEngine *se, float gain) {
    if (!se || !se->synth) return;
    if (gain < 0.0f) gain = 0.0f;
    if (gain > 2.0f) gain = 2.0f;
    fluid_synth_set_gain(se->synth, gain);
}

void synth_set_reverb(SynthEngine *se, int level_pct, int room_pct) {
    if (!se || !se->synth) return;
    if (level_pct < 0) level_pct = 0;
    if (level_pct > 100) level_pct = 100;
    if (room_pct < 0) room_pct = 0;
    if (room_pct > 100) room_pct = 100;
    fluid_synth_set_reverb_group_level(se->synth, -1, (double)level_pct / 100.0);
    fluid_synth_set_reverb_group_roomsize(se->synth, -1, (double)room_pct / 100.0);
}

void synth_set_chorus(SynthEngine *se, int level_pct) {
    if (!se || !se->synth) return;
    if (level_pct < 0) level_pct = 0;
    if (level_pct > 100) level_pct = 100;
    fluid_synth_set_chorus_group_level(se->synth, -1, (double)level_pct / 50.0);
}
