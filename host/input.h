#ifndef HOST_INPUT_H
#define HOST_INPUT_H

#include <SDL3/SDL.h>

/* Multi-controller SDL3 input + keyboard mapping for PS1 digital pads. */

void Host_InputInit(int split_pads);
void Host_InputShutdown(void);
void Host_InputHandleEvent(const SDL_Event *ev);
void Host_InputPoll(int no_window);
int Host_InputAddPress(const char *spec, int theatre); /* theatre: pictures of a session, not vblanks */
unsigned long long Host_InputTheatrePressEnd(void); /* the picture after the last such press */
void Host_InputSetDeadzonePct(int pct);
void Host_InputSetAnalogCurve(int blended);
void Host_InputResetLogBudget(void);

#endif /* HOST_INPUT_H */
