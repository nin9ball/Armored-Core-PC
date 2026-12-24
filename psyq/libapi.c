#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/host.h"
#include "host/sio_lan.h"
#include "psyq/libapi.h"
#include "psyq/libpress.h"
#include "psyq/ps1mem.h"
#include "psyq/psyq_log.h"

#define MAX_EVENTS 64

typedef struct {
    int used;
    int enabled;
    int pending;
    unsigned long desc;
    long spec;
    long mode;
    void (*func)(void);
} BiosEvent;

static BiosEvent g_events[MAX_EVENTS];
static unsigned char *g_pad_buf[2];
static long g_pad_siz[2];
static int g_pad_started;
unsigned short (*Psyq_PadFilter)(int port, unsigned short held);
static unsigned long g_rcnt_base[4];

int EnterCriticalSection(void) { return 1; }
void ExitCriticalSection(void) {}
void FlushCache(void) {}

int OpenEvent(unsigned long desc, long spec, long mode, void (*func)(void)) {
    int i;
    PSYQ_LOG("0x%lX, 0x%lX, 0x%lX, %p", desc, spec, mode, (void *)func);
    for (i = 0; i < MAX_EVENTS; i++) {
        if (!g_events[i].used) {
            g_events[i].used = 1;
            g_events[i].enabled = 0;
            g_events[i].pending = 0;
            g_events[i].desc = desc;
            g_events[i].spec = spec;
            g_events[i].mode = mode;
            g_events[i].func = func;
            return i + 1;
        }
    }
    return -1;
}

int CloseEvent(int event) {
    int i = event - 1;
    if (i < 0 || i >= MAX_EVENTS) {
        return 0;
    }
    memset(&g_events[i], 0, sizeof(g_events[i]));
    return 1;
}

int EnableEvent(int event) {
    int i = event - 1;
    if (i < 0 || i >= MAX_EVENTS) {
        return 0;
    }
    g_events[i].enabled = 1;
    return 1;
}

int DisableEvent(int event) {
    int i = event - 1;
    if (i < 0 || i >= MAX_EVENTS) {
        return 0;
    }
    g_events[i].enabled = 0;
    return 1;
}

int TestEvent(int event) {
    int i = event - 1;
    Host_SioPoll(0);
    if (i < 0 || i >= MAX_EVENTS || !g_events[i].used) {
        return 0;
    }
    if (g_events[i].pending) {
        g_events[i].pending = 0;
        return 1;
    }
    return 0;
}

int WaitEvent(int event) {
    return TestEvent(event);
}

void DeliverEvent(unsigned long ev1, long ev2) {
    int i;
    for (i = 0; i < MAX_EVENTS; i++) {
        if (g_events[i].used && g_events[i].enabled && g_events[i].desc == ev1 && g_events[i].spec == ev2) {
            if (g_events[i].func && (g_events[i].mode & 0x1000)) {
                g_events[i].func();
            } else {
                g_events[i].pending = 1;
            }
        }
    }
}

void Psyq_ApiReset(void) {
    memset(g_events, 0, sizeof(g_events));
    memset(g_pad_buf, 0, sizeof(g_pad_buf));
    memset(g_pad_siz, 0, sizeof(g_pad_siz));
    g_pad_started = 0;
    memset(g_rcnt_base, 0, sizeof(g_rcnt_base));
}

void Psyq_FireVBlankEvents(void) {
    /* Refresh InitPAD receive buffers in PS1 active-low digital format. */
    if (g_pad_started) {
        int p;
        for (p = 0; p < 2; p++) {
            unsigned char *b = g_pad_buf[p];
            if (!b || g_pad_siz[p] < 4) {
                continue;
            }
            if (Host_PadConnected(p)) {
                unsigned short held = Host_PadButtons(p);
                unsigned short active_low;
                if (Psyq_PadFilter) {
                    held = Psyq_PadFilter(p, held);
                }
                active_low = (unsigned short)~held;
                b[0] = 0x00;
                b[1] = 0x41; /* standard digital pad */
                b[2] = (unsigned char)(active_low & 0xFFu);
                b[3] = (unsigned char)((active_low >> 8) & 0xFFu);
            } else {
                b[0] = 0xFF;
                b[1] = 0xFF;
                b[2] = 0xFF;
                b[3] = 0xFF;
            }
        }
    }
    /* Root counter 3 / VBlank event used by AC1 main (func_800167D0). */
    DeliverEvent(0xF2000003ul, 2);
}

int SetRCnt(unsigned long spec, unsigned short target, long mode) {
    (void)spec; (void)target; (void)mode;
    return 1;
}

int StartRCnt(unsigned long spec) {
    (void)spec;
    return 1;
}

unsigned long GetRCnt(unsigned long spec) {
    unsigned int idx = (unsigned int)(spec & 3u);
    g_rcnt_base[idx] = (g_rcnt_base[idx] + 100u) & 0xFFFFu;
    return g_rcnt_base[idx];
}

void InitPAD(unsigned char *buf1, long siz1, unsigned char *buf2, long siz2) {
    g_pad_buf[0] = buf1;
    g_pad_siz[0] = siz1;
    g_pad_buf[1] = buf2;
    g_pad_siz[1] = siz2;
    if (buf1 && siz1 > 0) memset(buf1, 0xFF, (size_t)siz1);
    if (buf2 && siz2 > 0) memset(buf2, 0xFF, (size_t)siz2);
}

void StartPAD(void) { g_pad_started = 1; }
void ChangeClearPAD(long val) { (void)val; }
void InitCARD(long val) { (void)val; }
long StartCARD(void) { return 1; }
long StopCARD(void) { return 1; }
void _bu_init(void) {}
long _card_clear(long chan) {
    (void)chan;
    DeliverEvent(0xF0000011ul, 4);
    return 1;
}

long AddDrv(void *dev) { (void)dev; return 0; }
long DelDrv(const char *name) { (void)name; return 0; }
long SysEnqIntRP(long priority, void *struc) { (void)priority; (void)struc; return 0; }
long SysDeqIntRP(long priority, void *struc) { (void)priority; (void)struc; return 0; }

void *DMACallback(int dma, void (*func)(void)) {
    if (dma == 1) {
        DecDCToutCallback(func);
    }
    return NULL;
}

/* Low-window bump/free allocator (2 MB in Ps1_Heap, sharing Ps1_Ram's 16 MB OT link window). */
typedef struct HeapHdr {
    size_t size;
    int used;
    struct HeapHdr *next;
} HeapHdr;

static HeapHdr *g_heap_head;

static void heap_init(void) {
    if (g_heap_head) {
        return;
    }
    g_heap_head = (HeapHdr *)Ps1_Heap;
    g_heap_head->size = PS1_HEAP_SIZE - sizeof(HeapHdr);
    g_heap_head->used = 0;
    g_heap_head->next = NULL;
}

void InitHeap2(void *addr, unsigned int size) {
    (void)addr; (void)size;
    g_heap_head = NULL;
    heap_init();
}

void *malloc2(unsigned int size) {
    HeapHdr *cur;
    size_t need = ((size_t)size + 15u) & ~(size_t)15u;
    if (need == 0) {
        need = 16u;
    }
    heap_init();
    for (cur = g_heap_head; cur != NULL; cur = cur->next) {
        if (!cur->used && cur->size >= need) {
            if (cur->size >= need + sizeof(HeapHdr) + 16u) {
                HeapHdr *split = (HeapHdr *)((unsigned char *)(cur + 1) + need);
                split->size = cur->size - need - sizeof(HeapHdr);
                split->used = 0;
                split->next = cur->next;
                cur->size = need;
                cur->next = split;
            }
            cur->used = 1;
            return (void *)(cur + 1);
        }
    }
    fprintf(stderr, "[libapi] malloc2(%u) out of low-window heap\n", size);
    return NULL;
}

void free2(void *ptr) {
    HeapHdr *hdr;
    HeapHdr *cur;
    if (!ptr) {
        return;
    }
    hdr = ((HeapHdr *)ptr) - 1;
    hdr->used = 0;
    for (cur = g_heap_head; cur != NULL && cur->next != NULL; ) {
        if (!cur->used && !cur->next->used) {
            cur->size += sizeof(HeapHdr) + cur->next->size;
            cur->next = cur->next->next;
        } else {
            cur = cur->next;
        }
    }
}
