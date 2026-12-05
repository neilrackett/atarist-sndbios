/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SNDBIOS - minimal Falcon sound XBIOS for STE/TT DMA sound
 * Copyright (c) 2026 Neil Rackett
 *
 * Implements XBIOS 128-141 on top of the STE/Mega STE/TT 8-bit DMA sound
 * hardware: enough for usound based software (ScummVM, SDL 1.2).
 */

#include <stdint.h>
#include <mint/osbind.h>
#include <mint/falcon.h>
#include <mint/basepage.h>

#define C__SND		0x5F534E44L	/* '_SND' */
#define XBRA_MAGIC	0x58425241L	/* 'XBRA' */
#define XBRA_ID		0x536E6442L	/* 'SndB' */

/* STE/TT DMA sound registers (bytes at odd addresses, 24-bit pointers) */
#define DMA_CTRL	(*(volatile uint8_t *)0xFFFF8901L)
#define DMA_MODE	(*(volatile uint8_t *)0xFFFF8921L)
#define DMA_BASE	((volatile uint8_t *)0xFFFF8903L)
#define DMA_COUNT	((volatile uint8_t *)0xFFFF8909L)
#define DMA_END		((volatile uint8_t *)0xFFFF890FL)
#define DMA_MAX_ADDR	0x00FFFFFEUL	/* no DMA from TT-RAM */
#define MODE_MONO_BIT	0x80
#define MODE_RATE_MASK	0x03
#define CTRL_PLAY_MASK	(SB_PLA_ENA | SB_PLA_RPT)

extern long sndb_old __asm__("sndb_old");
extern void sndb_trap(void) __asm__("sndb_trap");
int32_t sndb_dispatch(const int16_t *a) __asm__("sndb_dispatch");
void sndb_main(const BASEPAGE *bp) __asm__("sndb_main");

static struct {
	int16_t locked;
	int16_t gpio;
	int16_t cmd[SETPRESCALE];	/* Soundcmd() LTATTEN..ADCINPUT shadows */
} xs;

static long snd_cookie;

/* ------------------------------------------------------------------------ */

static void set_addr(volatile uint8_t *reg, uint32_t addr)
{
	reg[0] = addr >> 16;
	reg[2] = addr >> 8;
	reg[4] = addr;
}

static uint32_t get_addr(const volatile uint8_t *reg)
{
	return ((uint32_t)reg[0] << 16) | ((uint16_t)reg[2] << 8) | reg[4];
}

static uint32_t arg_l(const int16_t *a)
{
	return ((uint32_t)(uint16_t)a[0] << 16) | (uint16_t)a[1];
}

static int32_t soundcmd(int16_t mode, int16_t data)
{
	if (mode == SETPRESCALE) {
		if (data != SND_INQUIRE)
			DMA_MODE = (DMA_MODE & ~MODE_RATE_MASK) | (data & MODE_RATE_MASK);
		return DMA_MODE & MODE_RATE_MASK;
	}
	if ((uint16_t)mode > ADCINPUT)
		return 0;
	if (data != SND_INQUIRE)
		xs.cmd[mode] = data;
	return xs.cmd[mode];
}

static int32_t setbuffer(int16_t reg, uint32_t begin, uint32_t end)
{
	if (reg != SR_PLAY || begin >= end || end > DMA_MAX_ADDR)
		return -1;
	set_addr(DMA_BASE, begin);
	set_addr(DMA_END, end);
	return 0;
}

static int32_t setmode(int16_t mode)
{
	if (mode == MODE_STEREO8)
		DMA_MODE &= ~MODE_MONO_BIT;
	else if (mode == MODE_MONO)
		DMA_MODE |= MODE_MONO_BIT;
	else
		return -1;
	return 0;
}

static int32_t buffoper(int16_t mode)
{
	if (mode == SND_INQUIRE)
		return DMA_CTRL & CTRL_PLAY_MASK;
	DMA_CTRL = mode & CTRL_PLAY_MASK;
	return 0;
}

static int32_t devconnect(int16_t src, int16_t prescale)
{
	/* Falcon prescaler (98340 / (n + 1) Hz): use the nearest STE/TT rate */
	if (src == DMAPLAY && prescale != CLKOLD)
		soundcmd(SETPRESCALE, prescale <= CLK50K ? PRE160
			: prescale <= CLK20K ? PRE320
			: prescale <= CLK10K ? PRE640 : PRE1280);
	return 0;
}

static int32_t sndstatus(int16_t reset)
{
	if (reset == SND_RESET) {
		DMA_CTRL = 0;
		DMA_MODE &= ~MODE_MONO_BIT;
	}
	return 0;
}

static int32_t buffptr(int32_t *ptr)
{
	uint32_t addr;

	do
		addr = get_addr(DMA_COUNT);
	while (addr != get_addr(DMA_COUNT));
	ptr[0] = addr;
	ptr[1] = 0;
	return 0;
}

/* Called by sndb_trap for opcodes 128-141 only, in supervisor mode */
int32_t sndb_dispatch(const int16_t *a)
{
	switch (a[0]) {
	case 128:	/* Locksnd */
		if (xs.locked)
			return SNDLOCKED;
		xs.locked = 1;
		return 1;
	case 129:	/* Unlocksnd */
		if (!xs.locked)
			return SNDNOTLOCK;
		xs.locked = 0;
		return 0;
	case 130:	return soundcmd(a[1], a[2]);
	case 131:	return setbuffer(a[1], arg_l(a + 2), arg_l(a + 4));
	case 132:	return setmode(a[1]);
	case 136:	return buffoper(a[1]);
	case 138:	/* Gpio */
		if (a[1] == GPIO_WRITE)
			xs.gpio = a[2];
		return xs.gpio;
	case 139:	return devconnect(a[1], a[4]);
	case 140:	return sndstatus(a[1]);
	case 141:	return buffptr((int32_t *)arg_l(a + 1));
	default:	/* Settracks, Setmontracks, Setinterrupt, Dsptristate */
		return 0;	/* DMA end of frame is hardwired to Timer A & GPIP7 */
	}
}

/* ------------------------------------------------------------------------ */

/* Supervisor: read _SND, return 1 if already in the XBIOS XBRA chain */
static long probe(void)
{
	const long *jar = *(const long **)0x5A0L;
	const long *h;

	for (; jar && *jar; jar += 2)
		if (*jar == C__SND)
			snd_cookie = jar[1];

	for (h = *(const long **)0xB8L; h && h[-3] == XBRA_MAGIC; h = (const long *)h[-1])
		if (h[-2] == XBRA_ID)
			return 1;
	return 0;
}

void sndb_main(const BASEPAGE *bp)
{
	if (Supexec(probe)) {
		(void)Cconws("SNDBIOS already installed\r\n");
		Pterm0();
	}
	if ((snd_cookie & (SND_8BIT | SND_16BIT)) != SND_8BIT) {
		(void)Cconws("SNDBIOS needs STE/TT DMA sound, not installed\r\n");
		Pterm0();
	}

	sndb_old = (long)Setexc(VEC_XBIOS, -1L);
	(void)Setexc(VEC_XBIOS, sndb_trap);
	(void)Cconws("SNDBIOS 0.1: Falcon sound XBIOS for STE/TT DMA sound\r\n");
	Ptermres(256 + bp->p_tlen + bp->p_dlen + bp->p_blen, 0);
}
