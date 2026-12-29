// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Ersatz für die gleichnamige Datei von Circle, wenn TafflynOS auf einem Linux-Kern läuft
#ifndef _circle_memory_h
#define _circle_memory_h
#include <circle/sysconfig.h>
#include <circle/types.h>
#define HEAP_LOW 0
#define HEAP_HIGH 1
#define HEAP_ANY 2
#define HEAP_DMA30 HEAP_LOW
#define HEAP_BLOCK_ALIGN 64
class CMemorySystem
{
public:
	static CMemorySystem *Get (void);
	static void *HeapAllocate (size_t nSize, int nType);
	static void *HeapReAllocate (void *pBlock, size_t nSize);
	static void HeapFree (void *pBlock);
	size_t GetHeapFreeSpace (int nType) const;	// was der Kern noch hergeben könnte
	size_t GetMemSize (void) const;
};
#endif
