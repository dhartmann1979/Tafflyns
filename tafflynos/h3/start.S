/* SPDX-License-Identifier: GPL-3.0-or-later
   Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
   Erste Befehle auf dem Allwinner H3. U-Boot springt hierher wie zu einem Linux-Kern: r2 zeigt auf die Beschreibung der Platine,
   Zwischenspeicher und Speicherverwaltung sind aus, der Kern steht in HYP oder SVC */
	.arch	armv7ve
	.arch_extension sec
	.arch_extension virt
	.fpu	neon-vfpv4
	.arm
	.section .init, "ax"
	.globl	_start
#ifdef H616
	.incbin	"h3/o/start64.bin"
#endif
_start:
	cpsid	aif
	mov	r8, r2
	mrs	r0, cpsr
	and	r1, r0, #0x1f
	cmp	r1, #0x1a
	bne	1f
	/* Aus HYP heraus. Vorher die Uhr für uns freigeben */
	mrc	p15, 4, r1, c14, c1, 0
	orr	r1, r1, #3
	mcr	p15, 4, r1, c14, c1, 0
	mov	r1, #0
	mcrr	p15, 4, r1, r1, c14
	mcr	p15, 4, r1, c1, c1, 0		@ HCR
	mcr	p15, 4, r1, c1, c1, 2		@ HCPTR: Gleitkomma erlaubt
	mcr	p15, 4, r1, c1, c1, 3		@ HSTR
	mov	r0, #0x1df
	msr	spsr_cxsf, r0
	adr	r0, 1f
	msr	elr_hyp, r0
	eret
1:	cpsid	aif, #0x12
	ldr	sp, =stapel_irq
	cpsid	aif, #0x17
	ldr	sp, =stapel_not
	cpsid	aif, #0x1b
	ldr	sp, =stapel_not
	cpsid	aif, #0x1f
	ldr	sp, =stapel_haupt
	ldr	r0, =__bss_start__
	ldr	r1, =__bss_end__
	mov	r2, #0
2:	cmp	r0, r1
	strlo	r2, [r0], #4
	blo	2b
	/* Gleitkomma und NEON */
	mrc	p15, 0, r0, c1, c0, 2
	orr	r0, r0, #0xf00000
	mcr	p15, 0, r0, c1, c0, 2
	isb
	mov	r0, #0x40000000
	vmsr	fpexc, r0
	mov	r0, #0x02000000
	vmsr	fpscr, r0
	ldr	r0, =sprungtafel
	mcr	p15, 0, r0, c12, c0, 0
	mov	r0, r8
	bl	h3_speicher			@ legt die Tafel der Speicherverwaltung an
	/* Ohne SMP-Bit arbeiten die Zwischenspeicher des Cortex-A7 nicht */
	mrc	p15, 0, r1, c1, c0, 1
	tst	r1, #0x40
	orreq	r1, r1, #0x40
	mcreq	p15, 0, r1, c1, c0, 1
	mov	r1, #0
	mcr	p15, 0, r1, c8, c7, 0
	mcr	p15, 0, r1, c7, c5, 0
	mcr	p15, 0, r1, c7, c5, 6
	mcr	p15, 0, r1, c2, c0, 2
	orr	r0, r0, #0x4a
	mcr	p15, 0, r0, c2, c0, 0
	mov	r1, #1
	mcr	p15, 0, r1, c3, c0, 0
	dsb
	isb
	mrc	p15, 0, r0, c1, c0, 0
	ldr	r1, =0x30002002			@ AFE, TRE, V, A aus
	bic	r0, r0, r1
	ldr	r1, =0x1805			@ M, C, Z, I an
	orr	r0, r0, r1
	mcr	p15, 0, r0, c1, c0, 0
	dsb
	isb
	mov	r0, r8
	bl	h3_anfang			@ kehrt nicht zurück
3:	wfi
	b	3b

	.balign	32
sprungtafel:
	b	.
	ldr	pc, =undefiniert
	b	.
	ldr	pc, =befehl
	ldr	pc, =daten
	b	.
	ldr	pc, =unterbrechung
	b	.
	.ltorg

unterbrechung:
	sub	lr, lr, #4
	push	{r0-r4, r12, lr}
	mov	r4, sp
	bic	sp, sp, #7
	bl	h3_unterbrechung
	mov	sp, r4
	ldm	sp!, {r0-r4, r12, pc}^

	.macro	absturz art abzug
	sub	lr, lr, #\abzug
	push	{r0-r12, lr}
	mov	r0, #\art
	mov	r1, sp
	/* Stapel und Rücksprung dessen, der abgestürzt ist */
	cps	#0x1f
	mov	r2, sp
	mov	r3, lr
	cps	#0x17
	ldr	sp, =stapel_not2
	b	h3_absturz
	.endm
undefiniert:	absturz 0 4
befehl:		absturz 1 4
daten:		absturz 2 8
	.ltorg

	.bss
	.balign	16
	.space	4096
stapel_irq:
	.space	1024
stapel_not:
	.space	8192
stapel_not2:
	.space	0x40000
stapel_haupt:
