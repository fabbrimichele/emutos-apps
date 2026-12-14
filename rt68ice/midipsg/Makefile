PREFIX ?= m68k-atari-mint
CC := $(PREFIX)-gcc
HOSTCC ?= cc
LIBCMINI ?= /usr/libcmini/lib
CPPFLAGS += -I$(LIBCMINI)/../include
CPUFLAGS ?= -m68000 -msoft-float
CFLAGS ?= -O2 -Wall -Wextra -Werror -std=c99

.PHONY: all build check clean
all: build
build: MIDIPSG.PRG

MIDIPSG.PRG: midipsg.c synth.c synth.h periods.h Makefile
	$(CC) $(CPPFLAGS) $(CPUFLAGS) $(CFLAGS) -nostdlib $(LIBCMINI)/crt0.o midipsg.c synth.c -o $@ -s -L$(LIBCMINI) -lgem -lcmini -lgcc

check:
	$(HOSTCC) -std=c99 -O2 -Wall -Wextra -Werror -I. synth.c tests/synth_test.c -o /tmp/midipsg-synth-test
	/tmp/midipsg-synth-test

clean:
	$(RM) MIDIPSG.PRG
