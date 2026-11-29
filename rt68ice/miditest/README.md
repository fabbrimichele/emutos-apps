# MIDITEST.TOS

A 68000 C test using TOS BIOS MIDI output, with an additional XBIOS `Midiws()`
tone test. It accesses no UART registers and leaves the console UART alone.
Requires the MIDI-enabled RT68ICE FPGA, an EmuTOS image with the MIDI OUT
driver, and the SN7407N MIDI OUT interface connected to the receiver's MIDI IN.
It also uses standard TOS calls and can run on other TOS machines with MIDI OUT.

## Build and transfer

```sh
make -C rt68ice/miditest
make -C rt68ice/miditest send-setting-port
```

The second command transfers `MIDITEST.TOS` using ZMODEM, not the ROM monitor
loader. First start the ZMODEM receiver on EmuTOS; close the host serial
terminal before sending. Defaults are `/dev/ttyACM0`, 57600 baud, 8N1.
Alternatively copy the executable to the SD card. Run `MIDITEST.TOS` from TOS.

## Menu

| Key | Action |
| --- | --- |
| 1 / 2 | One-second A4 tone, MT-32 channel 2 / GM channel 1 |
| 3 / 4 | C-major scale, MT-32 channel 2 / GM channel 1 |
| 5 | MT-32 A4 using XBIOS `Midiws()` |
| d | Percussion on channel 10 |
| p | Sustain off, All Notes Off and All Sound Off on all 16 channels |
| s | MIDI output readiness |
| e / Esc | Panic and exit |

Esc during a note or gap stops playback and returns to the menu; a sounding
note receives an explicit Note Off. Timing uses the TOS 200 Hz system clock.
Other keys pressed during playback are discarded. Program, volume, expression
and sustain settings are changed and are not restored. No SysEx reset or
synth-mode switch is sent: choose MT-32 or SoundFont mode on the MT32-pi.

MIDI output is `Bconout(3, byte)`; its readiness is **`Bcostat(4)`**, because
TOS swaps the MIDI/keyboard output-status vectors. `Bconstat(3)` describes
MIDI **input** and is not an output readiness check. `Midiws(2, buffer)` sends
three bytes (the count is length minus one).

A two-second readiness timeout catches a missing driver before transmission.
BIOS output and `Midiws()` themselves are blocking services. No receiver
acknowledgement exists; audible output is the hardware check. MIDI IN and
direct Atari ACIA register access are outside this test.

## Validation

The 68000 libcmini build passes with `-Wall -Wextra`. Temporary host checks
with BIOS/XBIOS stubs matched all 514 transmitted bytes across the menu,
including the `Midiws()` tone and panic on exit. They also checked Esc
cancellation with an explicit Note Off and unavailable-output timeout.
On 2026-11-29, the user confirmed the tests work on hardware with the new
EmuTOS driver, including BIOS output and XBIOS `Midiws()`. A subsequent
carriage-return fix for the cursor position was rebuilt successfully; that
display adjustment has not yet been confirmed on hardware.
