#ifndef PSYQ_LIBAPI_H
#define PSYQ_LIBAPI_H

#include "psyq_types.h"

#ifdef _WIN32
#define EnterCriticalSection Psyq_EnterCriticalSection
#define ExitCriticalSection Psyq_ExitCriticalSection
#endif

/* Minimal PS1 BIOS / libapi surface used by Armored Core's main executable. */

void Psyq_FireVBlankEvents(void);
void Psyq_ApiReset(void);
/* Host hook: pad `port`'s buttons (active high, reply bit order) as Psyq_FireVBlankEvents reads them,
 * once a VBlank; returns what the game gets. NULL: all of them. */
extern unsigned short (*Psyq_PadFilter)(int port, unsigned short held);

int EnterCriticalSection(void);
void ExitCriticalSection(void);
void FlushCache(void);

int OpenEvent(unsigned long desc, long spec, long mode, void (*func)(void));
int CloseEvent(int event);
int EnableEvent(int event);
int DisableEvent(int event);
int TestEvent(int event);
int WaitEvent(int event);
void DeliverEvent(unsigned long ev1, long ev2);

int SetRCnt(unsigned long spec, unsigned short target, long mode);
int StartRCnt(unsigned long spec);
unsigned long GetRCnt(unsigned long spec);

void InitPAD(unsigned char *buf1, long siz1, unsigned char *buf2, long siz2);
void StartPAD(void);
void ChangeClearPAD(long val);

void InitCARD(long val);
long StartCARD(void);
long StopCARD(void);
void _bu_init(void);
long _card_clear(long chan);

long AddDrv(void *dev);
long DelDrv(const char *name);
long SysEnqIntRP(long priority, void *struc);
long SysDeqIntRP(long priority, void *struc);
void *DMACallback(int dma, void (*func)(void));

void InitHeap2(void *addr, unsigned int size);
void *malloc2(unsigned int size);
void free2(void *ptr);

#endif /* PSYQ_LIBAPI_H */
