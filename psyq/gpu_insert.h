#ifndef PSYQ_GPU_INSERT_H
#define PSYQ_GPU_INSERT_H

#include <stdint.h>

/* Host-owned primitives inside a DrawOTag walk (psyq/libgpu.c), for drawing that must sit at a
 * given depth of a game list without building packets in game memory. One pending insertion:
 * `fn` runs once, just before the packet or ordering-table entry whose address has the low 24
 * bits `at` is reached; the end function runs once, at the end of that same list. fn NULL (or
 * at 0) drops what is pending. */
void Psyq_GpuInsertBefore(uint32_t at, void (*fn)(void));
void Psyq_GpuInsertEnd(void (*fn)(void));
/* Called from such a function: GP0 words drawn now; the list's draw mode and texture window
 * (E1 / E2) are put back afterwards. */
void Psyq_GpuDrawPrims(const uint32_t *words, int count);

#endif /* PSYQ_GPU_INSERT_H */
