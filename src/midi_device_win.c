/* midi_device_win.c — Windows winmm MIDI device management for sra_desktop */

#include "midi_device.h"

static void CALLBACK win_midi_in_proc(HMIDIIN hMidiIn, UINT wMsg,
                                      DWORD_PTR dwInstance,
                                      DWORD_PTR dwParam1,
                                      DWORD_PTR dwParam2) {
    MidiDevice *dev = (MidiDevice *)dwInstance;
    (void)dwParam2;
    if (wMsg != MIM_DATA || !dev || !dev->win_cb) return;
    int is_ctrl = (hMidiIn == dev->h_ctrl) ? 1 : 0;
    dev->win_cb(dev->win_cb_userdata, (DWORD)dwParam1, is_ctrl);
}

void midi_device_probe(MidiDevice *dev) {
    UINT i;
    memset(dev, 0, sizeof(*dev));

    UINT nin  = midiInGetNumDevs();
    UINT nout = midiOutGetNumDevs();

    for (i = 0; i < nin && dev->in_count < MIDI_MAX_PORTS; i++) {
        MIDIINCAPS caps;
        if (midiInGetDevCaps(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR) {
            MidiPortInfo *p = &dev->in_ports[dev->in_count++];
            snprintf(p->id, sizeof(p->id), "%u", i);
            snprintf(p->name, sizeof(p->name), "%s", caps.szPname);
        }
    }

    for (i = 0; i < nout && dev->out_count < MIDI_MAX_PORTS; i++) {
        MIDIOUTCAPS caps;
        if (midiOutGetDevCaps(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR) {
            MidiPortInfo *p = &dev->out_ports[dev->out_count++];
            snprintf(p->id, sizeof(p->id), "%u", i);
            snprintf(p->name, sizeof(p->name), "%s", caps.szPname);
        }
    }

    dev->in_index   = (dev->in_count  > 0) ? 0 : -1;
    dev->out_index  = (dev->out_count > 0) ? 0 : -1;
    dev->ctrl_index = -1;
}

void midi_device_close(MidiDevice *dev) {
    if (!dev) return;
    if (dev->h_in) {
        midiInStop(dev->h_in);
        midiInReset(dev->h_in);
        midiInClose(dev->h_in);
        dev->h_in = NULL;
    }
    if (dev->h_ctrl) {
        midiInStop(dev->h_ctrl);
        midiInReset(dev->h_ctrl);
        midiInClose(dev->h_ctrl);
        dev->h_ctrl = NULL;
    }
    if (dev->h_out) {
        midiOutReset(dev->h_out);
        midiOutClose(dev->h_out);
        dev->h_out = NULL;
    }
}

int midi_device_open(MidiDevice *dev, void *cb, void *userdata) {
    midi_device_close(dev);
    dev->win_cb          = (WinMidiDataCb)cb;
    dev->win_cb_userdata = userdata;

    if (dev->in_index >= 0 && dev->in_index < dev->in_count) {
        if (midiInOpen(&dev->h_in, (UINT)dev->in_index,
                       (DWORD_PTR)win_midi_in_proc, (DWORD_PTR)dev,
                       CALLBACK_FUNCTION) == MMSYSERR_NOERROR) {
            midiInStart(dev->h_in);
        } else {
            dev->h_in = NULL;
        }
    }

    if (dev->out_index >= 0 && dev->out_index < dev->out_count) {
        if (midiOutOpen(&dev->h_out, (UINT)dev->out_index,
                        0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
            dev->h_out = NULL;
        }
    }

    if (dev->ctrl_index >= 0 && dev->ctrl_index < dev->in_count &&
        dev->ctrl_index != dev->in_index) {
        if (midiInOpen(&dev->h_ctrl, (UINT)dev->ctrl_index,
                       (DWORD_PTR)win_midi_in_proc, (DWORD_PTR)dev,
                       CALLBACK_FUNCTION) == MMSYSERR_NOERROR) {
            midiInStart(dev->h_ctrl);
        } else {
            dev->h_ctrl = NULL;
        }
    }
    return 0;
}

void midi_device_send(MidiDevice *dev, const unsigned char *msg, int len) {
    DWORD packed = 0;
    if (!dev || !dev->h_out || len <= 0) return;
    packed = (DWORD)msg[0];
    if (len >= 2) packed |= ((DWORD)msg[1] << 8);
    if (len >= 3) packed |= ((DWORD)msg[2] << 16);
    midiOutShortMsg(dev->h_out, packed);
}
