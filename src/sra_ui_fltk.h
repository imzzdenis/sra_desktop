#ifndef SRA_UI_FLTK_H
#define SRA_UI_FLTK_H

#include "sra_engine.h"
#include "sra_config.h"

int run_desktop_ui(SraEngine *eng, MidiDevice *midi, SynthEngine *synth,
                   DesktopConfig *cfg, const char *ini_path);

#endif /* SRA_UI_FLTK_H */
