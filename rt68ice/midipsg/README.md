# MIDIPSG.PRG — MIDI keyboard to YM2149

A GEM window application that turns MIDI IN notes into three-voice PSG tones.
It uses OS services throughout:

* GEM AES/VDI: window, drawing, keyboard, mouse and event timer.
* BIOS `Bconstat(3)` / `Bconin(3)`: MIDI input.
* XBIOS `Giaccess()`: YM2149 sound, and `Dosound(0L)` to stop OS sound sequences.

MIDI and sound are BIOS/XBIOS services; GEM itself provides the interface.
There are no direct memory-mapped hardware accesses, private interrupt handlers
or resource files. The PSG tone table assumes the rt68ice's 2 MHz sound clock.

## Build and run

```sh
cd ~/emutos-apps/rt68ice/midipsg
make
make check
```

Requires the existing MiNT GCC, GEMlib and libcmini setup. Produces
`MIDIPSG.PRG`, compiled for 68000 (also usable with the 68020 core).

Copy `MIDIPSG.PRG` to the SD card and launch it from GEM. Use 640x480 or
640x400 initially. rt68ice must already have the MIDI RX/level-2 IRQ hardware
and an EmuTOS image with the MIDI IN driver; no additional FPGA or OS change
is needed. Connect the keyboard's MIDI OUT to rt68ice MIDI IN and listen to
the board's PSG audio output. MT32-pi is not needed for this app.

Play single notes and three-note chords, release keys, then try the sustain
pedal. The window shows the three active voices, channels, notes and velocity.
**Space** silences all voices; **Esc** or closing the window exits and silences
the chip. The app preserves the PSG mixer port-direction bits and restores the
previous mixer value on exit; it leaves all three channel volumes at zero.
It owns the PSG while running and cancels existing OS sound sequences.

## MIDI behaviour

* Receives all 16 channels; each of the three voices keeps its source channel.
* A fourth note steals the oldest voice; repeating a held note retriggers it.
* Note Off and Note On with velocity zero release the corresponding note.
* Velocity maps to PSG volume; CC64 sustain, CC120 All Sound Off, CC121 Reset
  All Controllers and CC123 All Notes Off are supported per channel.
* Channel running status and interleaved real-time messages (including Active
  Sensing) are handled. MIDI Reset silences the synth. SysEx and other System
  Common messages are ignored without being interpreted as notes.
* Notes B0–G9 (MIDI 23–127) fit the PSG's 12-bit tone-period range. Lower notes
  are ignored. High notes are approximate because of period quantisation.
* Square-wave tones only: program changes, pitch bend, aftertouch and drum
  instruments are not implemented. Channel 10 notes are ordinary pitched tones.
* This is live playback, with no recording, MIDI OUT echo or software envelope.

## Validation

The 68000 executable builds with `-Wall -Wextra -Werror`. `make check` runs
host tests for pitch periods, all MIDI notes, voice allocation/stealing,
channel separation, running status, real-time interleaving, sustain and
controller release, SysEx/System Common cancellation and MIDI Reset.
Audio and GEM operation still need testing on the rt68ice board.
