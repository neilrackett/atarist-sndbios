# SPDX-License-Identifier: GPL-3.0-or-later
# SNDBIOS - TOS 4.x XBIOS polyfill for STE/TT DMA sound
# Copyright (c) 2026 Neil Rackett
#
# Build: STCMD_NO_TTY=1 stcmd make

CC	= m68k-atari-mintelf-gcc
CFLAGS	= -m68000 -Os -fomit-frame-pointer -fno-reorder-functions \
	  --param=min-pagesize=0 -Wall -Wextra
LDFLAGS	= -nostdlib -nostartfiles -s
TARGET	= dist/SNDBIOS.PRG
SRCS	= src/start.S src/sndbios.c

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(SRCS) -lgcc

clean:
	rm -f $(TARGET)

.PHONY: clean
