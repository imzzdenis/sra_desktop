#ifndef MIDI_DEVICE_H
#define MIDI_DEVICE_H

#include "sra_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MIDI_MAX_PORTS 32

typedef struct {
    char id[64];
    char name[128];
} MidiPortInfo;

#ifdef _WIN32
typedef void (*WinMidiDataCb)(void *userdata, DWORD dwParam1, int is_ctrl);
#endif

typedef struct {
    int          in_index;   /* -1 = None */
    int          out_index;  /* -1 = None */
    int          ctrl_index; /* -1 = None */
    int          in_count;
    int          out_count;
    MidiPortInfo in_ports[MIDI_MAX_PORTS];
    MidiPortInfo out_ports[MIDI_MAX_PORTS];
#ifdef _WIN32
    HMIDIIN       h_in;
    HMIDIIN       h_ctrl;
    HMIDIOUT      h_out;
    WinMidiDataCb win_cb;
    void         *win_cb_userdata;
#else
    snd_rawmidi_t *h_in;
    snd_rawmidi_t *h_ctrl;
    snd_rawmidi_t *h_out;
#endif
} MidiDevice;

/* Detect available MIDI ports and fill device counts / names. */
void midi_device_probe(MidiDevice *dev);

/* Close any currently open MIDI handles without resetting selection. */
void midi_device_close(MidiDevice *dev);

/* Open currently selected devices (indices == -1 are skipped).
   On Windows, `cb` / `userdata` receive MIM_DATA via CALLBACK_FUNCTION.
   On Linux, `cb` / `userdata` are unused (ALSA uses reader threads).
   Returns 0 on success (note: missing/unselected ports are allowed). */
int midi_device_open(MidiDevice *dev, void *cb, void *userdata);

/* Send a 1..3 byte MIDI message to the open MIDI OUT port (no-op if closed). */
void midi_device_send(MidiDevice *dev, const unsigned char *msg, int len);

#ifdef __cplusplus
}
#endif

#endif /* MIDI_DEVICE_H */
