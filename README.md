# SRA Desktop — ZZ-Denis @ NazoMusic

*繁體中文使用手冊請見 [README_C.md](README_C.md)。*

Cross-platform desktop GUI for **Software-based Real-time Arranger (SRA)** (Linux / Windows), built on the `libsracore` arranger engine, **FLTK 1.4** lightweight UI, and **FluidSynth** built-in synth (`.sf2` / `.sf3`, using ALSA on Linux and low-latency WASAPI on Windows).

---

## Quick Start

1. **Auto-loaded Default Files**: Place `default.sf3` (or `default.sf2`), `style0.mid`, `ctrl.cfg`, and `sra_init.hex` in the executable directory (`build/`) to load them automatically on startup. All settings, styles, SoundFonts, transpose, and custom chord pads are saved to `sra_desktop.ini`.
2. **Drag & Drop**: Drag style files (`.stl` / `.sty` / `.prs` / `.mid`) or SoundFonts (`.sf2` / `.sf3`) directly from your file manager onto the window to load them immediately.
3. **External MIDI Only Mode**: In `Settings` → `Audio Driver`, select `none` to disable FluidSynth completely and route all output solely to `MIDI Output Device`.
4. **Bottom-Right Status Bar**: Shows real-time keyboard and engine states:
   * `Clk`: MIDI Clock output (`0/1`)
   * `FillSW`: Auto-switch Main section after Fill-In (`0/1`)
   * `OnBass`: Slash / On-Bass chord detection (`0/1`)
   * `Mode`: Chord recognition mode
   * `Trp`: Master transpose in semitones (`-6..+6`)
   * `Oct`: Lower keyboard | Upper keyboard octave offset (`-1 / 0 / 1`)

---

## 1. Computer Keyboard Hotkeys

Designed to work on compact laptops without a numpad. All bindings can be customized under `[Shortcuts]` in `sra_desktop.ini` (set to `None` to disable a key).

### Transport & Sections
| Key | Function | INI Key |
|-----|----------|---------|
| `Space` | `START` / `STOP` | `key_start` |
| `BackSpace` | `SYNC` (Sync Start / Clear chord while playing) | `key_sync` |
| `0` | `FADE` (Fade Out) | `key_fade` |
| `-` / `=` | `BPM-` / `BPM+` (hold for continuous repeat) | `key_bpm_down` / `key_bpm_up` |
| `Esc` | `RST` (MIDI Reset) | `key_reset` |
| `F1` ~ `F4` | `I/E A` ~ `I/E D` (Intro / Ending) | `key_ie_a` ~ `key_ie_d` |
| `1` ~ `4` | `MAIN A` ~ `MAIN D` | `key_main_a` ~ `key_main_d` |
| `Q` `W` `E` `R` | `FILL A` ~ `FILL D` | `key_fill_a` ~ `key_fill_d` |
| `Tab` | `BREAK` | `key_break` |
| `F9` ~ `F12` | Toggle `DRUM` / `BASS` / `ACC` / `MBASS` | `key_drum` / `key_bass` / `key_acc` / `key_mbass` |

### Parameters & Transpose
| Key | Function | INI Key |
|-----|----------|---------|
| `Left` / `Right` | Transpose `-1` / `+1` semitone (`Trp`) | `key_transpose_down` / `key_transpose_up` |
| `Up` / `Down` | Upper octave shift / Lower octave shift (`Oct`) | `key_octave_shift` / `key_lower_octave_shift` |
| `\` | Change chord recognition mode (`Mode`) | `key_chord_mode` |
| `[` | Toggle Fill Switch (`FillSW`) | `key_fill_switch` |
| `]` | Toggle On-Bass detection (`OnBass`) | `key_on_bass` |
| `~` (or `` ` ``) | Toggle MIDI Clock output (`Clk`) | `key_clock` |
| **Hold `Ctrl`** | **Simulate Function Mode** (for MIDI keyboard shortcuts; `Ctrl + +/-/0` zooms UI) | *(built-in)* |

### On-Screen Chord Pads (Press = Note On, Release = Note Off)
| Key | Target | INI Key |
|-----|--------|---------|
| `T` / `G` / `B` | Pad transpose `Sharp (+1)` / `Natural (0)` / `Flat (-1)` | `key_chord_sharp` / `key_chord_natural` / `key_chord_flat` |
| `Y` `U` `I` `O` | Fixed Chord Pads 1–4 (`C`, `F`, `G`, `G/B`) | `key_pad_1` ~ `key_pad_4` |
| `H` `J` `K` `L` | Fixed Chord Pads 5–8 (`Am`, `Dm`, `Em`, `E7`) | `key_pad_5` ~ `key_pad_8` |
| `N` `M` `,` `.` | Fixed Chord Pads 9–12 (`C7`, `D7`, `A7`, `Fm`) | `key_pad_9` ~ `key_pad_12` |
| `A` `S` `D` `F` | Custom Chord Pads 1–4 | `key_cpad_1` ~ `key_cpad_4` |
| `Z` `X` `C` `V` | Custom Chord Pads 5–8 | `key_cpad_5` ~ `key_cpad_8` |

---

## 2. Direct MIDI Keyboard Control

Control the arranger directly from the upper keys of your MIDI keyboard (**C4 = Middle C**). For 37/49-key or 88-key keyboards, adjust `Control Offset` (`-2 ~ +2`) in `Settings` to shift the command zone.

| Key Combination | Function |
|-----------------|----------|
| `C7` | **Shift** (modifier key for the combinations below) |
| `B6` / `A6` | Fill to Original / Fill to Variation |
| `Bb6` | Start / Stop |
| `Ab6` | Intro / Ending *(press twice during playback to queue Intro)* |
| `Shift + Bb6` | Sync Start |
| `Shift + B6` / `A6` | To Original / To Variation |
| `Shift + F#6` | Fade Out |
| `Shift + Eb6` / `C#6` | Tempo + / Tempo − |
| `Shift + G6` | Change Chord Mode |
| `Shift + F6` / `E6` / `D6` / `C6` | Toggle `M.Bass` / `Acc` / `Acc.Bass` / `Drum` |
| `Shift + Ab6` | Enter / Exit **Function Mode** (or hold computer `Ctrl` key) |

> **In Function Mode**: When stopped, pressing keyboard keys loads `styleN.*`; `Tempo+/-` adjusts transpose; `Start`/`Fade` shifts Upper/Lower octave; `Intro/Ending` toggles MIDI Clock; `Shift` toggles On-Bass.

---

## 3. External MIDI Controller (`ctrl.cfg`)

Map a dedicated MIDI controller (`MIDI CTRL Device` in `Settings`, command-only without emitting notes) or your primary keyboard (`MIDI In Device`) using `build/ctrl.cfg`.

### Syntax
```ini
# Dedicated MIDI CTRL device:
CTRL_SRA_CMD_<COMMAND>=Ch<1..16> <NoteOn|NoteOff|CC> <0..127> [CC_value]

# Primary MIDI In device:
MIDIIN_SRA_CMD_<COMMAND>=Ch<1..16> <NoteOn|NoteOff|CC> <0..127> [CC_value]
```
*(Omit `[CC_value]` to match any value on that CC, useful for continuous controls like `SET_TEMPO`.)*

### Examples
```ini
CTRL_SRA_CMD_START=Ch10 CC 64 127
CTRL_SRA_CMD_MAIN_A=Ch10 NoteOn 36
CTRL_SRA_CMD_FILL_A=Ch10 NoteOn 40
CTRL_SRA_CMD_TOGGLE_ON_BASS=Ch10 CC 65 127
```

### Supported Commands (`SRA_CMD_*`)
`START`, `STOP`, `SYNC_START`, `INTRO_ENDING_A`~`D`, `BREAK`, `FILL_A`~`D`, `MAIN_A`~`D`, `FADEOUT`, `TEMPO_UP`, `TEMPO_DOWN`, `SET_TEMPO`, `CHORD_MODE`, `TOGGLE_MBASS`, `TOGGLE_ACC`, `TOGGLE_ACCBASS`, `TOGGLE_DRUM`, `TOGGLE_CLOCK`, `TOGGLE_FILL_SWITCH`, `TOGGLE_ON_BASS`, `RESET`, `OCTAVE_SHIFT`, `LOWER_OCTAVE_SHIFT`, `TRANSPOSE_UP`, `TRANSPOSE_DOWN`, `PATCH_UP`, `PATCH_DOWN`, `FUNC_MODE_ON`, `FUNC_MODE_OFF`, `QUIT`.

---

## Build Instructions

### Linux Local Build
Requires `fltk` (1.4+), `fluidsynth`, `alsa-lib`, `gcc`, `g++`:
```bash
cd src
make -j4
make run
```

### Windows (GitHub Actions / MSYS2)
Built automatically via [.github/workflows/build.yml](.github/workflows/build.yml) on `windows-latest` (`msys2/mingw64`) with `mingw-w64-x86_64-fltk` and `mingw-w64-x86_64-fluidsynth`, packaging `sra_desktop.exe` and required DLLs into the `sra_desktop-win64` artifact.

---

## Copyright & Licenses

* **SRA Desktop & libsracore** by `ZZ-Denis @ NazoMusic` — **GNU Affero General Public License v3.0 (AGPL-3.0)**
* **FLTK 1.4** — LGPL-2.0-or-later (with static linking exception)
* **FluidSynth** — LGPL-2.1-or-later
* **GLib / libsndfile** — LGPL-2.1-or-later
* **libogg / libvorbis** — BSD-3-Clause
* **Default SoundFont (`GeneralUser GS`)** by S. Christian Collins — GeneralUser GS License v2.0
