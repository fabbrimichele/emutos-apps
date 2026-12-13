PREFIX ?= m68k-atari-mint
CC := $(PREFIX)-gcc
LIBCMINI ?= /usr/libcmini/lib
CPPFLAGS += -I$(LIBCMINI)/../include
CFLAGS ?= -O2 -Wall -Wextra -std=c99
CPUFLAGS ?= -m68000
DEPLOY_PATH ?= /home/michele/hatari/Harddisk/APPS

.PHONY: all build clean deploy
all: build
build: MIDIIN.TOS

MIDIIN.TOS: midiin.c Makefile
	$(CC) $(CPPFLAGS) $(CPUFLAGS) $(CFLAGS) -nostdlib $(LIBCMINI)/crt0.o $< -o $@ -s -L$(LIBCMINI) -lcmini -lgcc

clean:
	rm -f MIDIIN.TOS

deploy: build
	cp MIDIIN.TOS "$(DEPLOY_PATH)/"
