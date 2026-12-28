// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Ersatz für die gleichnamige Datei von Circle, wenn TafflynOS auf einem Linux-Kern läuft
// Hier gibt es keine Unterbrechungen: Alles läuft in einem Faden, darum ist jeder Abschnitt von selbst unteilbar
#ifndef _circle_synchronize_h
#define _circle_synchronize_h
#include <circle/macros.h>
#include <circle/types.h>
#define TASK_LEVEL 0
#define IRQ_LEVEL 1
#define FIQ_LEVEL 2
#define DATA_CACHE_LINE_LENGTH_MIN 64
#define DATA_CACHE_LINE_LENGTH_MAX 64
#define CACHE_ALIGN ALIGN (DATA_CACHE_LINE_LENGTH_MAX)
#define CACHE_ALIGN_SIZE(type, num) (((((num) * sizeof (type) - 1) | (DATA_CACHE_LINE_LENGTH_MAX - 1)) + 1) / sizeof (type))
#define IS_CACHE_ALIGNED(ptr, size) TRUE
#define DMA_BUFFER(type, name, num) type name[CACHE_ALIGN_SIZE (type, num)] CACHE_ALIGN
#ifdef __cplusplus
extern "C" {
#endif
static inline unsigned CurrentExecutionLevel (void) { return TASK_LEVEL; }
static inline void EnterCritical (unsigned nLevel) { (void) nLevel; }
static inline void LeaveCritical (void) {}
#ifdef __cplusplus
}
static inline void EnterCritical (void) {}
#endif
#define EnableIRQs() ((void) 0)
#define DisableIRQs() ((void) 0)
#define EnableInterrupts() ((void) 0)
#define DisableInterrupts() ((void) 0)
#define EnableFIQs() ((void) 0)
#define DisableFIQs() ((void) 0)
#define CompilerBarrier() asm volatile ("" ::: "memory")
#define DataSyncBarrier() CompilerBarrier ()
#define DataMemBarrier() CompilerBarrier ()
#define InstructionSyncBarrier() CompilerBarrier ()
#define InstructionMemBarrier() CompilerBarrier ()
#define PeripheralEntry() ((void) 0)
#define PeripheralExit() ((void) 0)
#endif
