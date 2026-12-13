/* MIDI IN BIOS test. GPL-2.0-or-later. */
#include <osbind.h>

static void hex_byte(unsigned char b)
{
    static const char digits[] = "0123456789ABCDEF";
    (void)Bconout(2, digits[b >> 4]);
    (void)Bconout(2, digits[b & 15]);
}

static void hex_long(unsigned long value)
{
    hex_byte((unsigned char)(value >> 24));
    hex_byte((unsigned char)(value >> 16));
    hex_byte((unsigned char)(value >> 8));
    hex_byte((unsigned char)value);
}

int main(void)
{
    unsigned long count = 0;
    unsigned int column = 0;
    int done = 0;

    (void)Cconws("\r\nMIDI IN via BIOS Bconstat(3)/Bconin(3)\r\n"
           "Play keyboard notes. s=count; e/ESC=exit. No MIDI echo.\r\n");
    while (!done)
    {
        if (Cconis())
        {
            unsigned char key = (unsigned char)Cnecin();
            if (key == 27 || key == 'e')
                done = 1;
            else if (key == 's')
            {
                (void)Cconws("\r\nBytes=$");
                hex_long(count);
                (void)Cconws("\r\n");
                column = 0;
            }
        }
        if (!done && Bconstat(3))
        {
            unsigned char byte = (unsigned char)Bconin(3);
            hex_byte(byte);
            (void)Bconout(2, ' ');
            count++;
            if (++column == 16)
            {
                (void)Cconws("\r\n");
                column = 0;
            }
        }
    }
    (void)Cconws("\r\nMIDI input test finished.\r\n");
    return 0;
}
