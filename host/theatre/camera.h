#ifndef HOST_THEATRE_CAMERA_H
#define HOST_THEATRE_CAMERA_H

#include <stdint.h>

/* Theatre mode's cameras: orbit round a machine, free flight, and the zoom. World units are the game's (y is
 * down), angles radians. No game or SDL here (tests/theatre_test.c). */

typedef enum TheatreCamMode {
    THEATRE_CAM_PLAYER = 0,
    THEATRE_CAM_ORBIT,
    THEATRE_CAM_FREE,
    THEATRE_CAM_MODES
} TheatreCamMode;

#define THEATRE_ZOOM_MIN 0.75
#define THEATRE_ZOOM_MAX 6.0

/* What a viewer chooses: enough to draw the same picture again (a clip keeps one per picture). */
typedef struct TheatreCam {
    TheatreCamMode mode;
    int target;                       /* orbit: the machine's slot */
    double yaw, pitch, dist, lift;    /* orbit: about the target's root raised by lift */
    double pos[3], fyaw, fpitch;      /* free */
    double zoom;
} TheatreCam;

/* What a camera remembers from picture to picture. */
typedef struct TheatreCamFollow {
    double c[3];            /* the eased point the orbit looks at */
    int valid;
    double shown_dist;      /* the distance the walls allow, eased (< 0: none yet) */
    double hold;            /* time left before easing out again */
} TheatreCamFollow;

void TheatreCam_Reset(TheatreCam *c);
void TheatreCam_FollowReset(TheatreCamFollow *f);

/* Starts an orbit round a target standing at `root`, seen from `eye`. From the player's chase camera the view
 * starts as it was; from any other camera, and when the chase camera is far off (a mission's opening shot),
 * from a little above at a distance that shows the machine. */
void TheatreCam_OrbitFrom(TheatreCam *c, TheatreCamFollow *f, int target, const double root[3], const double eye[3]);
void TheatreCam_FreeFrom(TheatreCam *c, const double eye[3], const double at[3]);

/* Moves by the sticks (-1..1) and the shoulder buttons over dt seconds. */
void TheatreCam_Move(TheatreCam *c, double lx, double ly, double rx, double ry, int down, int up, double dt);

/* The orbit's eye and look-at point; root NULL = the target is gone (stays where it was). speed: the
 * playhead's, in ticks per tick of time. */
void TheatreCam_Orbit(const TheatreCam *c, TheatreCamFollow *f, const double *root, double dt, double speed,
                      double eye[3], double at[3]);
/* Keeps the eye on the near side of a wall that lets a line from `at` go `allowed` units (< 0: no wall). */
void TheatreCam_Walls(TheatreCamFollow *f, double allowed, double dt, double eye[3], const double at[3]);
void TheatreCam_Free(const TheatreCam *c, double eye[3], double at[3]);

/* The eye and look-at point as the game's camera (eye x y z 0, point x y z 0), inside its 16-bit world. */
void TheatreCam_ToGame(const double eye[3], const double at[3], int16_t out[8]);

/* Between two cameras of a clip's track. */
void TheatreCam_Mix(const TheatreCam *a, const TheatreCam *b, double f, TheatreCam *out);

double TheatreCam_Clamp(double v, double lo, double hi);

#endif /* HOST_THEATRE_CAMERA_H */
