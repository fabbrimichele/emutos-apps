#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "synth.h"
static unsigned char regs[16];
void psg_write(unsigned char reg, unsigned char value)
{
    assert(reg < 11 && reg != 6 && reg != 7);
    regs[reg] = value;
}
static void send(unsigned char status, unsigned char a, unsigned char b)
{
    synth_byte(status); synth_byte(a); synth_byte(b);
}
static int active(void)
{
    return voices[0].active + voices[1].active + voices[2].active;
}
static int playing(unsigned char channel, unsigned char note)
{
    int i;
    for (i = 0; i < VOICE_COUNT; ++i)
        if (voices[i].active && voices[i].channel == channel && voices[i].note == note) return 1;
    return 0;
}
int main(void)
{
    unsigned int n;
    synth_init();
    send(0x90, 69, 127);
    assert(active() == 1 && (regs[0] | (regs[1] << 8)) == 284 && regs[8] == 15);
    synth_byte(72); synth_byte(0xfe); synth_byte(64); /* Running status, Active Sensing. */
    assert(active() == 2 && playing(0, 72));
    synth_byte(69); synth_byte(0);
    assert(active() == 1 && !playing(0, 69));
    send(0x80, 72, 90); assert(active() == 0);

    send(0x90, 60, 30); send(0x91, 60, 60); send(0x92, 67, 90);
    assert(active() == 3);
    send(0x93, 72, 100);
    assert(active() == 3 && !playing(0, 60) && playing(1, 60) && playing(3, 72));
    send(0x81, 60, 0); assert(active() == 2 && !playing(1, 60));
    send(0x92, 67, 127); assert(active() == 2); /* Retrigger, not a fourth voice. */
    send(0xb2, 64, 127); send(0x82, 67, 0); assert(playing(2, 67));
    send(0xb2, 64, 0); assert(!playing(2, 67));

    synth_panic(); send(0x90, 60, 100); send(0xb0, 64, 127);
    send(0xb0, 123, 0); assert(active() == 1); /* All Notes Off honours pedal. */
    send(0xb0, 121, 0); assert(active() == 0);
    send(0x90, 60, 100); send(0xb0, 64, 127);
    send(0xb0, 120, 0); assert(active() == 0); /* All Sound Off is immediate. */

    synth_init(); synth_byte(0x90); synth_byte(60); synth_byte(0xf8); synth_byte(100);
    assert(active() == 1);
    synth_byte(0xc0); synth_byte(9); synth_byte(10); /* One-byte program/running status. */
    assert(active() == 1);
    synth_byte(0xf0); synth_byte(0x43); synth_byte(0xfe); synth_byte(60); synth_byte(0xf7);
    synth_byte(67); synth_byte(100); assert(active() == 1); /* No status after SysEx. */
    send(0x90, 67, 100); assert(active() == 2);
    synth_byte(0xf1); synth_byte(0); synth_byte(69); synth_byte(100); assert(active() == 2);
    synth_byte(0xff); assert(active() == 0);
    synth_byte(60); synth_byte(100); assert(active() == 0);

    synth_init();
    for (n = 0; n < 128; ++n) {
        send(0x90, (unsigned char)n, 100);
        assert(playing(0, (unsigned char)n) == (n >= 23));
        if (n >= 23) assert((regs[0] | (regs[1] << 8)) <= 4095);
        synth_panic();
    }
    assert(midi_bytes == 384 && note_events == 128);
    assert(regs[8] == 0 && regs[9] == 0 && regs[10] == 0);
    puts("PASS: pitch, voices/stealing, channels, running status, real-time, sustain, controllers, SysEx, reset and note range");
    return 0;
}
