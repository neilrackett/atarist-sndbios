/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SNDBIOS - minimal Falcon sound XBIOS for STE/TT DMA sound
 * Copyright (c) 2026 Neil Rackett
 *
 * Startup code and trap #14 (XBIOS) handler.
 */

	.text
	.globl	_start
_start:
	move.l	4(%sp),%a0		/* basepage */
	move.l	24(%a0),%a1		/* p_bbase */
	move.l	28(%a0),%d0		/* p_blen */
	bra.s	2f
1:	clr.b	(%a1)+
2:	subq.l	#1,%d0
	bcc.s	1b
	move.l	%a0,-(%sp)
	jsr	sndb_main		/* never returns */

/* XBRA header, immediately before the handler */
	.balign	2
	.globl	sndb_old
	.globl	sndb_trap
	.ascii	"XBRASndB"
sndb_old:
	.long	0
sndb_trap:
	move.l	%usp,%a0
	btst	#5,(%sp)		/* called from supervisor mode? */
	beq.s	1f
	lea	6(%sp),%a0
	tst.w	0x59e:w			/* _longframe: 68010+ exception frame */
	beq.s	1f
	addq.l	#2,%a0
1:	move.w	(%a0),%d0
	sub.w	#128,%d0
	cmp.w	#141-128,%d0
	bhi.s	2f			/* not a sound call (128-141) */
	move.l	%a0,-(%sp)
	jsr	sndb_dispatch
	addq.l	#4,%sp
	rte
2:	move.l	sndb_old(%pc),-(%sp)
	rts
