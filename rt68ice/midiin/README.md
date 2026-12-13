# MIDIIN.TOS

A small 68000 C diagnostic for BIOS MIDI input. It polls `Bconstat(3)`, reads
available bytes with `Bconin(3)` and prints hexadecimal bytes, 16 per line.
It uses standard TOS calls, accesses no UART registers, installs no interrupt
handlers and sends no MIDI output. The console UART configuration is unchanged.

On RT68ICE it requires the UART16750 FPGA with MIDI receive IRQ routed to
CPU level 2, the opto-isolated MIDI IN circuit connected to H3, and an EmuTOS
image with the MIDI IN driver. Successful monitor reception alone does not
establish that the loaded EmuTOS image supports MIDI input. Other TOS machines
with BIOS MIDI input can also use this program.

## Build and run

From the repository root:

```sh
make -C rt68ice/midiin
```

This produces `rt68ice/midiin/MIDIIN.TOS`, using the same libcmini toolchain
as MIDITEST. `PREFIX`, `LIBCMINI`, `CPUFLAGS` and `CFLAGS` can be overridden.
The executable is ignored by Git; the source and build instructions are
versioned. Rebuild with `make -C rt68ice/midiin clean build` after changing
compiler settings.

Copy `MIDIIN.TOS` to the SD card, or transfer it using your existing ZMODEM
setup, then run it from EmuTOS. This is a TOS executable, not an RT68 monitor
image: do not upload it directly with `serial_load.py`. The `deploy` target
copies it to `DEPLOY_PATH` (the existing Hatari APPS directory by default).

Connect the music keyboard's MIDI OUT to RT68ICE MIDI IN and play/release
notes. Input should appear, for example:

```text
90 3C 64 3C 00 FE
```

This is channel-1 Note On for middle C at velocity 100, followed by a
velocity-zero release using running status, then Active Sensing. Actual
channels/velocities depend on the keyboard. `FE` (Active Sensing) and `F8`
(MIDI Clock) can arrive without keys being pressed. This is a raw byte dump,
not a MIDI message decoder.

| Console key | Action |
| --- | --- |
| `s` | Show the received-byte count as eight hexadecimal digits |
| `e` or Esc | Exit without consuming another pending MIDI byte |

Use the computer keyboard or serial console for these commands, not the
music keyboard. Output uses CRLF. The program does not filter realtime bytes
or clear the OS input queue; data already queued before launch is displayed.

## Validation and limits

The 68000 libcmini build passes with `-Wall -Wextra -Werror`. On
2026-12-13, the user confirmed MIDIIN.TOS works on EmuTOS with the new
level-2 MIDI receive driver. This validates basic BIOS input reception;
individual controls and longer stress/reset checks were not separately
reported. Check increasing
byte counts, Note On/release messages and exit, then repeat alongside MIDI
OUT playback and after warm reset. The monitor polling and level-2 interrupt
tests already received keyboard data; this application tests the BIOS path.

Console output can be slower than incoming MIDI. The OS queue can overflow,
so the displayed count is the number of bytes this program consumed, not a
lossless wire count or a UART error/overflow counter. The default RT68ICE
MIDI IOREC has 128 bytes (127 usable); applications must consume input often.
