/* SPDX-License-Identifier: GPL-3.0-or-later
   Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
   Erste Befehle auf dem Allwinner H616. Er startet mit 64 Bit, TafflynOS läuft hier aber mit 32 Bit wie auf dem H3: derselbe Unterbau, und
   Zeiger brauchen halb so viel Platz. U-Boot springt hierher wie zu einem Linux-Kern (Kopf wie in Documentation/arch/arm64/booting.rst),
   x0 zeigt auf die Beschreibung der Platine. Danach geht es in start.S weiter, 256 Bytes hinter dem Anfang */
	.arch	armv8-a
	.text
	b	1f
	.long	0
	.quad	0			// liegt genau dort, wohin die Datei gehört
	.quad	0x1000000		// so viel Platz mit allem, was beim Start leer ist
	.quad	8			// darf überall liegen
	.quad	0, 0, 0
	.ascii	"ARM\x64"
	.long	0
1:	msr	daifset, #15
	mrs	x1, CurrentEL
	cmp	x1, #8
	b.ne	.				// U-Boot läuft auf dem H616 immer in EL2, der Wächter startet sonst neu
	mov	x2, x0
	msr	hcr_el2, xzr			// darunter 32 Bit
	mov	x1, #3
	msr	cnthctl_el2, x1			// die Uhr für uns freigeben
	msr	cntvoff_el2, xzr
	mov	x1, #0x33ff
	msr	cptr_el2, x1			// Gleitkomma erlaubt
	msr	hstr_el2, xzr
	msr	vttbr_el2, xzr
	mrs	x1, midr_el1
	msr	vpidr_el2, x1
	mrs	x1, mpidr_el1
	msr	vmpidr_el2, x1
	mrs	x1, pmcr_el0
	ubfx	x1, x1, #11, #5
	msr	mdcr_el2, x1			// der Taktzähler gehört auch uns
	ldr	w1, =0x00c50078
	msr	sctlr_el1, x1
	ic	iallu
	tlbi	alle1
	dsb	sy
	adr	x1, 1b
	and	x1, x1, #~0xff
	add	x1, x1, #0x100
	msr	elr_el2, x1
	mov	x1, #0x1d3			// 32 Bit, SVC, Unterbrechungen aus
	msr	spsr_el2, x1
	isb
	eret
	.ltorg
	.org	0x100
