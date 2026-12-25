#ifndef HOST_HOST_H
#define HOST_HOST_H

#include <stdint.h>

#include "host/disc_fs.h"
#include "host/shot.h"

/* Host interface shared by psyq/, backend/, and game code. */

const char *Host_ExeDir(void);
const char *Host_DataDir(void);
int Host_IsPortable(void);
void Host_SetPortable(int on);
int Host_IsHeadless(void);
void Host_PresentRgb32(const uint32_t *pixels, int w, int h);
int Host_PollCutsceneSkip(void);

void Host_DisplayOn(void);
void Host_VBlank(void);
void Host_CombatTickWait(void);
void Host_SubframeBegin(int fps_mode);
int Host_SubframeNext(int *out_num, int *out_den);
void Host_SubframeSync(void);
void Host_SubframeFinish(void);
void Host_ResetVBlankClock(void);
/* Theatre mode's pictures (host/theatre): events and pads without the soft reset; the display's picture shown,
 * paced to the frame rate setting; and the game's clocks started again after a session. */
void Host_TheatrePump(void);
void Host_TheatrePresent(int paced);
void Host_TheatreLeft(void);
unsigned long long Host_VBlankCount(void);
int Host_MoviesOn(void);
int Host_SkipStartupFmvs(void);
int Host_SkipStartupAll(void);
int Host_SoftResetConsumeSkipStartup(void);
int Host_CameraDistanceStep(void);
void Host_ApplyWindowConfig(void);
void Ac1_ApplyControlPreset(int analog);

#define AC_KEY_RS_UP       0x00010000u
#define AC_KEY_RS_DOWN     0x00020000u
#define AC_KEY_RS_LEFT     0x00040000u
#define AC_KEY_RS_RIGHT    0x00080000u
#define AC_KEY_RS_MASK     0x000F0000u
#define AC_KEY_LS_UP       0x00100000u
#define AC_KEY_LS_DOWN     0x00200000u
#define AC_KEY_LS_LEFT     0x00400000u
#define AC_KEY_LS_RIGHT    0x00800000u
#define AC_KEY_LS_MASK     0x00F00000u
#define AC_KEY_ANALOG_MASK (AC_KEY_RS_MASK | AC_KEY_LS_MASK)
#define AC_KEY_ALT_SHIFT   24u
#define AC_KEY_ALT_MASK    0x0F000000u
#define AC_KEY_PRI_MASK    0x00FFFFFFu

int Host_PadConnected(int port);
unsigned short Host_PadButtons(int port);
unsigned short Host_PadRawButtons(int port);
unsigned int Host_PadLeftStick(int port);
unsigned int Host_PadRightStick(int port);
unsigned int Host_PadStickBindMask(int port, int stick);
void Host_PadStickAxes(int port, int stick, int *out_x, int *out_y);
void Host_InputResetLogBudget(void);

int Host_CardLoad(int port, unsigned char *buf, int size);
int Host_CardStore(int port, const unsigned char *buf, int size);

void Host_Log(const char *fmt, ...);
const char *Host_LogPath(void);
void Host_LogSyncConfig(void);
int Host_DiagInput(void);
int Host_DiagCollision(void);
void Host_Quit(const char *why);

#endif /* HOST_HOST_H */
