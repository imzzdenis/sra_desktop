# SRA Desktop — ZZ-Denis @ NazoMusic

*English manual: [README.md](README.md)*

**Software-based Real-time Arranger (SRA)** 的跨平台桌面版本（Linux / Windows），基於 `libsracore` 編曲核心、**FLTK 1.4** 輕量介面與 **FluidSynth** 內建音源（支援 `.sf2` / `.sf3`，Linux 走 ALSA、Windows 走低延遲 WASAPI）。

---

## 快速上手

1. **自動載入預設檔案**：將 `default.sf3`（或 `default.sf2`）、`style0.mid`、`ctrl.cfg`、`sra_init.hex` 放在執行檔同目錄（`build/`），啟動即自動載入；之後所有操作與設定會記憶在 `sra_desktop.ini`。
2. **拖放載入（Drag & Drop）**：直接從檔案管理員把節奏檔（`.stl` / `.sty` / `.prs` / `.mid`）或音色庫（`.sf2` / `.sf3`）拖進視窗放開即可載入。
3. **純外部音源模式**：在 `Settings` → `Audio Driver` 選 `none`，即可完全關閉 FluidSynth，僅輸出至 `MIDI Output Device`。
4. **底部狀態列說明**：右下角顯示目前鍵盤／引擎即時狀態：
   * `Clk`：MIDI Clock 輸出（`0/1`）
   * `FillSW`：過門後自動切換段落（`0/1`）
   * `OnBass`：轉位低音偵測（`0/1`）
   * `Mode`：和弦辨識模式
   * `Trp`：全體移調半音數（`-6..+6`）
   * `Oct`：下鍵盤｜上鍵盤八度偏移（`-1 / 0 / 1`）

---

## 1. 電腦鍵盤快捷鍵（Keyboard Hotkeys）

免外接琴也能直接用筆電鍵盤操作（無數字鍵區筆電適用）；所有按鍵皆可在 `sra_desktop.ini` 的 `[Shortcuts]` 區段自訂，設為 `None` 可停用該鍵。

### 節奏與控制
| 按鍵 | 功能 | INI 鍵名 |
|------|------|----------|
| `Space` | `START` / `STOP` | `key_start` |
| `BackSpace` | `SYNC`（同步啟動 / 播放中清除和弦） | `key_sync` |
| `0` | `FADE`（淡出停止） | `key_fade` |
| `-` / `=` | `BPM-` / `BPM+`（支援按住連續調整） | `key_bpm_down` / `key_bpm_up` |
| `Esc` | `RST`（MIDI Reset） | `key_reset` |
| `F1` ~ `F4` | `I/E A` ~ `I/E D`（前奏 / 尾奏） | `key_ie_a` ~ `key_ie_d` |
| `1` ~ `4` | `MAIN A` ~ `MAIN D` | `key_main_a` ~ `key_main_d` |
| `Q` `W` `E` `R` | `FILL A` ~ `FILL D` | `key_fill_a` ~ `key_fill_d` |
| `Tab` | `BREAK` | `key_break` |
| `F9` ~ `F12` | 開關 `DRUM` / `BASS` / `ACC` / `MBASS` | `key_drum` / `key_bass` / `key_acc` / `key_mbass` |

### 參數切換與移調
| 按鍵 | 功能 | INI 鍵名 |
|------|------|----------|
| `Left` / `Right` | 移調 `-1` / `+1` 半音（`Trp`） | `key_transpose_down` / `key_transpose_up` |
| `Up` / `Down` | 上鍵盤八度切換 / 下鍵盤八度切換（`Oct`） | `key_octave_shift` / `key_lower_octave_shift` |
| `\` | 切換和弦辨識模式（`Mode`） | `key_chord_mode` |
| `[` | 開關過門自動換段（`FillSW`） | `key_fill_switch` |
| `]` | 開關轉位低音偵測（`OnBass`） | `key_on_bass` |
| `~`（或 `` ` ``） | 開關 MIDI Clock 輸出（`Clk`） | `key_clock` |
| **按住 `Ctrl`** | **模擬 Function Mode**（配合 MIDI 琴鍵操作；`Ctrl + +/-/0` 為視窗縮放） | *(內建)* |

### 螢幕和弦墊（按下發聲、放開停音）
| 按鍵 | 對應項目 | INI 鍵名 |
|------|----------|----------|
| `T` / `G` / `B` | 和弦墊移調 `Sharp (+1)` / `Natural (0)` / `Flat (-1)` | `key_chord_sharp` / `key_chord_natural` / `key_chord_flat` |
| `Y` `U` `I` `O` | 固定和弦墊 1～4（`C`、`F`、`G`、`G/B`） | `key_pad_1` ~ `key_pad_4` |
| `H` `J` `K` `L` | 固定和弦墊 5～8（`Am`、`Dm`、`Em`、`E7`） | `key_pad_5` ~ `key_pad_8` |
| `N` `M` `,` `.` | 固定和弦墊 9～12（`C7`、`D7`、`A7`、`Fm`） | `key_pad_9` ~ `key_pad_12` |
| `A` `S` `D` `F` | 自訂和弦墊 1～4 | `key_cpad_1` ~ `key_cpad_4` |
| `Z` `X` `C` `V` | 自訂和弦墊 5～8 | `key_cpad_5` ~ `key_cpad_8` |

---

## 2. MIDI 琴鍵直接控制（MIDI Keyboard Control）

接上 MIDI 鍵盤後，可直接在高音區以琴鍵控制伴奏（以 **C4 = 中央 C** 為基準；若使用 49/37 鍵或 88 鍵琴，可在 `Settings` 調整 `Control Offset` `-2 ~ +2` 移動整個指令鍵區）：

| 琴鍵組合 | 功能 |
|----------|------|
| `C7` | **Shift**（搭配下列琴鍵使用） |
| `B6` / `A6` | Fill to Original / Fill to Variation |
| `Bb6` | Start / Stop |
| `Ab6` | Intro / Ending *(播放中連按兩次可預約接 Intro)* |
| `Shift + Bb6` | Sync Start |
| `Shift + B6` / `A6` | To Original / To Variation |
| `Shift + F#6` | Fade Out |
| `Shift + Eb6` / `C#6` | Tempo + / Tempo − |
| `Shift + G6` | Change Chord Mode |
| `Shift + F6` / `E6` / `D6` / `C6` | 開關 `M.Bass` / `Acc` / `Acc.Bass` / `Drum` |
| `Shift + Ab6` | 進入 / 離開 **Function Mode**（亦可用電腦鍵盤按住 `Ctrl` 代替） |

> **Function Mode 下**：停止播放時按任意琴鍵可直接載入對應編號的 `styleN.*`；按 `Tempo+/-` 調整移調、`Start`/`Fade` 切換上/下鍵盤八度、`Intro/Ending` 切換 MIDI Clock、`Shift` 切換 `On Bass`。

---

## 3. 外接 MIDI 控制器（`ctrl.cfg`）

可使用第二台控制器（在 `Settings` 指定 `MIDI CTRL Device`，僅觸發指令不發音）或主 MIDI 鍵盤（`MIDI In Device`），透過 `build/ctrl.cfg` 對應指令。

### 語法格式
```ini
# 專用 MIDI CTRL 裝置觸發：
CTRL_SRA_CMD_<指令名稱>=Ch<1..16> <NoteOn|NoteOff|CC> <0..127> [CC數值]

# 主 MIDI IN 裝置觸發：
MIDIIN_SRA_CMD_<指令名稱>=Ch<1..16> <NoteOn|NoteOff|CC> <0..127> [CC數值]
```
*(若省略第 4 欄 `[CC數值]`，代表該 CC 任意值皆觸發，並可用於 `SET_TEMPO` 等連續值控制。)*

### 範例
```ini
CTRL_SRA_CMD_START=Ch10 CC 64 127
CTRL_SRA_CMD_MAIN_A=Ch10 NoteOn 36
CTRL_SRA_CMD_FILL_A=Ch10 NoteOn 40
CTRL_SRA_CMD_TOGGLE_ON_BASS=Ch10 CC 65 127
```

### 支援的指令名稱（`SRA_CMD_*`）
`START`, `STOP`, `SYNC_START`, `INTRO_ENDING_A`~`D`, `BREAK`, `FILL_A`~`D`, `MAIN_A`~`D`, `FADEOUT`, `TEMPO_UP`, `TEMPO_DOWN`, `SET_TEMPO`, `CHORD_MODE`, `TOGGLE_MBASS`, `TOGGLE_ACC`, `TOGGLE_ACCBASS`, `TOGGLE_DRUM`, `TOGGLE_CLOCK`, `TOGGLE_FILL_SWITCH`, `TOGGLE_ON_BASS`, `RESET`, `OCTAVE_SHIFT`, `LOWER_OCTAVE_SHIFT`, `TRANSPOSE_UP`, `TRANSPOSE_DOWN`, `PATCH_UP`, `PATCH_DOWN`, `FUNC_MODE_ON`, `FUNC_MODE_OFF`, `QUIT`。

---

## 建置說明（Build）

### Linux 本地編譯
需安裝 `fltk`（1.4+）、`fluidsynth`、`alsa-lib`、`gcc`、`g++`：
```bash
cd src
make -j4
make run
```

### Windows（GitHub Actions / MSYS2）
透過 [.github/workflows/build.yml](.github/workflows/build.yml) 於 `windows-latest`（MSYS2 `mingw64`）自動安裝 `mingw-w64-x86_64-fltk` 與 `mingw-w64-x86_64-fluidsynth` 編譯 `sra_desktop.exe`，並打包成 `sra_desktop-win64` artifact。

---

## 版權與授權（Copyright & Licenses）

* **SRA Desktop & libsracore**（`ZZ-Denis @ NazoMusic`）— **GNU Affero General Public License v3.0 (AGPL-3.0)**
* **FLTK 1.4** — LGPL-2.0-or-later（含靜態連結例外條款）
* **FluidSynth** — LGPL-2.1-or-later
* **GLib / libsndfile** — LGPL-2.1-or-later
* **libogg / libvorbis** — BSD-3-Clause
* **預設音色庫（`GeneralUser GS`）**（S. Christian Collins）— GeneralUser GS License v2.0
