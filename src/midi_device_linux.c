/* midi_device_linux.c — ALSA rawmidi port management for sra_desktop */

#include "midi_device.h"

static void enumerate_ports(MidiPortInfo in_ports[],  int *in_count,
                            MidiPortInfo out_ports[], int *out_count) {
    int card = -1;
    *in_count = *out_count = 0;

    while (snd_card_next(&card) == 0 && card >= 0) {
        snd_ctl_t *ctl;
        char hw[16];
        int  dev = -1;

        snprintf(hw, sizeof(hw), "hw:%d", card);
        if (snd_ctl_open(&ctl, hw, 0) < 0) continue;

        while (snd_ctl_rawmidi_next_device(ctl, &dev) == 0 && dev >= 0) {
            snd_rawmidi_info_t *info;
            char port[32];

            snd_rawmidi_info_alloca(&info);
            snprintf(port, sizeof(port), "hw:%d,%d", card, dev);

            if (*in_count < MIDI_MAX_PORTS) {
                snd_rawmidi_info_set_device(info, dev);
                snd_rawmidi_info_set_stream(info, SND_RAWMIDI_STREAM_INPUT);
                if (snd_ctl_rawmidi_info(ctl, info) == 0) {
                    MidiPortInfo *p = &in_ports[(*in_count)++];
                    snprintf(p->id, sizeof(p->id), "%s", port);
                    snprintf(p->name, sizeof(p->name), "%s",
                             snd_rawmidi_info_get_name(info));
                }
            }

            if (*out_count < MIDI_MAX_PORTS) {
                snd_rawmidi_info_set_device(info, dev);
                snd_rawmidi_info_set_stream(info, SND_RAWMIDI_STREAM_OUTPUT);
                if (snd_ctl_rawmidi_info(ctl, info) == 0) {
                    MidiPortInfo *p = &out_ports[(*out_count)++];
                    snprintf(p->id, sizeof(p->id), "%s", port);
                    snprintf(p->name, sizeof(p->name), "%s",
                             snd_rawmidi_info_get_name(info));
                }
            }
        }
        snd_ctl_close(ctl);
    }
}

void midi_device_probe(MidiDevice *dev) {
    memset(dev, 0, sizeof(*dev));
    enumerate_ports(dev->in_ports,  &dev->in_count,
                    dev->out_ports, &dev->out_count);
    dev->in_index   = (dev->in_count  > 0) ? 0 : -1;
    dev->out_index  = (dev->out_count > 0) ? 0 : -1;
    dev->ctrl_index = -1;
}

void midi_device_close(MidiDevice *dev) {
    if (!dev) return;
    if (dev->h_in)   { snd_rawmidi_close(dev->h_in);   dev->h_in   = NULL; }
    if (dev->h_ctrl) { snd_rawmidi_close(dev->h_ctrl); dev->h_ctrl = NULL; }
    if (dev->h_out)  { snd_rawmidi_close(dev->h_out);  dev->h_out  = NULL; }
}

int midi_device_open(MidiDevice *dev, void *cb, void *userdata) {
    (void)cb;
    (void)userdata;

    midi_device_close(dev);

    if (dev->in_index >= 0 && dev->in_index < dev->in_count) {
        if (snd_rawmidi_open(&dev->h_in, NULL,
                             dev->in_ports[dev->in_index].id, 0) < 0) {
            dev->h_in = NULL;
        }
    }

    if (dev->out_index >= 0 && dev->out_index < dev->out_count) {
        if (snd_rawmidi_open(NULL, &dev->h_out,
                             dev->out_ports[dev->out_index].id, 0) < 0) {
            dev->h_out = NULL;
        }
    }

    if (dev->ctrl_index >= 0 && dev->ctrl_index < dev->in_count &&
        dev->ctrl_index != dev->in_index) {
        if (snd_rawmidi_open(&dev->h_ctrl, NULL,
                             dev->in_ports[dev->ctrl_index].id, 0) < 0) {
            dev->h_ctrl = NULL;
        }
    }
    return 0;
}

void midi_device_send(MidiDevice *dev, const unsigned char *msg, int len) {
    if (!dev || !dev->h_out || len <= 0) return;
    snd_rawmidi_write(dev->h_out, msg, (size_t)len);
}
