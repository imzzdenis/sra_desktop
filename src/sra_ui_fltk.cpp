/* sra_ui_fltk.cpp — Dark arranger panel UI matching sra_android layout 1:1 */

#include "sra_ui_fltk.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Flex.H>
#include <FL/Fl_Hor_Slider.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_Repeat_Button.H>
#include <FL/Fl_Spinner.H>
#include <FL/fl_ask.H>

#include <cctype>
#include <cstdio>
#include <cstring>

/* ------------------------------------------------------------------ */
/* Theme colors (matching sra_android activity_main.xml)                */
/* ------------------------------------------------------------------ */
static const Fl_Color COL_BG          = fl_rgb_color(0x12, 0x14, 0x17);
static const Fl_Color COL_CARD        = fl_rgb_color(0x1E, 0x22, 0x28);
static const Fl_Color COL_BTN_TOP     = fl_rgb_color(0x2E, 0x3B, 0x4E);
static const Fl_Color COL_BTN_TR      = fl_rgb_color(0x37, 0x47, 0x4F);
static const Fl_Color COL_BTN_NAT     = fl_rgb_color(0x45, 0x5A, 0x64);
static const Fl_Color COL_BTN_IE      = fl_rgb_color(0x45, 0x5A, 0x64);
static const Fl_Color COL_BTN_MAIN    = fl_rgb_color(0x15, 0x65, 0xC0);
static const Fl_Color COL_BTN_FILL    = fl_rgb_color(0x00, 0x83, 0x8F);
static const Fl_Color COL_BTN_BREAK   = fl_rgb_color(0x6A, 0x1B, 0x9A);
static const Fl_Color COL_BTN_PART_ON = fl_rgb_color(0x2E, 0x7D, 0x32);
static const Fl_Color COL_BTN_RST     = fl_rgb_color(0x5D, 0x40, 0x37);
static const Fl_Color COL_BTN_START   = fl_rgb_color(0x2E, 0x7D, 0x32);
static const Fl_Color COL_BTN_STOP    = fl_rgb_color(0xC6, 0x28, 0x28);
static const Fl_Color COL_BTN_CHORD   = fl_rgb_color(0x26, 0x32, 0x38);
static const Fl_Color COL_BTN_CUSTOM  = fl_rgb_color(0x1E, 0x27, 0x2C);
static const Fl_Color COL_BTN_PENDING = fl_rgb_color(0xEF, 0x6C, 0x00);

static const Fl_Color COL_TEXT_CYAN   = fl_rgb_color(0x00, 0xE5, 0xFF);
static const Fl_Color COL_TEXT_GOLD   = fl_rgb_color(0xFF, 0xD5, 0x4F);
static const Fl_Color COL_TEXT_TEAL   = fl_rgb_color(0x80, 0xCB, 0xC4);
static const Fl_Color COL_TEXT_MAIN   = fl_rgb_color(0xE0, 0xE0, 0xE0);
static const Fl_Color COL_TEXT_DIM    = fl_rgb_color(0xB0, 0xBE, 0xC5);

static const char *kSlotNames[18] = {
    "IntroA", "MainA", "FillA", "MainB", "FillB", "EndA",
    "IntroB", "MainC", "FillC", "MainD", "FillD", "EndB",
    "IntroC", "EndC", "IntroD", "EndD", "FillE", "Break"
};

static const char *kNoteNames[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static const char *kNnsRoots[12] = {
    "1", "b2", "2", "b3", "3", "4", "#4", "5", "b6", "6", "b7", "7"
};

struct ChordTypeEntry {
    ChordTypeId id;
    const char *suffix;
    int         n_notes;
    int         intervals[5];
};

static const ChordTypeEntry kChordTypes[] = {
    { CHORD_X,       "",      3, { 0, 4, 7, 0, 0 } },
    { CHORD_XM,      "m",     3, { 0, 3, 7, 0, 0 } },
    { CHORD_X7,      "7",     4, { 0, 4, 7, 10, 0 } },
    { CHORD_XMAJ7,   "maj7",  4, { 0, 4, 7, 11, 0 } },
    { CHORD_XM7,     "m7",    4, { 0, 3, 7, 10, 0 } },
    { CHORD_X6,      "6",     4, { 0, 4, 7, 9, 0 } },
    { CHORD_XM6,     "m6",    4, { 0, 3, 7, 9, 0 } },
    { CHORD_X9,      "9",     5, { 0, 4, 7, 10, 14 } },
    { CHORD_XM9,     "m9",    5, { 0, 3, 7, 10, 14 } },
    { CHORD_XADD9,   "add9",  4, { 0, 4, 7, 14, 0 } },
    { CHORD_XMADD9,  "madd9", 4, { 0, 3, 7, 14, 0 } },
    { CHORD_XMAJ9,   "maj9",  5, { 0, 4, 7, 11, 14 } },
    { CHORD_XSUS4,   "sus4",  3, { 0, 5, 7, 0, 0 } },
    { CHORD_X7SUS4,  "7sus4", 4, { 0, 5, 7, 10, 0 } },
    { CHORD_XAUG,    "aug",   3, { 0, 4, 8, 0, 0 } },
    { CHORD_XDIM,    "dim",   3, { 0, 3, 6, 0, 0 } },
    { CHORD_XDIM7,   "dim7",  4, { 0, 3, 6, 9, 0 } },
    { CHORD_XM75B,   "m7b5",  4, { 0, 3, 6, 10, 0 } }
};

struct ChordPadSpec {
    int         active;
    int         root;      /* 0..11 */
    ChordTypeId type;
    const char *suffix;
    int         bass;      /* -1 = same as root, else 0..11 */
};

/* Fixed 12 chord pads (3 rows x 4), identical to sra_android */
static const ChordPadSpec kFixedPads[12] = {
    /* Row 1: C, F, G, G/B */
    { 1,  0, CHORD_X,  "",  -1 },
    { 1,  5, CHORD_X,  "",  -1 },
    { 1,  7, CHORD_X,  "",  -1 },
    { 1,  7, CHORD_X,  "",  11 },
    /* Row 2: Am, Dm, Em, E7 */
    { 1,  9, CHORD_XM, "m", -1 },
    { 1,  2, CHORD_XM, "m", -1 },
    { 1,  4, CHORD_XM, "m", -1 },
    { 1,  4, CHORD_X7, "7", -1 },
    /* Row 3: C7, D7, A7, Fm */
    { 1,  0, CHORD_X7, "7", -1 },
    { 1,  2, CHORD_X7, "7", -1 },
    { 1,  9, CHORD_X7, "7", -1 },
    { 1,  5, CHORD_XM, "m", -1 }
};

struct UiCtx {
    SraEngine     *eng;
    MidiDevice    *midi;
    SynthEngine   *synth;
    DesktopConfig *cfg;
    const char    *ini_path;

    Fl_Double_Window *win;

    /* Status labels */
    Fl_Box *lbl_style;
    Fl_Box *lbl_tempo_sig;
    Fl_Box *lbl_chord;
    Fl_Box *lbl_beat;
    Fl_Box *lbl_sf;
    Fl_Box *lbl_midi;
    Fl_Box *lbl_extra;

    /* Transport & section buttons */
    Fl_Button *btn_start;
    Fl_Button *btn_sync;
    Fl_Button *btn_fade;
    Fl_Button *btn_bpm_dn;
    Fl_Button *btn_bpm_up;
    Fl_Button *btn_rst;

    Fl_Button *btn_ie[4];
    Fl_Button *btn_main[4];
    Fl_Button *btn_fill[4];
    Fl_Button *btn_break;

    /* Part toggles (DRUM, BASS, ACC, MBASS) */
    Fl_Button *btn_drum;
    Fl_Button *btn_bass;
    Fl_Button *btn_acc;
    Fl_Button *btn_mbass;

    /* Touch chord transpose + NNS + Custom Chord */
    Fl_Button *btn_chord_flat;
    Fl_Button *btn_chord_natural;
    Fl_Button *btn_chord_sharp;
    Fl_Button *btn_fixed_pad[12];
    Fl_Button *btn_custom_pad[12];
    Fl_Button *btn_nns_toggle;
    Fl_Button *btn_custom_chord;

    int          chord_offset;     /* -5 .. +5 */
    int          nns_mode;         /* 0 or 1 */
    int          custom_edit_mode; /* 0 or 1 */
    ChordPadSpec custom_pads[12];

    /* Persistent label buffers */
    char buf_style[300];
    char buf_tempo_sig[64];
    char buf_chord[32];
    char buf_beat[80];
    char buf_sf[300];
    char buf_midi[256];
    char buf_extra[80];
    char buf_natural[32];
    char buf_fixed_lbl[12][24];
    char buf_custom_lbl[12][24];
    char pending_sf_save[512];
    int  waiting_sf_save;
    int  last_sfont_id;
};

static Fl_Button *make_btn(const char *label, Fl_Color bg, Fl_Color fg = FL_WHITE, int sz = 12, bool repeat = false) {
    Fl_Button *b = repeat ? (Fl_Button *)new Fl_Repeat_Button(0, 0, 10, 10, label)
                          : new Fl_Button(0, 0, 10, 10, label);
    b->box(FL_FLAT_BOX);
    b->down_box(FL_FLAT_BOX);
    b->color(bg);
    b->selection_color(fl_lighter(bg));
    b->labelcolor(fg);
    b->labelsize(sz);
    b->labelfont(FL_BOLD);
    b->clear_visible_focus();
    return b;
}

static void style_btn_state(Fl_Button *b, Fl_Color bg, Fl_Color fg) {
    if (b->color() != bg || b->labelcolor() != fg) {
        b->color(bg);
        b->selection_color(fl_lighter(bg));
        b->labelcolor(fg);
        b->redraw();
    }
}

static void format_pad_label(const ChordPadSpec *p, int offset, int use_nns,
                             char *out, size_t out_sz) {
    if (!p->active) {
        out[0] = '\0';
        return;
    }
    if (use_nns) {
        int r = ((p->root % 12) + 12) % 12;
        if (p->bass >= 0) {
            int b = ((p->bass % 12) + 12) % 12;
            snprintf(out, out_sz, "%s%s/%s", kNnsRoots[r], p->suffix, kNnsRoots[b]);
        } else {
            snprintf(out, out_sz, "%s%s", kNnsRoots[r], p->suffix);
        }
    } else {
        int r = (((p->root + offset) % 12) + 12) % 12;
        if (p->bass >= 0) {
            int b = (((p->bass + offset) % 12) + 12) % 12;
            snprintf(out, out_sz, "%s%s/%s", kNoteNames[r], p->suffix, kNoteNames[b]);
        } else {
            snprintf(out, out_sz, "%s%s", kNoteNames[r], p->suffix);
        }
    }
}

static void refresh_chord_pads(UiCtx *u) {
    int use_nns = (u->nns_mode && !u->custom_edit_mode);

    if (u->chord_offset == 0)
        snprintf(u->buf_natural, sizeof(u->buf_natural), "Natural (0)");
    else
        snprintf(u->buf_natural, sizeof(u->buf_natural), "Natural (%+d)", u->chord_offset);
    u->btn_chord_natural->label(u->buf_natural);
    u->btn_chord_natural->redraw();

    if (u->chord_offset <= -5) u->btn_chord_flat->deactivate();
    else                       u->btn_chord_flat->activate();
    if (u->chord_offset >= 5)  u->btn_chord_sharp->deactivate();
    else                       u->btn_chord_sharp->activate();

    for (int i = 0; i < 12; i++) {
        format_pad_label(&kFixedPads[i], u->chord_offset, use_nns,
                         u->buf_fixed_lbl[i], sizeof(u->buf_fixed_lbl[i]));
        u->btn_fixed_pad[i]->label(u->buf_fixed_lbl[i]);
        u->btn_fixed_pad[i]->redraw();

        format_pad_label(&u->custom_pads[i], u->chord_offset, use_nns,
                         u->buf_custom_lbl[i], sizeof(u->buf_custom_lbl[i]));
        u->btn_custom_pad[i]->label(u->buf_custom_lbl[i]);
        style_btn_state(u->btn_custom_pad[i],
                        u->custom_edit_mode ? COL_BTN_NAT : COL_BTN_CUSTOM,
                        FL_WHITE);
        u->btn_custom_pad[i]->redraw();
    }

    style_btn_state(u->btn_nns_toggle,
                    use_nns ? COL_BTN_FILL : COL_BTN_TR, FL_WHITE);
    style_btn_state(u->btn_custom_chord,
                    u->custom_edit_mode ? COL_BTN_PENDING : COL_BTN_TR, FL_WHITE);
}

/* ------------------------------------------------------------------ */
/* File pickers                                                         */
/* ------------------------------------------------------------------ */

static void on_load_style(Fl_Widget *, void *v) {
    UiCtx *u = (UiCtx *)v;
    Fl_Native_File_Chooser fc;
    fc.title("Select Style File (.stl / .sty / .prs / .mid)");
    fc.type(Fl_Native_File_Chooser::BROWSE_FILE);
    fc.filter("Style Files\t*.{stl,STL,sty,STY,prs,PRS,mid,MID}");
    if (fc.show() == 0 && fc.filename()) {
        if (engine_load_style_file(u->eng, fc.filename())) {
            snprintf(u->cfg->style_path, sizeof(u->cfg->style_path), "%s", fc.filename());
            config_save_ini(u->ini_path, u->midi, u->cfg);
        } else {
            fl_alert("Invalid style format (error %d).", u->eng->last_error_code);
        }
    }
}

static void start_sf_load_async(UiCtx *u, const char *path) {
    if (u->synth->sf_loading) return;
    if (!u->synth->initialized) {
        synth_init(u->synth, u->cfg->audio_driver, u->cfg->audio_device,
                   u->cfg->audio_period_size, u->cfg->audio_periods,
                   u->cfg->wasapi_exclusive);
    }
    snprintf(u->pending_sf_save, sizeof(u->pending_sf_save), "%s", path);
    if (synth_load_sf_async(u->synth, path) == 0) {
        u->waiting_sf_save = 1;
    } else {
        fl_alert("Failed to load SoundFont:\n%s", path);
    }
}

static void on_load_sf(Fl_Widget *, void *v) {
    UiCtx *u = (UiCtx *)v;
    Fl_Native_File_Chooser fc;
    fc.title("Select SoundFont (.sf2 / .sf3)");
    fc.type(Fl_Native_File_Chooser::BROWSE_FILE);
    fc.filter("SoundFont\t*.{sf2,SF2,sf3,SF3}");
    if (fc.show() == 0 && fc.filename()) {
        start_sf_load_async(u, fc.filename());
    }
}

/* ------------------------------------------------------------------ */
/* Custom chord editor modal                                            */
/* ------------------------------------------------------------------ */

struct CustomChordDlg {
    Fl_Double_Window *dlg;
    Fl_Choice *ch_root;
    Fl_Choice *ch_type;
    Fl_Choice *ch_bass;
    int action; /* 0 = cancel, 1 = save, 2 = clear */
};

static void on_cc_save(Fl_Widget *, void *v)   { ((CustomChordDlg *)v)->action = 1; ((CustomChordDlg *)v)->dlg->hide(); }
static void on_cc_clear(Fl_Widget *, void *v)  { ((CustomChordDlg *)v)->action = 2; ((CustomChordDlg *)v)->dlg->hide(); }
static void on_cc_cancel(Fl_Widget *, void *v) { ((CustomChordDlg *)v)->action = 0; ((CustomChordDlg *)v)->dlg->hide(); }

static void edit_custom_pad(UiCtx *u, int idx) {
    CustomChordDlg d{};
    char title[48];
    snprintf(title, sizeof(title), "Edit Custom Chord #%d", idx + 1);

    d.dlg = new Fl_Double_Window(320, 210, title);
    d.dlg->color(COL_BG);
    d.dlg->set_modal();

    auto make_lbl = [](int y, const char *txt) {
        Fl_Box *b = new Fl_Box(14, y, 100, 26, txt);
        b->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        b->labelcolor(COL_TEXT_MAIN);
        b->labelsize(12);
    };

    make_lbl(16, "Root Note:");
    d.ch_root = new Fl_Choice(120, 16, 184, 26);
    for (int i = 0; i < 12; i++) d.ch_root->add(kNoteNames[i]);

    make_lbl(52, "Chord Type:");
    d.ch_type = new Fl_Choice(120, 52, 184, 26);
    int n_types = (int)(sizeof(kChordTypes) / sizeof(kChordTypes[0]));
    for (int i = 0; i < n_types; i++) {
        d.ch_type->add(kChordTypes[i].suffix[0] ? kChordTypes[i].suffix : "Major");
    }

    make_lbl(88, "Bass (Slash):");
    d.ch_bass = new Fl_Choice(120, 88, 184, 26);
    d.ch_bass->add("None (Root)");
    for (int i = 0; i < 12; i++) d.ch_bass->add(kNoteNames[i]);

    ChordPadSpec *cur = &u->custom_pads[idx];
    if (cur->active) {
        d.ch_root->value(cur->root);
        int t_idx = 0;
        for (int i = 0; i < n_types; i++) {
            if (kChordTypes[i].id == cur->type) { t_idx = i; break; }
        }
        d.ch_type->value(t_idx);
        d.ch_bass->value(cur->bass >= 0 ? cur->bass + 1 : 0);
    } else {
        d.ch_root->value(0);
        d.ch_type->value(0);
        d.ch_bass->value(0);
    }

    Fl_Button *b_clr = make_btn("Clear", COL_BTN_RST);
    b_clr->resize(14, 154, 86, 32);
    b_clr->callback(on_cc_clear, &d);

    Fl_Button *b_can = make_btn("Cancel", COL_BTN_TR);
    b_can->resize(112, 154, 90, 32);
    b_can->callback(on_cc_cancel, &d);

    Fl_Button *b_sav = make_btn("Save", COL_BTN_START);
    b_sav->resize(214, 154, 90, 32);
    b_sav->callback(on_cc_save, &d);

    d.dlg->end();
    d.dlg->show();
    while (d.dlg->shown()) Fl::wait();

    if (d.action == 1) {
        int t_idx = d.ch_type->value();
        cur->active = 1;
        cur->root   = d.ch_root->value();
        cur->type   = kChordTypes[t_idx].id;
        cur->suffix = kChordTypes[t_idx].suffix;
        cur->bass   = d.ch_bass->value() - 1;
        u->cfg->custom_chords[idx].active  = 1;
        u->cfg->custom_chords[idx].root    = cur->root;
        u->cfg->custom_chords[idx].type_id = (int)cur->type;
        u->cfg->custom_chords[idx].bass    = cur->bass;
        config_save_ini(u->ini_path, u->midi, u->cfg);
        refresh_chord_pads(u);
    } else if (d.action == 2) {
        cur->active = 0;
        u->cfg->custom_chords[idx].active = 0;
        config_save_ini(u->ini_path, u->midi, u->cfg);
        refresh_chord_pads(u);
    }
    delete d.dlg;
}

/* ------------------------------------------------------------------ */
/* Settings modal dialog (matching sra_web options & order)             */
/* ------------------------------------------------------------------ */

struct SettingsDlg {
    UiCtx *u;
    Fl_Double_Window *dlg;
    Fl_Choice        *ch_melody;
    Fl_Choice        *ch_offset;
    Fl_Box           *lbl_split;
    Fl_Hor_Slider    *sl_split;
    Fl_Check_Button  *chk_on_bass;
    Fl_Choice        *ch_in;
    Fl_Choice        *ch_ctrl;
    Fl_Choice        *ch_out;
    Fl_Box           *lbl_rev_lvl;
    Fl_Hor_Slider    *sl_rev_lvl;
    Fl_Box           *lbl_rev_room;
    Fl_Hor_Slider    *sl_rev_room;
    Fl_Box           *lbl_cho_lvl;
    Fl_Hor_Slider    *sl_cho_lvl;
    Fl_Choice        *ch_driver;
    Fl_Choice        *ch_audio_dev;
    Fl_Choice        *ch_buf_size;
    Fl_Choice        *ch_buf_periods;
    Fl_Check_Button  *chk_excl;
    char              dev_names[32][128];
    char              dev_labels[32][128];
    int               dev_count;
    char              buf_split[64];
    char              buf_rev_lvl[64];
    char              buf_rev_room[64];
    char              buf_cho_lvl[64];
};

static void populate_audio_devices(SettingsDlg *d, const char *driver, const char *cur_dev) {
    d->ch_audio_dev->clear();
    d->dev_count = synth_probe_devices(driver, d->dev_names, d->dev_labels, 32);
    int sel = 0;
    for (int i = 0; i < d->dev_count; i++) {
        int idx = d->ch_audio_dev->add("x");
        d->ch_audio_dev->replace(idx, d->dev_labels[i]);
        if (cur_dev && strcmp(d->dev_names[i], cur_dev) == 0) sel = i;
    }
    d->ch_audio_dev->value(sel);
    d->ch_audio_dev->redraw();
}

static void on_driver_changed(Fl_Widget *, void *v) {
    SettingsDlg *d = (SettingsDlg *)v;
#ifdef _WIN32
    const char *drivers[] = { "wasapi", "dsound", "none" };
#else
    const char *drivers[] = { "alsa", "pulseaudio", "pipewire", "none" };
#endif
    populate_audio_devices(d, drivers[d->ch_driver->value()], "default");
}

static void format_note_name(int note, char *out, size_t sz) {
    static const char *names[12] = {
        "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
    };
    int oct = (note / 12) - 1;
    snprintf(out, sz, "%s%d (%d)", names[note % 12], oct, note);
}

static void on_split_slide(Fl_Widget *, void *v) {
    SettingsDlg *d = (SettingsDlg *)v;
    int sp = (int)d->sl_split->value();
    char nb[24];
    format_note_name(sp, nb, sizeof(nb));
    snprintf(d->buf_split, sizeof(d->buf_split), "Keyboard Split Point: %s", nb);
    d->lbl_split->label(d->buf_split);
    d->lbl_split->redraw();
}

static void on_rev_lvl_slide(Fl_Widget *, void *v) {
    SettingsDlg *d = (SettingsDlg *)v;
    int val = (int)d->sl_rev_lvl->value();
    snprintf(d->buf_rev_lvl, sizeof(d->buf_rev_lvl), "Reverb Level: %d%%", val);
    d->lbl_rev_lvl->label(d->buf_rev_lvl);
    d->lbl_rev_lvl->redraw();
    if (d->sl_rev_room) {
        synth_set_reverb(d->u->synth, val, (int)d->sl_rev_room->value());
    }
}

static void on_rev_room_slide(Fl_Widget *, void *v) {
    SettingsDlg *d = (SettingsDlg *)v;
    int val = (int)d->sl_rev_room->value();
    snprintf(d->buf_rev_room, sizeof(d->buf_rev_room), "Reverb Room Size: %d%%", val);
    d->lbl_rev_room->label(d->buf_rev_room);
    d->lbl_rev_room->redraw();
    if (d->sl_rev_lvl) {
        synth_set_reverb(d->u->synth, (int)d->sl_rev_lvl->value(), val);
    }
}

static void on_cho_lvl_slide(Fl_Widget *, void *v) {
    SettingsDlg *d = (SettingsDlg *)v;
    int val = (int)d->sl_cho_lvl->value();
    snprintf(d->buf_cho_lvl, sizeof(d->buf_cho_lvl), "Chorus Level: %d%%", val);
    d->lbl_cho_lvl->label(d->buf_cho_lvl);
    d->lbl_cho_lvl->redraw();
    synth_set_chorus(d->u->synth, val);
}

static int copy_file_to_local(const char *src_path, const char *dst_name) {
    FILE *in = fopen(src_path, "rb");
    if (!in) return 0;
    FILE *out = fopen(dst_name, "wb");
    if (!out) { fclose(in); return 0; }
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            fclose(in);
            fclose(out);
            return 0;
        }
    }
    fclose(in);
    fclose(out);
    return 1;
}

static void on_pick_ctrl_cfg(Fl_Widget *, void *) {
    Fl_Native_File_Chooser fc;
    fc.title("Load ctrl.cfg");
    fc.type(Fl_Native_File_Chooser::BROWSE_FILE);
    fc.filter("Config Files\t*.{cfg,CFG,txt,TXT}");
    if (fc.show() == 0 && fc.filename()) {
        if (copy_file_to_local(fc.filename(), "ctrl.cfg")) {
            fl_message("Saved ctrl.cfg. Please restart the app to apply.");
        } else {
            fl_alert("Unable to read or save ctrl.cfg.");
        }
    }
}

static void on_pick_init_hex(Fl_Widget *, void *) {
    Fl_Native_File_Chooser fc;
    fc.title("Load sra_init.hex");
    fc.type(Fl_Native_File_Chooser::BROWSE_FILE);
    fc.filter("Hex Files\t*.{hex,HEX,txt,TXT}");
    if (fc.show() == 0 && fc.filename()) {
        if (copy_file_to_local(fc.filename(), "sra_init.hex")) {
            fl_message("Saved sra_init.hex. Please restart the app to apply.");
        } else {
            fl_alert("Unable to read or save sra_init.hex.");
        }
    }
}

static void on_load_default_style(Fl_Widget *, void *v) {
    SettingsDlg *d = (SettingsDlg *)v;
    if (engine_load_default_style(d->u->eng)) {
        snprintf(d->u->cfg->style_path, sizeof(d->u->cfg->style_path), "style0.mid");
        config_save_ini(d->u->ini_path, d->u->midi, d->u->cfg);
    } else {
        fl_alert("Failed to load default style (style0.mid).");
    }
}

static void on_load_default_sf(Fl_Widget *, void *v) {
    SettingsDlg *d = (SettingsDlg *)v;
    UiCtx *u = d->u;
    FILE *fp = fopen("default.sf3", "rb");
    if (fp) {
        fclose(fp);
        start_sf_load_async(u, "default.sf3");
        return;
    }
    fp = fopen("default.sf2", "rb");
    if (fp) {
        fclose(fp);
        start_sf_load_async(u, "default.sf2");
        return;
    }
    fl_alert("Failed to load default.sf3 (not found).");
}

static void on_settings_close(Fl_Widget *, void *v) {
    ((SettingsDlg *)v)->dlg->hide();
}

static void on_open_settings(Fl_Widget *, void *v) {
    UiCtx *u = (UiCtx *)v;
    SettingsDlg d{};
    d.u = u;

    /* Probe into a temporary struct so we don't zero out live MIDI handles */
    MidiDevice probed{};
    midi_device_probe(&probed);
    probed.in_index   = -1;
    probed.ctrl_index = -1;
    probed.out_index  = -1;
    if (u->midi->in_index >= 0 && u->midi->in_index < u->midi->in_count) {
        for (int i = 0; i < probed.in_count; i++) {
            if (strcmp(probed.in_ports[i].name, u->midi->in_ports[u->midi->in_index].name) == 0) {
                probed.in_index = i; break;
            }
        }
    }
    if (u->midi->ctrl_index >= 0 && u->midi->ctrl_index < u->midi->in_count) {
        for (int i = 0; i < probed.in_count; i++) {
            if (strcmp(probed.in_ports[i].name, u->midi->in_ports[u->midi->ctrl_index].name) == 0) {
                probed.ctrl_index = i; break;
            }
        }
    }
    if (u->midi->out_index >= 0 && u->midi->out_index < u->midi->out_count) {
        for (int i = 0; i < probed.out_count; i++) {
            if (strcmp(probed.out_ports[i].name, u->midi->out_ports[u->midi->out_index].name) == 0) {
                probed.out_index = i; break;
            }
        }
    }

    d.dlg = new Fl_Double_Window(420, 736, "Settings");
    d.dlg->color(COL_BG);
    d.dlg->set_modal();

    auto make_lbl = [](int x, int y, int w, const char *txt) {
        Fl_Box *b = new Fl_Box(x, y, w, 22, txt);
        b->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        b->labelcolor(COL_TEXT_MAIN);
        b->labelsize(12);
        return b;
    };

    int y = 14;
    /* 1. Melody Channel (KeyCH) */
    make_lbl(16, y, 180, "Melody Channel (KeyCH)");
    d.ch_melody = new Fl_Choice(210, y, 194, 24);
    d.ch_melody->add("Ch 1|Ch 4");
    d.ch_melody->value(u->cfg->melody_channel == 3 ? 1 : 0);

    /* 2. Control Offset */
    y += 34;
    make_lbl(16, y, 180, "Control Offset");
    d.ch_offset = new Fl_Choice(210, y, 194, 24);
    d.ch_offset->add("-2|-1|0|+1|+2");
    d.ch_offset->value(u->cfg->ctrl_offset + 2);

    /* 3. Keyboard Split Point */
    y += 34;
    d.lbl_split = make_lbl(16, y, 388, "");
    y += 22;
    d.sl_split = new Fl_Hor_Slider(16, y, 388, 20);
    d.sl_split->range(48, 72);
    d.sl_split->step(1);
    d.sl_split->value(u->cfg->split_point);
    d.sl_split->callback(on_split_slide, &d);
    on_split_slide(NULL, &d);

    /* 4. On Bass (Slash Chords) */
    y += 28;
    d.chk_on_bass = new Fl_Check_Button(16, y, 388, 24, "On Bass (Slash Chords)");
    d.chk_on_bass->labelcolor(COL_TEXT_MAIN);
    d.chk_on_bass->labelsize(12);
    SraStatus st_now{};
    engine_get_status(u->eng, &st_now);
    d.chk_on_bass->value(st_now.on_bass);

    /* 5. MIDI In Device */
    y += 34;
    make_lbl(16, y, 180, "MIDI In Device");
    d.ch_in = new Fl_Choice(210, y, 194, 24);
    d.ch_in->add("None");
    for (int i = 0; i < probed.in_count; i++) d.ch_in->add(probed.in_ports[i].name);
    d.ch_in->value(probed.in_index + 1);

    /* 6. MIDI CTRL Device */
    y += 34;
    make_lbl(16, y, 180, "MIDI CTRL Device");
    d.ch_ctrl = new Fl_Choice(210, y, 194, 24);
    d.ch_ctrl->add("None (Disabled)");
    for (int i = 0; i < probed.in_count; i++) d.ch_ctrl->add(probed.in_ports[i].name);
    d.ch_ctrl->value(probed.ctrl_index + 1);

    /* 7. MIDI Output Device */
    y += 34;
    make_lbl(16, y, 180, "MIDI Output Device");
    d.ch_out = new Fl_Choice(210, y, 194, 24);
    d.ch_out->add("None (Disabled)");
    for (int i = 0; i < probed.out_count; i++) d.ch_out->add(probed.out_ports[i].name);
    d.ch_out->value(probed.out_index + 1);

    /* 8. Reverb Level */
    y += 34;
    d.lbl_rev_lvl = make_lbl(16, y, 388, "");
    y += 22;
    d.sl_rev_lvl = new Fl_Hor_Slider(16, y, 388, 20);
    d.sl_rev_lvl->range(0, 100);
    d.sl_rev_lvl->step(1);
    d.sl_rev_lvl->value(u->cfg->reverb_level);
    d.sl_rev_lvl->callback(on_rev_lvl_slide, &d);
    on_rev_lvl_slide(NULL, &d);

    /* 9. Reverb Room Size */
    y += 28;
    d.lbl_rev_room = make_lbl(16, y, 388, "");
    y += 22;
    d.sl_rev_room = new Fl_Hor_Slider(16, y, 388, 20);
    d.sl_rev_room->range(0, 100);
    d.sl_rev_room->step(1);
    d.sl_rev_room->value(u->cfg->reverb_room);
    d.sl_rev_room->callback(on_rev_room_slide, &d);
    on_rev_room_slide(NULL, &d);

    /* 10. Chorus Level */
    y += 28;
    d.lbl_cho_lvl = make_lbl(16, y, 388, "");
    y += 22;
    d.sl_cho_lvl = new Fl_Hor_Slider(16, y, 388, 20);
    d.sl_cho_lvl->range(0, 100);
    d.sl_cho_lvl->step(1);
    d.sl_cho_lvl->value(u->cfg->chorus_level);
    d.sl_cho_lvl->callback(on_cho_lvl_slide, &d);
    on_cho_lvl_slide(NULL, &d);

    /* Desktop Audio Driver & WASAPI Exclusive */
    y += 32;
    make_lbl(16, y, 180, "Audio Driver");
    d.ch_driver = new Fl_Choice(210, y, 194, 24);
#ifdef _WIN32
    const char *drivers[] = { "wasapi", "dsound", "none" };
    d.ch_driver->add("wasapi|dsound|none");
#else
    const char *drivers[] = { "alsa", "pulseaudio", "pipewire", "none" };
    d.ch_driver->add("alsa|pulseaudio|pipewire|none");
#endif
    int drv_idx = 0;
    for (int i = 0; i < (int)(sizeof(drivers) / sizeof(drivers[0])); i++) {
        if (strcmp(u->cfg->audio_driver, drivers[i]) == 0) { drv_idx = i; break; }
    }
    d.ch_driver->value(drv_idx);
    d.ch_driver->callback(on_driver_changed, &d);

    y += 34;
    make_lbl(16, y, 180, "Audio Device");
    d.ch_audio_dev = new Fl_Choice(210, y, 194, 24);
    populate_audio_devices(&d, u->cfg->audio_driver, u->cfg->audio_device);

    y += 34;
    make_lbl(16, y, 130, "Buffer Size / Periods");
    d.ch_buf_size = new Fl_Choice(210, y, 108, 24);
    d.ch_buf_size->add("64|128|256|512|1024");
    const int ps_vals[] = { 64, 128, 256, 512, 1024 };
    int ps_idx = 1;
    for (int i = 0; i < 5; i++) {
        if (u->cfg->audio_period_size == ps_vals[i]) { ps_idx = i; break; }
    }
    d.ch_buf_size->value(ps_idx);

    d.ch_buf_periods = new Fl_Choice(324, y, 80, 24);
    d.ch_buf_periods->add("2|3|4");
    int pr_idx = (u->cfg->audio_periods >= 2 && u->cfg->audio_periods <= 4)
                 ? (u->cfg->audio_periods - 2) : 0;
    d.ch_buf_periods->value(pr_idx);

    y += 28;
    d.chk_excl = new Fl_Check_Button(16, y, 388, 24, "WASAPI Exclusive (Windows low-latency)");
    d.chk_excl->labelcolor(COL_TEXT_MAIN);
    d.chk_excl->labelsize(12);
    d.chk_excl->value(u->cfg->wasapi_exclusive);
#ifndef _WIN32
    d.chk_excl->deactivate();
#endif

    /* Action buttons matching Android / Web settings */
    y += 34;
    Fl_Button *btn_ctrl_cfg = make_btn("Load ctrl.cfg", COL_BTN_TR);
    btn_ctrl_cfg->resize(16, y, 388, 30);
    btn_ctrl_cfg->callback(on_pick_ctrl_cfg, &d);

    y += 36;
    Fl_Button *btn_init_hex = make_btn("Load sra_init.hex", COL_BTN_TR);
    btn_init_hex->resize(16, y, 388, 30);
    btn_init_hex->callback(on_pick_init_hex, &d);

    y += 36;
    Fl_Button *btn_def_style = make_btn("Load Default Style (style0.mid)", COL_BTN_TOP);
    btn_def_style->resize(16, y, 388, 30);
    btn_def_style->callback(on_load_default_style, &d);

    y += 36;
    Fl_Button *btn_def_sf = make_btn("Load Default SoundFont (SF3)", COL_BTN_TOP);
    btn_def_sf->resize(16, y, 388, 30);
    btn_def_sf->callback(on_load_default_sf, &d);

    y += 40;
    Fl_Button *btn_close = make_btn("Close", COL_BTN_MAIN);
    btn_close->resize(304, y, 100, 32);
    btn_close->callback(on_settings_close, &d);

    d.dlg->end();
    d.dlg->show();
    while (d.dlg->shown()) Fl::wait();

    /* Apply & save on close (matching sra_web behavior) */
    {
        int prev_excl = u->cfg->wasapi_exclusive;
        int prev_ps   = u->cfg->audio_period_size;
        int prev_pr   = u->cfg->audio_periods;
        char prev_drv[32], prev_dev[128];
        snprintf(prev_drv, sizeof(prev_drv), "%s", u->cfg->audio_driver);
        snprintf(prev_dev, sizeof(prev_dev), "%s", u->cfg->audio_device);

        u->cfg->melody_channel   = (d.ch_melody->value() == 1) ? 3 : 0;
        u->cfg->ctrl_offset      = d.ch_offset->value() - 2;
        u->cfg->split_point      = (int)d.sl_split->value();
        u->cfg->on_bass          = d.chk_on_bass->value() ? 1 : 0;
        u->midi->in_count   = probed.in_count;
        u->midi->out_count  = probed.out_count;
        memcpy(u->midi->in_ports,  probed.in_ports,  sizeof(probed.in_ports));
        memcpy(u->midi->out_ports, probed.out_ports, sizeof(probed.out_ports));
        u->midi->in_index        = d.ch_in->value() - 1;
        u->midi->ctrl_index      = d.ch_ctrl->value() - 1;
        u->midi->out_index       = d.ch_out->value() - 1;
        u->cfg->reverb_level     = (int)d.sl_rev_lvl->value();
        u->cfg->reverb_room      = (int)d.sl_rev_room->value();
        u->cfg->chorus_level     = (int)d.sl_cho_lvl->value();
        u->cfg->wasapi_exclusive = d.chk_excl->value() ? 1 : 0;
        u->cfg->audio_period_size = ps_vals[d.ch_buf_size->value()];
        u->cfg->audio_periods     = d.ch_buf_periods->value() + 2;
        snprintf(u->cfg->audio_driver, sizeof(u->cfg->audio_driver), "%s",
                 drivers[d.ch_driver->value()]);
        if (d.ch_audio_dev->value() >= 0 && d.ch_audio_dev->value() < d.dev_count) {
            snprintf(u->cfg->audio_device, sizeof(u->cfg->audio_device), "%s",
                     d.dev_names[d.ch_audio_dev->value()]);
        }

        engine_set_channel(u->eng, u->cfg->melody_channel, u->cfg->ctrl_offset);
        engine_set_split_point(u->eng, u->cfg->split_point);

        SraStatus st_after{};
        engine_get_status(u->eng, &st_after);
        if (st_after.on_bass != u->cfg->on_bass) {
            engine_command(u->eng, SRA_CMD_TOGGLE_ON_BASS);
        }

        engine_reopen_midi(u->eng);

        if (strcmp(prev_drv, u->cfg->audio_driver) != 0 ||
            strcmp(prev_dev, u->cfg->audio_device) != 0 ||
            prev_ps != u->cfg->audio_period_size ||
            prev_pr != u->cfg->audio_periods ||
            prev_excl != u->cfg->wasapi_exclusive) {
            char prev_style[512];
            snprintf(prev_style, sizeof(prev_style), "%s", u->eng->style_path);

            engine_destroy(u->eng);
            synth_destroy(u->synth);
            synth_init(u->synth, u->cfg->audio_driver, u->cfg->audio_device,
                       u->cfg->audio_period_size, u->cfg->audio_periods,
                       u->cfg->wasapi_exclusive);
            synth_set_reverb(u->synth, u->cfg->reverb_level, u->cfg->reverb_room);
            synth_set_chorus(u->synth, u->cfg->chorus_level);

            engine_init(u->eng, u->midi, u->synth);
            engine_start(u->eng, u->cfg->melody_channel, u->cfg->ctrl_offset,
                         u->cfg->split_point);
            SraStatus st_re{};
            engine_get_status(u->eng, &st_re);
            if (st_re.on_bass != u->cfg->on_bass) {
                engine_command(u->eng, SRA_CMD_TOGGLE_ON_BASS);
            }
            if (strcmp(prev_style, "style0.mid") == 0) {
                engine_load_default_style(u->eng);
            } else if (prev_style[0]) {
                engine_load_style_file(u->eng, prev_style);
            }
            if (u->cfg->soundfont_path[0]) {
                u->last_sfont_id = -1;
                synth_load_sf_async(u->synth, u->cfg->soundfont_path);
            }
        } else {
            synth_set_reverb(u->synth, u->cfg->reverb_level, u->cfg->reverb_room);
            synth_set_chorus(u->synth, u->cfg->chorus_level);
        }

        config_save_ini(u->ini_path, u->midi, u->cfg);
    }

    delete d.dlg;
}

/* ------------------------------------------------------------------ */
/* Command & Chord Pad callbacks                                        */
/* ------------------------------------------------------------------ */

struct CmdArg {
    UiCtx     *u;
    SraCommand cmd;
};

static void on_cmd_btn(Fl_Widget *, void *v) {
    CmdArg *ca = (CmdArg *)v;
    engine_command(ca->u->eng, ca->cmd);
}

static void edit_custom_pad(UiCtx *u, int idx);

static int build_chord_notes(const UiCtx *u, const ChordPadSpec *p, int out_notes[6]) {
    const ChordTypeEntry *ct = &kChordTypes[0];
    int n_types = (int)(sizeof(kChordTypes) / sizeof(kChordTypes[0]));
    for (int i = 0; i < n_types; i++) {
        if (kChordTypes[i].id == p->type) { ct = &kChordTypes[i]; break; }
    }

    int trans_root = (((p->root + u->chord_offset) % 12) + 12) % 12;
    int max_iv = 0;
    for (int i = 0; i < ct->n_notes; i++) {
        if (ct->intervals[i] > max_iv) max_iv = ct->intervals[i];
    }

    int root_note = 36 + trans_root;
    int split = u->cfg->split_point;
    while (root_note + max_iv >= split && root_note - 12 >= 24) {
        root_note -= 12;
    }

    int count = 0;
    if (p->bass >= 0 && p->bass != p->root) {
        int trans_bass = (((p->bass + u->chord_offset) % 12) + 12) % 12;
        int diff = (trans_root - trans_bass + 12) % 12;
        out_notes[count++] = root_note - diff;
    }
    for (int i = 0; i < ct->n_notes; i++) {
        out_notes[count++] = root_note + ct->intervals[i];
    }
    return count;
}

class PadButton : public Fl_Button {
public:
    UiCtx *u;
    int    idx;
    int    is_custom;
    int    active_notes[6];
    int    active_count;

    PadButton(UiCtx *ctx, int i, int custom, Fl_Color bg)
        : Fl_Button(0, 0, 10, 10, ""), u(ctx), idx(i), is_custom(custom), active_count(0) {
        box(FL_FLAT_BOX);
        down_box(FL_FLAT_BOX);
        color(bg);
        selection_color(fl_lighter(bg));
        labelcolor(FL_WHITE);
        labelsize(14);
        labelfont(FL_BOLD);
        clear_visible_focus();
    }

    int handle(int ev) override {
        if (ev == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE) {
            if (is_custom && u->custom_edit_mode) {
                return Fl_Button::handle(ev);
            }
            press_pad();
            return 1;
        }
        if (ev == FL_RELEASE && Fl::event_button() == FL_LEFT_MOUSE) {
            if (is_custom && u->custom_edit_mode) {
                int r = Fl_Button::handle(ev);
                edit_custom_pad(u, idx);
                return r;
            }
            release_pad();
            return 1;
        }
        return Fl_Button::handle(ev);
    }

    void press_pad() {
        if (active_count > 0) return; /* already held */
        const ChordPadSpec *p = is_custom ? &u->custom_pads[idx] : &kFixedPads[idx];
        if (!p->active) {
            value(1);
            redraw();
            return;
        }
        active_count = build_chord_notes(u, p, active_notes);
        for (int i = 0; i < active_count; i++) {
            engine_midi_in(u->eng, 0x90, (SRABYTE)active_notes[i], 100);
        }
        value(1);
        redraw();
    }

    void release_pad() {
        for (int i = 0; i < active_count; i++) {
            engine_midi_in(u->eng, 0x80, (SRABYTE)active_notes[i], 0);
        }
        active_count = 0;
        value(0);
        redraw();
    }
};

static void on_chord_flat(Fl_Widget *, void *v) {
    UiCtx *u = (UiCtx *)v;
    if (u->chord_offset > -5) {
        u->chord_offset--;
        u->cfg->chord_offset = u->chord_offset;
        config_save_ini(u->ini_path, u->midi, u->cfg);
        refresh_chord_pads(u);
    }
}

static void on_chord_natural(Fl_Widget *, void *v) {
    UiCtx *u = (UiCtx *)v;
    u->chord_offset = 0;
    u->cfg->chord_offset = 0;
    config_save_ini(u->ini_path, u->midi, u->cfg);
    refresh_chord_pads(u);
}

static void on_chord_sharp(Fl_Widget *, void *v) {
    UiCtx *u = (UiCtx *)v;
    if (u->chord_offset < 5) {
        u->chord_offset++;
        u->cfg->chord_offset = u->chord_offset;
        config_save_ini(u->ini_path, u->midi, u->cfg);
        refresh_chord_pads(u);
    }
}

static void on_nns_toggle(Fl_Widget *, void *v) {
    UiCtx *u = (UiCtx *)v;
    u->nns_mode = !u->nns_mode;
    u->cfg->nns_mode = u->nns_mode;
    config_save_ini(u->ini_path, u->midi, u->cfg);
    refresh_chord_pads(u);
}

static void on_custom_chord_toggle(Fl_Widget *, void *v) {
    UiCtx *u = (UiCtx *)v;
    u->custom_edit_mode = !u->custom_edit_mode;
    refresh_chord_pads(u);
}

/* ------------------------------------------------------------------ */
/* Periodic UI status refresh (30 Hz)                                   */
/* ------------------------------------------------------------------ */

static void refresh_timer_cb(void *v) {
    UiCtx *u = (UiCtx *)v;
    SraStatus st{};
    engine_get_status(u->eng, &st);

    if (st.should_quit) {
        u->win->hide();
        return;
    }

    char stxt[300];
    if (st.style_loaded) {
        const char *sname = (strncmp(st.style_name, "<mem.", 5) == 0 && u->eng->style_filename[0])
                            ? u->eng->style_filename
                            : st.style_name;
        snprintf(stxt, sizeof(stxt), "Style: %s", sname);
    } else {
        snprintf(stxt, sizeof(stxt), "Style: (None)");
    }
    if (strcmp(u->buf_style, stxt) != 0) {
        snprintf(u->buf_style, sizeof(u->buf_style), "%s", stxt);
        u->lbl_style->label(u->buf_style);
        u->lbl_style->redraw();
    }

    char tsig[64];
    snprintf(tsig, sizeof(tsig), "%d BPM  %d/%d",
             st.tempo > 0 ? st.tempo : 120,
             st.beats_per_bar > 0 ? st.beats_per_bar : 4,
             st.note_value > 0 ? st.note_value : 4);
    if (strcmp(u->buf_tempo_sig, tsig) != 0) {
        snprintf(u->buf_tempo_sig, sizeof(u->buf_tempo_sig), "%s", tsig);
        u->lbl_tempo_sig->label(u->buf_tempo_sig);
        u->lbl_tempo_sig->redraw();
    }

    const char *ch = (st.chord_name[0]) ? st.chord_name : "---";
    if (strcmp(u->buf_chord, ch) != 0) {
        snprintf(u->buf_chord, sizeof(u->buf_chord), "%s", ch);
        u->lbl_chord->label(u->buf_chord);
        u->lbl_chord->redraw();
    }

    char bstr[80];
    if (!st.playing) {
        snprintf(bstr, sizeof(bstr), st.sync_start ? "[SYNC]" : "[STOP]");
    } else {
        const char *slot_lbl = (st.active_slot >= 0 && st.active_slot < 18)
                               ? kSlotNames[st.active_slot] : "Bar";
        char esc_beat[40];
        size_t j = 0;
        for (size_t i = 0; st.beat_str[i] && j + 2 < sizeof(esc_beat); i++) {
            if (st.beat_str[i] == '@') esc_beat[j++] = '@';
            esc_beat[j++] = st.beat_str[i];
        }
        esc_beat[j] = '\0';
        snprintf(bstr, sizeof(bstr), "%s %d/%d  %s",
                 slot_lbl, st.current_bar, st.total_bars, esc_beat);
    }
    if (strcmp(u->buf_beat, bstr) != 0) {
        snprintf(u->buf_beat, sizeof(bstr), "%s", bstr);
        u->lbl_beat->label(u->buf_beat);
        u->lbl_beat->redraw();
    }

    if (!u->synth->sf_loading && u->waiting_sf_save) {
        u->waiting_sf_save = 0;
        if (u->synth->sf_load_failed) {
            fl_alert("Failed to load SoundFont:\n%s", u->pending_sf_save);
        } else {
            snprintf(u->cfg->soundfont_path, sizeof(u->cfg->soundfont_path),
                     "%s", u->pending_sf_save);
            config_save_ini(u->ini_path, u->midi, u->cfg);
        }
    }

    if (!u->synth->sf_loading && u->synth->sfont_id >= 0 &&
        u->synth->sfont_id != u->last_sfont_id) {
        u->last_sfont_id = u->synth->sfont_id;
        if (!st.playing) {
            engine_command(u->eng, SRA_CMD_RESET);
        }
    }

    char sf_txt[300];
    if (u->synth->sf_loading) {
        snprintf(sf_txt, sizeof(sf_txt), "SF2: Loading...");
    } else if (u->synth->sfont_id >= 0) {
        snprintf(sf_txt, sizeof(sf_txt), "SF2: %s", u->synth->sf_name);
    } else {
        snprintf(sf_txt, sizeof(sf_txt), "SF2: None");
    }
    if (strcmp(u->buf_sf, sf_txt) != 0) {
        snprintf(u->buf_sf, sizeof(u->buf_sf), "%s", sf_txt);
        u->lbl_sf->label(u->buf_sf);
        u->lbl_sf->redraw();
    }

    char midi_txt[256];
    int has_midi = (u->midi->h_in != NULL || u->midi->h_out != NULL);
    snprintf(midi_txt, sizeof(midi_txt),
             has_midi ? "MIDI: Connected" : "MIDI: Disconnected");
    if (strcmp(u->buf_midi, midi_txt) != 0) {
        snprintf(u->buf_midi, sizeof(u->buf_midi), "%s", midi_txt);
        u->lbl_midi->label(u->buf_midi);
        u->lbl_midi->redraw();
    }

    char extra_txt[80];
    snprintf(extra_txt, sizeof(extra_txt),
             "Clk:%d  FillSW:%d  OnBass:%d  Mode:%d  Trp:%+d  Oct:%d|%d",
             st.midi_clock,
             st.fill_switch,
             st.on_bass,
             st.chord_mode,
             st.transpose,
             st.lower_octave_offset / 12,
             st.octave_offset / 12);
    if (strcmp(u->buf_extra, extra_txt) != 0) {
        snprintf(u->buf_extra, sizeof(u->buf_extra), "%s", extra_txt);
        u->lbl_extra->label(u->buf_extra);
        u->lbl_extra->redraw();
    }

    /* Transport highlights */
    style_btn_state(u->btn_start,
                    st.playing ? COL_BTN_STOP : COL_BTN_START, FL_WHITE);
    if (strcmp(u->btn_start->label(), st.playing ? "STOP" : "START") != 0) {
        u->btn_start->label(st.playing ? "STOP" : "START");
        u->btn_start->redraw();
    }
    style_btn_state(u->btn_sync,
                    st.sync_start ? COL_BTN_PENDING : COL_BTN_TR, FL_WHITE);
    style_btn_state(u->btn_fade,
                    st.fadeout ? COL_BTN_PENDING : COL_BTN_TR, FL_WHITE);

    /* Intro / Ending, Main, Fill + Break: keep exact Android XML colors */
    for (int i = 0; i < 4; i++) {
        style_btn_state(u->btn_ie[i],   COL_BTN_IE,   FL_WHITE);
        style_btn_state(u->btn_main[i], COL_BTN_MAIN, FL_WHITE);
        style_btn_state(u->btn_fill[i], COL_BTN_FILL, FL_WHITE);
    }
    style_btn_state(u->btn_break, COL_BTN_BREAK, FL_WHITE);

    /* Part toggles: DRUM, BASS, ACC, MBASS (#2E7D32 on, #37474F off) */
    style_btn_state(u->btn_drum,  st.part_drum     ? COL_BTN_PART_ON : COL_BTN_TR, FL_WHITE);
    style_btn_state(u->btn_bass,  st.part_acc_bass ? COL_BTN_PART_ON : COL_BTN_TR, FL_WHITE);
    style_btn_state(u->btn_acc,   st.part_acc      ? COL_BTN_PART_ON : COL_BTN_TR, FL_WHITE);
    style_btn_state(u->btn_mbass, st.part_mbass    ? COL_BTN_PART_ON : COL_BTN_TR, FL_WHITE);

    Fl::repeat_timeout(1.0 / 30.0, refresh_timer_cb, u);
}

static int hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static void decode_dnd_path(const char *raw, char *out, size_t out_sz) {
    if (!raw || !out_sz) { if (out_sz) out[0] = '\0'; return; }
    int is_uri = (strncmp(raw, "file://", 7) == 0);
    const char *p = is_uri ? (raw + 7) : raw;
    if (is_uri && strncmp(p, "localhost/", 10) == 0) {
        p += 9; /* keep leading '/' */
    }
#ifdef _WIN32
    if (is_uri && p[0] == '/' && isalpha((unsigned char)p[1]) && p[2] == ':')
        p++;
#endif
    size_t j = 0;
    while (*p && *p != '\r' && *p != '\n' && j + 1 < out_sz) {
        if (is_uri && p[0] == '%') {
            int h1 = hex_val(p[1]), h2 = hex_val(p[2]);
            if (h1 >= 0 && h2 >= 0) {
                out[j++] = (char)((h1 << 4) | h2);
                p += 3;
                continue;
            }
        }
        out[j++] = *p++;
    }
    out[j] = '\0';
}

static int has_ext_ci(const char *path, const char *ext) {
    size_t lp = strlen(path), le = strlen(ext);
    if (lp < le) return 0;
    const char *p = path + (lp - le);
    for (size_t i = 0; i < le; i++) {
        if (tolower((unsigned char)p[i]) != tolower((unsigned char)ext[i]))
            return 0;
    }
    return 1;
}

static void handle_dnd_paste(UiCtx *u) {
    char path[512];
    decode_dnd_path(Fl::event_text(), path, sizeof(path));
    if (!path[0]) return;

    if (has_ext_ci(path, ".stl") || has_ext_ci(path, ".sty") ||
        has_ext_ci(path, ".prs") || has_ext_ci(path, ".mid")) {
        if (engine_load_style_file(u->eng, path)) {
            snprintf(u->cfg->style_path, sizeof(u->cfg->style_path), "%s", path);
            config_save_ini(u->ini_path, u->midi, u->cfg);
        } else {
            fl_alert("Invalid style format (error %d).", u->eng->last_error_code);
        }
    } else if (has_ext_ci(path, ".sf2") || has_ext_ci(path, ".sf3")) {
        start_sf_load_async(u, path);
    }
}

class DndOverlay : public Fl_Box {
public:
    UiCtx *u;
    DndOverlay(int W, int H, UiCtx *ctx)
        : Fl_Box(FL_NO_BOX, 0, 0, W, H, ""), u(ctx) {}

    int handle(int ev) override {
        if (ev == FL_DND_ENTER || ev == FL_DND_DRAG ||
            ev == FL_DND_LEAVE || ev == FL_DND_RELEASE) {
            return 1;
        }
        if (ev == FL_PASTE) {
            handle_dnd_paste(u);
            return 1;
        }
        return 0;
    }
};

struct FixedRowEntry {
    Fl_Flex   *parent;
    Fl_Widget *child;
    int        base_h;
};

class MainWindow : public Fl_Double_Window {
public:
    UiCtx        *u;
    DndOverlay   *dnd_box;
    Fl_Flex      *root_flex;
    Fl_Flex      *card_flex;
    FixedRowEntry fixed_rows[16];
    int           n_fixed_rows;
    Fl_Button    *held_cmd_btn[256];
    int           held_direct_key[256];
    int           ctrl_func_held;

    MainWindow(int W, int H, const char *L, UiCtx *ctx)
        : Fl_Double_Window(W, H, L), u(ctx), dnd_box(NULL), root_flex(NULL),
          card_flex(NULL), n_fixed_rows(0), ctrl_func_held(0) {
        memset(held_cmd_btn, 0, sizeof(held_cmd_btn));
        memset(held_direct_key, 0, sizeof(held_direct_key));
    }

    void add_fixed(Fl_Flex *p, Fl_Widget *c, int h) {
        p->fixed(c, h);
        if (n_fixed_rows < 16) {
            fixed_rows[n_fixed_rows++] = { p, c, h };
        }
    }

    static int normalize_key(int k) {
        if (k >= 'A' && k <= 'Z') return k - 'A' + 'a';
        if (k == '<') return ',';
        if (k == '>') return '.';
        if (k == '+') return '=';
        if (k == '`') return '~';
        return k;
    }

    int handle_shortcut_key(int ev) {
        if (!u || !u->cfg || Fl::modal()) return 0;

        int raw_k = Fl::event_key();
        if (raw_k == FL_Control_L || raw_k == FL_Control_R) {
            if (ev == FL_KEYDOWN && !ctrl_func_held) {
                ctrl_func_held = 1;
                engine_command(u->eng, SRA_CMD_FUNC_MODE_ON);
            } else if (ev == FL_KEYUP && ctrl_func_held) {
                ctrl_func_held = 0;
                engine_command(u->eng, SRA_CMD_FUNC_MODE_OFF);
            }
            return 1;
        }

        if (ev == FL_KEYDOWN && (Fl::event_state() & (FL_CTRL | FL_ALT | FL_META)))
            return 0;

        int k = normalize_key(Fl::event_key());
        if (k == 0) return 0;

        int act = -1;
        for (int i = 0; i < SC_COUNT; i++) {
            if (u->cfg->shortcuts[i] == k) { act = i; break; }
        }
        if (act < 0) return 0;

        int slot = k & 0xFF;

        if (act >= SC_PAD_1 && act <= SC_PAD_12) {
            PadButton *pad = (PadButton *)u->btn_fixed_pad[act - SC_PAD_1];
            if (ev == FL_KEYDOWN) pad->press_pad();
            else if (ev == FL_KEYUP) pad->release_pad();
            return 1;
        }
        if (act >= SC_CPAD_1 && act <= SC_CPAD_12) {
            PadButton *pad = (PadButton *)u->btn_custom_pad[act - SC_CPAD_1];
            if (ev == FL_KEYDOWN) pad->press_pad();
            else if (ev == FL_KEYUP) pad->release_pad();
            return 1;
        }

        Fl_Button *btn = NULL;
        bool allow_repeat = false;
        switch (act) {
        case SC_START:         btn = u->btn_start; break;
        case SC_SYNC:          btn = u->btn_sync; break;
        case SC_FADE:          btn = u->btn_fade; break;
        case SC_BPM_DOWN:      btn = u->btn_bpm_dn; allow_repeat = true; break;
        case SC_BPM_UP:        btn = u->btn_bpm_up; allow_repeat = true; break;
        case SC_RESET:         btn = u->btn_rst; break;
        case SC_IE_A:          btn = u->btn_ie[0]; break;
        case SC_IE_B:          btn = u->btn_ie[1]; break;
        case SC_IE_C:          btn = u->btn_ie[2]; break;
        case SC_IE_D:          btn = u->btn_ie[3]; break;
        case SC_MAIN_A:        btn = u->btn_main[0]; break;
        case SC_MAIN_B:        btn = u->btn_main[1]; break;
        case SC_MAIN_C:        btn = u->btn_main[2]; break;
        case SC_MAIN_D:        btn = u->btn_main[3]; break;
        case SC_FILL_A:        btn = u->btn_fill[0]; break;
        case SC_FILL_B:        btn = u->btn_fill[1]; break;
        case SC_FILL_C:        btn = u->btn_fill[2]; break;
        case SC_FILL_D:        btn = u->btn_fill[3]; break;
        case SC_BREAK:         btn = u->btn_break; break;
        case SC_DRUM:          btn = u->btn_drum; break;
        case SC_BASS:          btn = u->btn_bass; break;
        case SC_ACC:           btn = u->btn_acc; break;
        case SC_MBASS:         btn = u->btn_mbass; break;
        case SC_CHORD_SHARP:   btn = u->btn_chord_sharp; break;
        case SC_CHORD_NATURAL: btn = u->btn_chord_natural; break;
        case SC_CHORD_FLAT:    btn = u->btn_chord_flat; break;
        default: break;
        }

        if (!btn) {
            int direct_cmd = -1;
            switch (act) {
            case SC_TRANSPOSE_UP:       direct_cmd = SRA_CMD_TRANSPOSE_UP; break;
            case SC_TRANSPOSE_DOWN:     direct_cmd = SRA_CMD_TRANSPOSE_DOWN; break;
            case SC_OCTAVE_SHIFT:       direct_cmd = SRA_CMD_OCTAVE_SHIFT; break;
            case SC_LOWER_OCTAVE_SHIFT: direct_cmd = SRA_CMD_LOWER_OCTAVE_SHIFT; break;
            case SC_CHORD_MODE:         direct_cmd = SRA_CMD_CHORD_MODE; break;
            case SC_TOGGLE_FILL_SWITCH: direct_cmd = SRA_CMD_TOGGLE_FILL_SWITCH; break;
            case SC_TOGGLE_ON_BASS:     direct_cmd = SRA_CMD_TOGGLE_ON_BASS; break;
            case SC_TOGGLE_CLOCK:       direct_cmd = SRA_CMD_TOGGLE_CLOCK; break;
            default: break;
            }
            if (direct_cmd < 0) return 0;
            if (ev == FL_KEYDOWN || ev == FL_SHORTCUT) {
                if (!held_direct_key[slot]) {
                    held_direct_key[slot] = 1;
                    engine_command(u->eng, (SraCommand)direct_cmd);
                }
                return 1;
            }
            if (ev == FL_KEYUP) {
                held_direct_key[slot] = 0;
                return 1;
            }
            return 0;
        }

        if (ev == FL_KEYDOWN || ev == FL_SHORTCUT) {
            if (!held_cmd_btn[slot] || allow_repeat) {
                held_cmd_btn[slot] = btn;
                btn->value(1);
                btn->redraw();
                btn->do_callback();
            }
            return 1;
        }
        if (ev == FL_KEYUP) {
            if (held_cmd_btn[slot]) {
                held_cmd_btn[slot]->value(0);
                held_cmd_btn[slot]->redraw();
                held_cmd_btn[slot] = NULL;
            }
            return 1;
        }
        return 0;
    }

    int handle(int ev) override {
        if (ev == FL_UNFOCUS && ctrl_func_held) {
            ctrl_func_held = 0;
            engine_command(u->eng, SRA_CMD_FUNC_MODE_OFF);
        }
        if (ev == FL_KEYDOWN || ev == FL_KEYUP || ev == FL_SHORTCUT) {
            if (handle_shortcut_key(ev)) return 1;
        }
        return Fl_Double_Window::handle(ev);
    }

    void resize(int X, int Y, int W, int H) override {
        Fl_Double_Window::resize(X, Y, W, H);
        if (root_flex) {
            int avail_w = (W > 24) ? (W - 24) : 100;
            int avail_h = (H > 24) ? (H - 24) : 100;
            int cw = avail_w;
            int ch = (int)((double)avail_w * 676.0 / 396.0);
            if (ch > avail_h) {
                ch = avail_h;
                cw = (int)((double)avail_h * 396.0 / 676.0);
            }
            double s = (double)ch / 676.0;
            int g = (int)(4.0 * s + 0.5);
            if (g < 2) g = 2;
            root_flex->gap(g);
            if (card_flex) {
                int mg = (int)(10.0 * s + 0.5);
                if (mg < 4) mg = 4;
                card_flex->margin(mg, mg, mg, mg);
                card_flex->gap(g);
            }
            for (int i = 0; i < n_fixed_rows; i++) {
                int nh = (int)(fixed_rows[i].base_h * s + 0.5);
                if (nh < 12) nh = 12;
                fixed_rows[i].parent->fixed(fixed_rows[i].child, nh);
            }
            int cx = (W - cw) / 2;
            int cy = (H - ch) / 2;
            root_flex->resize(cx, cy, cw, ch);
        }
        if (dnd_box) dnd_box->resize(0, 0, W, H);
    }
};

static void on_copyright_close(Fl_Widget *, void *v) {
    ((Fl_Double_Window *)v)->hide();
}

static void on_open_copyright(Fl_Widget *, void *) {
    Fl_Double_Window *dlg = new Fl_Double_Window(400, 310, "Copyright & Licenses");
    dlg->color(COL_BG);
    dlg->set_modal();

    Fl_Box *box = new Fl_Box(16, 14, 368, 240,
        "SRA Desktop & libsracore by ZZ-Denis @@ NazoMusic\n"
        "Licensed under GNU Affero General Public License v3.0 (AGPL-3.0).\n\n"
        "Open-Source Components:\n"
        "  * FLTK 1.4 -- LGPL-2.0-or-later (with static linking exception)\n"
        "  * FluidSynth -- LGPL-2.1-or-later\n"
        "  * GLib / libsndfile -- LGPL-2.1-or-later\n"
        "  * libogg / libvorbis -- BSD-3-Clause\n\n"
        "Default SoundFont:\n"
        "  GeneralUser GS by S. Christian Collins\n"
        "  (GeneralUser GS License v2.0)");
    box->box(FL_FLAT_BOX);
    box->color(COL_CARD);
    box->align(FL_ALIGN_TOP_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    box->labelcolor(COL_TEXT_MAIN);
    box->labelsize(12);

    Fl_Button *btn_close = make_btn("Close", COL_BTN_MAIN);
    btn_close->resize(284, 264, 100, 32);
    btn_close->callback(on_copyright_close, dlg);

    dlg->end();
    dlg->show();
    while (dlg->shown()) Fl::wait();
    delete dlg;
}

/* ------------------------------------------------------------------ */
/* Main window setup & loop (1:1 sra_android layout)                    */
/* ------------------------------------------------------------------ */

int run_desktop_ui(SraEngine *eng, MidiDevice *midi, SynthEngine *synth,
                   DesktopConfig *cfg, const char *ini_path) {
    UiCtx u{};
    u.eng      = eng;
    u.midi     = midi;
    u.synth    = synth;
    u.cfg      = cfg;
    u.ini_path = ini_path;
    u.last_sfont_id = -1;
    u.chord_offset = cfg->chord_offset;
    u.nns_mode     = cfg->nns_mode;

    int n_types = (int)(sizeof(kChordTypes) / sizeof(kChordTypes[0]));
    for (int i = 0; i < 12; i++) {
        if (cfg->custom_chords[i].active) {
            u.custom_pads[i].active = 1;
            u.custom_pads[i].root   = cfg->custom_chords[i].root;
            u.custom_pads[i].type   = (ChordTypeId)cfg->custom_chords[i].type_id;
            u.custom_pads[i].bass   = cfg->custom_chords[i].bass;
            u.custom_pads[i].suffix = "";
            for (int t = 0; t < n_types; t++) {
                if (kChordTypes[t].id == u.custom_pads[i].type) {
                    u.custom_pads[i].suffix = kChordTypes[t].suffix;
                    break;
                }
            }
        }
    }

    static CmdArg cmd_args[32];
    int cmd_n = 0;
    auto bind_cmd = [&](Fl_Button *b, SraCommand cmd) {
        cmd_args[cmd_n] = { &u, cmd };
        b->callback(on_cmd_btn, &cmd_args[cmd_n++]);
    };

    MainWindow *win = new MainWindow(420, 700, "SRA Arranger", &u);
    win->color(COL_BG);
    win->size_range(340, 500);
    u.win = win;

    Fl_Flex *root = new Fl_Flex(12, 12, 396, 676, Fl_Flex::VERTICAL);
    win->root_flex = root;
    root->gap(4);

    /* 1. File Pickers (Style, SF2, Settings) */
    Fl_Flex *row_top = new Fl_Flex(Fl_Flex::HORIZONTAL);
    row_top->gap(4);
    Fl_Button *btn_load_style = make_btn("Style", COL_BTN_TOP);
    btn_load_style->callback(on_load_style, &u);
    Fl_Button *btn_load_sf = make_btn("SF2", COL_BTN_TOP);
    btn_load_sf->callback(on_load_sf, &u);
    Fl_Button *btn_settings = make_btn("Settings", COL_BTN_TOP);
    btn_settings->callback(on_open_settings, &u);
    row_top->end();
    win->add_fixed(root, row_top, 34);

    /* 2. Status Display Card */
    Fl_Flex *card = new Fl_Flex(Fl_Flex::VERTICAL);
    win->card_flex = card;
    card->box(FL_FLAT_BOX);
    card->color(COL_CARD);
    card->margin(12, 10, 12, 10);
    card->gap(4);

    Fl_Flex *card_r1 = new Fl_Flex(Fl_Flex::HORIZONTAL);
    u.lbl_style = new Fl_Box(0, 0, 10, 10, "Style: (None)");
    u.lbl_style->box(FL_FLAT_BOX);
    u.lbl_style->color(COL_CARD);
    u.lbl_style->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    u.lbl_style->labelcolor(COL_TEXT_CYAN);
    u.lbl_style->labelfont(FL_BOLD);
    u.lbl_style->labelsize(14);
    u.lbl_tempo_sig = new Fl_Box(0, 0, 10, 10, "120 BPM  4/4");
    u.lbl_tempo_sig->box(FL_FLAT_BOX);
    u.lbl_tempo_sig->color(COL_CARD);
    u.lbl_tempo_sig->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);
    u.lbl_tempo_sig->labelcolor(COL_TEXT_MAIN);
    u.lbl_tempo_sig->labelsize(13);
    card_r1->fixed(u.lbl_tempo_sig, 125);
    card_r1->end();
    win->add_fixed(card, card_r1, 20);

    Fl_Flex *card_r2 = new Fl_Flex(Fl_Flex::HORIZONTAL);
    u.lbl_chord = new Fl_Box(0, 0, 10, 10, "---");
    u.lbl_chord->box(FL_FLAT_BOX);
    u.lbl_chord->color(COL_CARD);
    u.lbl_chord->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    u.lbl_chord->labelcolor(COL_TEXT_GOLD);
    u.lbl_chord->labelfont(FL_BOLD);
    u.lbl_chord->labelsize(26);
    u.lbl_beat = new Fl_Box(0, 0, 10, 10, "[STOP]");
    u.lbl_beat->box(FL_FLAT_BOX);
    u.lbl_beat->color(COL_CARD);
    u.lbl_beat->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);
    u.lbl_beat->labelcolor(COL_TEXT_TEAL);
    u.lbl_beat->labelfont(FL_COURIER_BOLD);
    u.lbl_beat->labelsize(15);
    card_r2->fixed(u.lbl_beat, 210);
    card_r2->end();
    win->add_fixed(card, card_r2, 30);

    Fl_Flex *card_r3 = new Fl_Flex(Fl_Flex::HORIZONTAL);
    u.lbl_sf = new Fl_Box(0, 0, 10, 10, "SF2: None");
    u.lbl_sf->box(FL_FLAT_BOX);
    u.lbl_sf->color(COL_CARD);
    u.lbl_sf->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    u.lbl_sf->labelcolor(COL_TEXT_DIM);
    u.lbl_sf->labelsize(11);
    u.lbl_midi = new Fl_Box(0, 0, 10, 10, "MIDI: Disconnected");
    u.lbl_midi->box(FL_FLAT_BOX);
    u.lbl_midi->color(COL_CARD);
    u.lbl_midi->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);
    u.lbl_midi->labelcolor(COL_TEXT_DIM);
    u.lbl_midi->labelsize(11);
    card_r3->fixed(u.lbl_midi, 145);
    card_r3->end();
    win->add_fixed(card, card_r3, 16);

    card->end();
    win->add_fixed(root, card, 90);

    /* 3. Transport & Tempo (START, SYNC, FADE, BPM-, BPM+, RST) */
    Fl_Flex *row_tr = new Fl_Flex(Fl_Flex::HORIZONTAL);
    row_tr->gap(4);
    u.btn_start = make_btn("START", COL_BTN_START);
    bind_cmd(u.btn_start, SRA_CMD_START);
    u.btn_sync = make_btn("SYNC", COL_BTN_TR);
    bind_cmd(u.btn_sync, SRA_CMD_SYNC_START);
    u.btn_fade = make_btn("FADE", COL_BTN_TR);
    bind_cmd(u.btn_fade, SRA_CMD_FADEOUT);
    u.btn_bpm_dn = make_btn("BPM-", COL_BTN_TR, FL_WHITE, 12, true);
    bind_cmd(u.btn_bpm_dn, SRA_CMD_TEMPO_DOWN);
    u.btn_bpm_up = make_btn("BPM+", COL_BTN_TR, FL_WHITE, 12, true);
    bind_cmd(u.btn_bpm_up, SRA_CMD_TEMPO_UP);
    u.btn_rst = make_btn("RST", COL_BTN_RST);
    bind_cmd(u.btn_rst, SRA_CMD_RESET);
    row_tr->end();
    win->add_fixed(root, row_tr, 34);

    /* 4. Intro / Ending (I/E A..D) */
    Fl_Flex *row_ie = new Fl_Flex(Fl_Flex::HORIZONTAL);
    row_ie->gap(4);
    const char *ie_lbl[4] = { "I/E A", "I/E B", "I/E C", "I/E D" };
    const SraCommand ie_cmd[4] = {
        SRA_CMD_INTRO_ENDING_A, SRA_CMD_INTRO_ENDING_B,
        SRA_CMD_INTRO_ENDING_C, SRA_CMD_INTRO_ENDING_D
    };
    for (int i = 0; i < 4; i++) {
        u.btn_ie[i] = make_btn(ie_lbl[i], COL_BTN_IE);
        bind_cmd(u.btn_ie[i], ie_cmd[i]);
    }
    row_ie->end();
    win->add_fixed(root, row_ie, 34);

    /* 5. Main A-D */
    Fl_Flex *row_main = new Fl_Flex(Fl_Flex::HORIZONTAL);
    row_main->gap(4);
    const char *main_lbl[4] = { "MAIN A", "MAIN B", "MAIN C", "MAIN D" };
    const SraCommand main_cmd[4] = {
        SRA_CMD_MAIN_A, SRA_CMD_MAIN_B, SRA_CMD_MAIN_C, SRA_CMD_MAIN_D
    };
    for (int i = 0; i < 4; i++) {
        u.btn_main[i] = make_btn(main_lbl[i], COL_BTN_MAIN);
        bind_cmd(u.btn_main[i], main_cmd[i]);
    }
    row_main->end();
    win->add_fixed(root, row_main, 34);

    /* 6. Fill A-D + Break */
    Fl_Flex *row_fill = new Fl_Flex(Fl_Flex::HORIZONTAL);
    row_fill->gap(4);
    const char *fill_lbl[4] = { "FILL A", "FILL B", "FILL C", "FILL D" };
    const SraCommand fill_cmd[4] = {
        SRA_CMD_FILL_A, SRA_CMD_FILL_B, SRA_CMD_FILL_C, SRA_CMD_FILL_D
    };
    for (int i = 0; i < 4; i++) {
        u.btn_fill[i] = make_btn(fill_lbl[i], COL_BTN_FILL);
        bind_cmd(u.btn_fill[i], fill_cmd[i]);
    }
    u.btn_break = make_btn("BREAK", COL_BTN_BREAK);
    bind_cmd(u.btn_break, SRA_CMD_BREAK);
    row_fill->end();
    win->add_fixed(root, row_fill, 34);

    /* 7. Part Toggles (DRUM, BASS, ACC, MBASS) */
    Fl_Flex *row_part = new Fl_Flex(Fl_Flex::HORIZONTAL);
    row_part->gap(4);
    u.btn_drum  = make_btn("DRUM",  COL_BTN_PART_ON); bind_cmd(u.btn_drum,  SRA_CMD_TOGGLE_DRUM);
    u.btn_bass  = make_btn("BASS",  COL_BTN_PART_ON); bind_cmd(u.btn_bass,  SRA_CMD_TOGGLE_ACCBASS);
    u.btn_acc   = make_btn("ACC",   COL_BTN_PART_ON); bind_cmd(u.btn_acc,   SRA_CMD_TOGGLE_ACC);
    u.btn_mbass = make_btn("MBASS", COL_BTN_PART_ON); bind_cmd(u.btn_mbass, SRA_CMD_TOGGLE_MBASS);
    row_part->end();
    win->add_fixed(root, row_part, 34);

    /* 8. Touch Chord Transpose Controls (Flat, Natural, Sharp) */
    Fl_Flex *row_trp = new Fl_Flex(Fl_Flex::HORIZONTAL);
    row_trp->gap(4);
    u.btn_chord_flat    = make_btn("Flat (-1)",    COL_BTN_TR);
    u.btn_chord_natural = make_btn("Natural (0)",  COL_BTN_NAT);
    u.btn_chord_sharp   = make_btn("Sharp (+1)",   COL_BTN_TR);
    u.btn_chord_flat->callback(on_chord_flat, &u);
    u.btn_chord_natural->callback(on_chord_natural, &u);
    u.btn_chord_sharp->callback(on_chord_sharp, &u);
    row_trp->end();
    win->add_fixed(root, row_trp, 32);

    /* 9. Fixed 12 Chord Pads (3 rows x 4) */
    for (int r = 0; r < 3; r++) {
        Fl_Flex *row_pad = new Fl_Flex(Fl_Flex::HORIZONTAL);
        row_pad->gap(4);
        for (int c = 0; c < 4; c++) {
            int idx = r * 4 + c;
            u.btn_fixed_pad[idx] = new PadButton(&u, idx, 0, COL_BTN_CHORD);
        }
        row_pad->end();
    }

    /* 10. Extra 12 Blank Chord Pads (3 rows x 4) */
    for (int r = 0; r < 3; r++) {
        Fl_Flex *row_cpad = new Fl_Flex(Fl_Flex::HORIZONTAL);
        row_cpad->gap(4);
        for (int c = 0; c < 4; c++) {
            int idx = r * 4 + c;
            u.btn_custom_pad[idx] = new PadButton(&u, idx, 1, COL_BTN_CUSTOM);
        }
        row_cpad->end();
    }

    /* 11. NNS Toggle & Custom Chord */
    Fl_Flex *row_nns = new Fl_Flex(Fl_Flex::HORIZONTAL);
    row_nns->gap(4);
    u.btn_nns_toggle   = make_btn("Chord / NNS",  COL_BTN_TR);
    u.btn_custom_chord = make_btn("Custom Chord", COL_BTN_TR);
    u.btn_nns_toggle->callback(on_nns_toggle, &u);
    u.btn_custom_chord->callback(on_custom_chord_toggle, &u);
    row_nns->end();
    win->add_fixed(root, row_nns, 32);

    /* 12. Footer: left copyright link + right status */
    Fl_Flex *row_footer = new Fl_Flex(Fl_Flex::HORIZONTAL);
    Fl_Button *lnk_copy = make_btn("Copyright (AGPL)", COL_BG, COL_TEXT_DIM, 11);
    lnk_copy->box(FL_NO_BOX);
    lnk_copy->down_box(FL_NO_BOX);
    lnk_copy->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    lnk_copy->labelfont(FL_HELVETICA);
    lnk_copy->callback(on_open_copyright, &u);
    row_footer->fixed(lnk_copy, 108);

    u.lbl_extra = new Fl_Box(0, 0, 10, 10, "Clk:0  FillSW:1  OnBass:1  Mode:0  Trp:+0  Oct:0|0");
    u.lbl_extra->box(FL_FLAT_BOX);
    u.lbl_extra->color(COL_BG);
    u.lbl_extra->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);
    u.lbl_extra->labelcolor(COL_TEXT_MAIN);
    u.lbl_extra->labelfont(FL_HELVETICA_BOLD);
    u.lbl_extra->labelsize(11);
    row_footer->end();
    win->add_fixed(root, row_footer, 22);

    root->end();
    DndOverlay *dnd = new DndOverlay(420, 700, &u);
    win->dnd_box = dnd;
    win->resizable(dnd);
    win->end();

    refresh_chord_pads(&u);
    win->show();

    Fl::add_timeout(1.0 / 30.0, refresh_timer_cb, &u);
    int ret = Fl::run();
    Fl::remove_timeout(refresh_timer_cb, &u);
    return ret;
}
