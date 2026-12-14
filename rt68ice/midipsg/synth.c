#include <string.h>
#include "synth.h"
#include "periods.h"

struct voice voices[VOICE_COUNT];
unsigned long midi_bytes, note_events;
unsigned char last_channel, last_note, last_velocity;
static unsigned char sustain[16], status, data[2], used, sysex;
static unsigned long age;

static void render(unsigned int slot)
{
    const struct voice *v = &voices[slot];
    unsigned int period;
    psg_write((unsigned char)(8 + slot), 0);
    if (!v->active) return;
    period = periods[v->note];
    psg_write((unsigned char)(2 * slot), (unsigned char)period);
    psg_write((unsigned char)(2 * slot + 1), (unsigned char)(period >> 8));
    psg_write((unsigned char)(8 + slot),
              (unsigned char)(1 + (v->velocity - 1) * 14 / 126));
}

void synth_refresh(void)
{
    unsigned int i;
    for (i = 0; i < VOICE_COUNT; ++i) render(i);
}

void synth_panic(void)
{
    unsigned int i;
    memset(voices, 0, sizeof(voices));
    memset(sustain, 0, sizeof(sustain));
    for (i = 0; i < VOICE_COUNT; ++i) render(i);
}

void synth_init(void)
{
    status = used = sysex = 0;
    age = midi_bytes = note_events = 0;
    last_channel = last_note = last_velocity = 0;
    synth_panic();
}

static void release_sustained(unsigned char channel)
{
    unsigned int i;
    for (i = 0; i < VOICE_COUNT; ++i) {
        if (voices[i].active && voices[i].channel == channel && !voices[i].held) {
            voices[i].active = 0;
            render(i);
        }
    }
}

static void note_off(unsigned char channel, unsigned char note)
{
    unsigned int i;
    for (i = 0; i < VOICE_COUNT; ++i) {
        if (voices[i].active && voices[i].channel == channel && voices[i].note == note) {
            voices[i].held = 0;
            if (!sustain[channel]) {
                voices[i].active = 0;
                render(i);
            }
        }
    }
}

static void note_on(unsigned char channel, unsigned char note, unsigned char velocity)
{
    unsigned int i, slot = VOICE_COUNT;
    unsigned long oldest = 0;
    if (!periods[note]) return; /* Below the chip's 12-bit period range. */
    for (i = 0; i < VOICE_COUNT; ++i)
        if (voices[i].active && voices[i].channel == channel && voices[i].note == note) {
            slot = i; break;
        }
    if (slot == VOICE_COUNT)
        for (i = 0; i < VOICE_COUNT; ++i)
            if (!voices[i].active) { slot = i; break; }
    if (slot == VOICE_COUNT) {
        slot = 0;
        for (i = 0; i < VOICE_COUNT; ++i) {
            unsigned long elapsed = age - voices[i].age;
            if (elapsed >= oldest) { oldest = elapsed; slot = i; }
        }
    }
    voices[slot].active = voices[slot].held = 1;
    voices[slot].channel = channel;
    voices[slot].note = note;
    voices[slot].velocity = velocity;
    voices[slot].age = age++;
    render(slot);
}

static void control(unsigned char channel, unsigned char controller, unsigned char value)
{
    unsigned int i;
    if (controller == 64) {
        sustain[channel] = value >= 64;
        if (!sustain[channel]) release_sustained(channel);
    } else if (controller == 120 || controller == 123) {
        for (i = 0; i < VOICE_COUNT; ++i)
            if (voices[i].active && voices[i].channel == channel) {
                voices[i].held = 0;
                if (controller == 120 || !sustain[channel]) {
                    voices[i].active = 0;
                    render(i);
                }
            }
    } else if (controller == 121) {
        sustain[channel] = 0;
        release_sustained(channel);
    }
}

static void message(void)
{
    unsigned char kind = status & 0xf0, channel = status & 15;
    if (kind == 0x80 || kind == 0x90) {
        ++note_events;
        last_channel = channel;
        last_note = data[0];
        last_velocity = kind == 0x90 ? data[1] : 0;
        if (kind == 0x80 || !data[1]) note_off(channel, data[0]);
        else note_on(channel, data[0], data[1]);
    } else if (kind == 0xb0) control(channel, data[0], data[1]);
}

void synth_byte(unsigned char byte)
{
    unsigned char length;
    ++midi_bytes;
    if (byte >= 0xf8) { /* Real-time bytes can appear inside any message. */
        if (byte == 0xff) {
            synth_panic();
            status = used = sysex = 0;
        }
        return;
    }
    if (byte & 0x80) {
        used = 0;
        if (byte >= 0xf0) {
            status = 0; /* System Common cancels channel running status. */
            sysex = byte == 0xf0;
        } else {
            sysex = 0;
            status = byte;
        }
        return;
    }
    if (sysex || !status) return;
    length = ((status & 0xf0) == 0xc0 || (status & 0xf0) == 0xd0) ? 1 : 2;
    data[used++] = byte;
    if (used == length) {
        message();
        used = 0;
    }
}
