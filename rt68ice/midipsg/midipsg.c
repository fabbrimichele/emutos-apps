#include <gem.h>
#include <osbind.h>
#include <stdio.h>
#include "synth.h"

static short window_handle, workstation;
static unsigned char saved_mixer;

void psg_write(unsigned char reg, unsigned char value)
{
    (void)Giaccess(value, (short)(reg | 0x80));
}

static void line(short x, short y, const char *text)
{
    v_gtext(workstation, x, y, text);
}

static void contents(short x, short y, short w, short h)
{
    static const char *names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    char text[96];
    short area[4];
    unsigned int i;
    area[0] = x; area[1] = y;
    area[2] = x + w - 1; area[3] = y + h - 1;
    vsf_interior(workstation, 1);
    vsf_color(workstation, 0);
    v_bar(workstation, area);
    vst_color(workstation, 1);
    x += 8; y += 16;
    line(x, y, "MIDI IN -> YM2149: 3 voices, all MIDI channels"); y += 20;
    sprintf(text, "Bytes: %lu   Note events: %lu", midi_bytes, note_events);
    line(x, y, text); y += 20;
    for (i = 0; i < VOICE_COUNT; ++i) {
        const struct voice *v = &voices[i];
        if (v->active)
            sprintf(text, "%c: ch %u  %-2s%d  note %u  velocity %u%s", 'A' + (int)i,
                    (unsigned int)v->channel + 1, names[v->note % 12], (int)v->note / 12 - 1,
                    (unsigned int)v->note, (unsigned int)v->velocity, v->held ? "" : " (sustain)");
        else sprintf(text, "%c: ---", 'A' + (int)i);
        line(x, y, text); y += 18;
    }
    line(x, y + 4, "Space: silence all notes   Esc / close: quit");
    line(x, y + 22, "Tone range: B0-G9; pitch bend and drums not modelled.");
}

static void redraw(void)
{
    short wx, wy, ww, wh, x, y, w, h, clip[4];
    wind_update(BEG_UPDATE);
    graf_mouse(M_OFF, 0L);
    wind_get(window_handle, WF_WORKXYWH, &wx, &wy, &ww, &wh);
    wind_get(window_handle, WF_FIRSTXYWH, &x, &y, &w, &h);
    while (w > 0 && h > 0) {
        short left = x > wx ? x : wx;
        short top = y > wy ? y : wy;
        short right = x + w < wx + ww ? x + w : wx + ww;
        short bottom = y + h < wy + wh ? y + h : wy + wh;
        if (right > left && bottom > top) {
            clip[0] = left; clip[1] = top; clip[2] = right - 1; clip[3] = bottom - 1;
            vs_clip(workstation, 1, clip);
            contents(wx, wy, ww, wh);
        }
        wind_get(window_handle, WF_NEXTXYWH, &x, &y, &w, &h);
    }
    vs_clip(workstation, 0, clip);
    graf_mouse(M_ON, 0L);
    wind_update(END_UPDATE);
}

int main(void)
{
    short cw, ch, bw, bh, desktop_x, desktop_y, desktop_w, desktop_h;
    short work_in[11], work_out[57], message[8], event, mx, my, buttons, shift, key, clicks;
    short x, y, w, h;
    unsigned int i, budget, frames = 0;
    int quit = 0, dirty = 1;
    if (appl_init() < 0) return 1;
    workstation = graf_handle(&cw, &ch, &bw, &bh);
    for (i = 0; i < 10; ++i) work_in[i] = 1;
    work_in[0] = (short)(Getrez() + 2);
    work_in[10] = 2;
    v_opnvwk(work_in, &workstation, work_out);
    if (!workstation) { appl_exit(); return 1; }
    wind_get(0, WF_WORKXYWH, &desktop_x, &desktop_y, &desktop_w, &desktop_h);
    w = desktop_w < 600 ? desktop_w : 600;
    h = desktop_h < 205 ? desktop_h : 205;
    x = desktop_x + (desktop_w - w) / 2;
    y = desktop_y + (desktop_h - h) / 2;
    window_handle = wind_create(NAME | CLOSER | MOVER, x, y, w, h);
    if (window_handle < 0) {
        form_alert(1, "[3][Cannot create MIDI PSG window][OK]");
        v_clsvwk(workstation); appl_exit(); return 1;
    }
    wind_set_str(window_handle, WF_NAME, "MIDI PSG - BIOS MIDI / XBIOS sound");
    wind_open(window_handle, x, y, w, h);
    graf_mouse(ARROW, 0L);
    Dosound(0L);
    saved_mixer = (unsigned char)Giaccess(0, 7);
    synth_init();
    /* Preserve PSG port-direction bits; enable tones and disable noise. */
    psg_write(7, (unsigned char)((saved_mixer & 0xc0) | 0x38));
    while (!quit) {
        for (budget = 0; budget < 512 && Bconstat(3); ++budget) {
            synth_byte((unsigned char)Bconin(3));
            dirty = 1;
        }
        event = evnt_multi(MU_MESAG | MU_KEYBD | MU_TIMER,
                           1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                           message, 5L, &mx, &my, &buttons, &shift, &key, &clicks);
        if (event & MU_KEYBD) {
            Dosound(0L); /* Cancel the OS key-click sound sequence. */
            psg_write(7, (unsigned char)((saved_mixer & 0xc0) | 0x38));
            if ((key & 0xff) == 27) quit = 1;
            if ((key & 0xff) == ' ') synth_panic();
            else synth_refresh();
            dirty = 1;
        }
        if ((event & MU_MESAG) && message[3] == window_handle) {
            switch (message[0]) {
            case WM_CLOSED: quit = 1; break;
            case WM_TOPPED: wind_set(window_handle, WF_TOP, 0, 0, 0, 0); dirty = 1; break;
            case WM_MOVED:
                wind_set(window_handle, WF_CURRXYWH, message[4], message[5], message[6], message[7]);
                dirty = 1; break;
            case WM_REDRAW: dirty = 1; frames = 20; break;
            }
        }
        if (++frames >= 20) {
            if (dirty && !quit) redraw();
            frames = 0; dirty = 0;
        }
    }
    Dosound(0L);
    synth_panic();
    psg_write(7, saved_mixer);
    wind_close(window_handle);
    wind_delete(window_handle);
    v_clsvwk(workstation);
    appl_exit();
    return 0;
}
