#ifndef MIDIPSG_SYNTH_H
#define MIDIPSG_SYNTH_H
#define VOICE_COUNT 3
struct voice {
    unsigned char active, channel, note, velocity, held;
    unsigned long age;
};
extern struct voice voices[VOICE_COUNT];
extern unsigned long midi_bytes, note_events;
extern unsigned char last_channel, last_note, last_velocity;
void psg_write(unsigned char reg, unsigned char value);
void synth_init(void);
void synth_byte(unsigned char byte);
void synth_panic(void);
void synth_refresh(void);
#endif
