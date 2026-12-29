/* SPDX-License-Identifier: GPL-3.0-or-later
   Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
   Wechselt zwischen zwei Aufgaben. Wie taskswitch.S von Circle, nur ohne die Register, die unter Linux dem Kern
   oder der Bibliothek gehören (Zeiger auf den Faden, FPEXC) */
	.text
	.globl	TaskSwitch
#if AARCH == 32
	.arm
TaskSwitch:
	vmrs	r3, fpscr
	add	r0, r0, #8
	stmia	r0!, {r3-r12}
	str	sp, [r0], #4
	str	lr, [r0], #4
	vstmia	r0!, {d0-d15}
	add	r2, r1, #8
	ldmia	r2!, {r3-r12}
	ldr	sp, [r2], #4
	ldr	lr, [r2], #4
	vldmia	r2!, {d0-d15}
	vmsr	fpscr, r3
	ldr	r0, [r1]
	bx	lr
#else
TaskSwitch:
	add	x0, x0, #32
	stp	x19, x20, [x0], #16
	stp	x21, x22, [x0], #16
	stp	x23, x24, [x0], #16
	stp	x25, x26, [x0], #16
	stp	x27, x28, [x0], #16
	mov	x2, sp
	stp	x29, x30, [x0], #16
	str	x2, [x0], #8
	stp	d8, d9, [x0], #16
	stp	d10, d11, [x0], #16
	stp	d12, d13, [x0], #16
	stp	d14, d15, [x0], #16
	mrs	x2, fpcr
	mrs	x3, fpsr
	stp	x2, x3, [x0]
	ldr	x0, [x1]
	add	x1, x1, #32
	ldp	x19, x20, [x1], #16
	ldp	x21, x22, [x1], #16
	ldp	x23, x24, [x1], #16
	ldp	x25, x26, [x1], #16
	ldp	x27, x28, [x1], #16
	ldp	x29, x30, [x1], #16
	ldr	x2, [x1], #8
	mov	sp, x2
	ldp	d8, d9, [x1], #16
	ldp	d10, d11, [x1], #16
	ldp	d12, d13, [x1], #16
	ldp	d14, d15, [x1], #16
	ldp	x2, x3, [x1]
	msr	fpcr, x2
	msr	fpsr, x3
	ret
#endif
	.section .note.GNU-stack,"",%progbits
