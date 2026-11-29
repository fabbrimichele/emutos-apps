/* MIDI OUT BIOS test. GPL-2.0-or-later. */
#include <stdio.h>
#include <osbind.h>

#define MIDI_OUT 3
/* TOS swaps the keyboard and MIDI output-status handles. */
#define MIDI_STATUS 4
#define CONSOLE 2

static int failed;

static long read_ticks(void)
{
    return *(volatile unsigned long *)0x4ba; /* system 200 Hz clock */
}

static unsigned long ticks(void)
{
    return (unsigned long)Supexec(read_ticks);
}

static int ready(void)
{
    unsigned long start = ticks();
    while (!Bcostat(MIDI_STATUS)) {
        if ((unsigned long)(ticks() - start) >= 400UL) {
            failed = 1;
            return 0;
        }
    }
    return 1;
}

static void byte_out(unsigned char value)
{
    if (!failed && ready())
        Bconout(MIDI_OUT, value);
}

static void message(unsigned char status, unsigned char a, unsigned char b)
{
    byte_out(status);
    byte_out(a);
    byte_out(b);
}

/* Return false on Esc; callers still send an explicit Note Off. */
static int wait_ticks(unsigned long duration)
{
    unsigned long start = ticks();
    do {
        if (Bconstat(CONSOLE) && ((Bconin(CONSOLE) & 0xff) == 27))
            return 0;
    } while ((unsigned long)(ticks() - start) < duration);
    return 1;
}

static void setup(unsigned char channel)
{
    message(0xb0 | channel, 64, 0);   /* sustain off */
    message(0xb0 | channel, 7, 90);   /* volume */
    message(0xb0 | channel, 11, 127); /* expression */
    byte_out(0xc0 | channel);
    byte_out(0);                    /* first preset; no synth-mode change */
}

static int note(unsigned char channel, unsigned char pitch,
                unsigned long duration, int use_midiws)
{
    int completed;
    unsigned char on[3] = {0x90 | channel, pitch, 80};
    unsigned char off[3] = {0x80 | channel, pitch, 0};
    if (failed)
        return 0;
    if (use_midiws) {
        if (!ready()) return 0;
        Midiws(2, on); /* count is number of bytes minus one */
    } else {
        message(on[0], on[1], on[2]);
    }
    completed = !failed && wait_ticks(duration);
    if (use_midiws) {
        if (!failed && ready()) Midiws(2, off);
    } else {
        message(off[0], off[1], off[2]);
    }
    return completed && !failed;
}

static void panic(void)
{
    unsigned char ch;
    for (ch = 0; ch < 16 && !failed; ++ch) {
        message(0xb0 | ch, 64, 0);
        message(0xb0 | ch, 123, 0);
        message(0xb0 | ch, 120, 0);
    }
}

static void play(int key)
{
    static const unsigned char scale[] = {60, 62, 64, 65, 67, 69, 71, 72};
    static const unsigned char drums[] = {36, 42, 38, 42, 36, 46, 38, 42};
    unsigned char ch = (key == '1' || key == '3' || key == '5') ? 1 : 0;
    unsigned int i;
    if (key == 'd') {
        message(0xb9, 64, 0);
        message(0xb9, 7, 90);
        message(0xb9, 11, 127);
        for (i = 0; i < sizeof(drums); ++i) {
            if (!note(9, drums[i], 30, 0) || !wait_ticks(10)) break;
        }
        return;
    }
    setup(ch);
    if (key == '1' || key == '2' || key == '5') {
        note(ch, 69, 200, key == '5');
    } else {
        for (i = 0; i < sizeof(scale); ++i) {
            if (!note(ch, scale[i], 50, 0) || !wait_ticks(10)) break;
        }
    }
}

int main(void)
{
    int key;
    puts("MIDI OUT BIOS test - 31,250 baud, 8N1\r\n"
         "Requires MIDI-enabled RT68ICE FPGA and EmuTOS driver.\r\n"
         "Select MT-32 or SoundFont mode on the MT32-pi itself.\r\n"
         "Esc during playback stops the sequence. No SysEx resets are sent.\r");
    if (!ready()) {
        puts("MIDI output is not ready. Check the EmuTOS driver/FPGA version.\r");
        return 1;
    }
    do {
        puts("\r\n1. MT-32 A4 (channel 2)\r\n"
             "2. General MIDI A4 (channel 1)\r\n"
             "3. MT-32 C-major scale\r\n"
             "4. General MIDI C-major scale\r\n"
             "5. MT-32 A4 via XBIOS Midiws\r\n"
             "d. Percussion (channel 10)\r\n"
             "p. Panic (all channels)\r\n"
             "s. BIOS output status\r\n"
             "e / Esc. Exit\r");
        key = (int)(Bconin(CONSOLE) & 0xff);
        if ((key >= '1' && key <= '5') || key == 'd') play(key);
        else if (key == 'p') panic();
        else if (key == 's')
            printf("Bcostat(4): %ld (ready = -1)\r\n", (long)Bcostat(MIDI_STATUS));
    } while (key != 'e' && key != 'E' && key != 27 && !failed);
    if (!failed) {
        panic();
        /* Allow the final UART frame to finish before returning to TOS. */
        wait_ticks(2);
    }
    if (failed) {
        puts("MIDI output timed out. Use the receiver's panic/reset if needed.\r");
        return 1;
    }
    return 0;
}
