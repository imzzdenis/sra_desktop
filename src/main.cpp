/* main.cpp — Entry point for sra_desktop */

#include "midi_device.h"
#include "synth_engine.h"
#include "sra_engine.h"
#include "sra_config.h"
#include "sra_ui_fltk.h"

#ifdef _WIN32
#  define INI_NAME "sra_desktop.ini"
#else
#  define INI_NAME "sra_desktop.ini"
#endif

static int file_exists(const char *path) {
    FILE *fp = path && path[0] ? fopen(path, "rb") : NULL;
    if (!fp) return 0;
    fclose(fp);
    return 1;
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    MidiDevice    midi;
    SynthEngine   synth;
    SraEngine     eng;
    DesktopConfig cfg;

    config_defaults(&cfg);
    midi_device_probe(&midi);
    if (!config_load_ini(INI_NAME, &midi, &cfg)) {
        config_save_ini(INI_NAME, &midi, &cfg);
    }

    synth_init(&synth, cfg.audio_driver, cfg.audio_device,
               cfg.audio_period_size, cfg.audio_periods, cfg.wasapi_exclusive);
    synth_set_reverb(&synth, cfg.reverb_level, cfg.reverb_room);
    synth_set_chorus(&synth, cfg.chorus_level);

    engine_init(&eng, &midi, &synth);
    engine_start(&eng, cfg.melody_channel, cfg.ctrl_offset, cfg.split_point);
    if (cfg.style_path[0] && strcmp(cfg.style_path, "style0.mid") != 0) {
        if (!engine_load_style_file(&eng, cfg.style_path)) {
            engine_load_default_style(&eng);
        }
    } else {
        engine_load_default_style(&eng);
    }
    SraStatus st{};
    engine_get_status(&eng, &st);
    if (st.on_bass != cfg.on_bass) {
        engine_command(&eng, SRA_CMD_TOGGLE_ON_BASS);
    }

    if (file_exists(cfg.soundfont_path)) {
        synth_load_sf_async(&synth, cfg.soundfont_path);
    } else if (file_exists("default.sf3")) {
        snprintf(cfg.soundfont_path, sizeof(cfg.soundfont_path), "default.sf3");
        synth_load_sf_async(&synth, "default.sf3");
    } else if (file_exists("default.sf2")) {
        snprintf(cfg.soundfont_path, sizeof(cfg.soundfont_path), "default.sf2");
        synth_load_sf_async(&synth, "default.sf2");
    }

    int ret = run_desktop_ui(&eng, &midi, &synth, &cfg, INI_NAME);

    engine_destroy(&eng);
    synth_destroy(&synth);
    return ret;
}
