PREFIX ?= m68k-atari-mint
CC := $(PREFIX)-gcc
LIBCMINI ?= /usr/libcmini/lib
CPPFLAGS += -I$(LIBCMINI)/../include
CFLAGS ?= -O2 -Wall -Wextra -std=c99
CPUFLAGS ?= -m68000
SERIAL_PORT ?= /dev/ttyACM0
SERIAL_BAUD ?= 57600
DEPLOY_PATH ?= /home/michele/hatari/Harddisk/APPS
SZFLAGS ?= -b -e

.PHONY: all build clean deploy send send-setting-port
all: build
build: MIDITEST.TOS

MIDITEST.TOS: miditest.c Makefile
	$(CC) $(CPPFLAGS) $(CPUFLAGS) $(CFLAGS) -nostdlib $(LIBCMINI)/crt0.o $< -o $@ -s -L$(LIBCMINI) -lcmini -lgcc

clean:
	rm -f MIDITEST.TOS

deploy: build
	cp MIDITEST.TOS "$(DEPLOY_PATH)/"

send: build
	@echo "Start a ZMODEM receiver on the target first; remove any old MIDITEST.TOS."
	sz $(SZFLAGS) MIDITEST.TOS > "$(SERIAL_PORT)" < "$(SERIAL_PORT)"

send-setting-port: build
	stty -F "$(SERIAL_PORT)" raw -echo $(SERIAL_BAUD) cs8 -parenb -cstopb clocal cread -crtscts -ixon -ixoff
	$(MAKE) send
