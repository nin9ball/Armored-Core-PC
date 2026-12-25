#include <math.h>
#include <string.h>

#include "host/theatre/camera.h"

#define PI        3.14159265358979323846
#define WORLD     32000.0 /* the eye's limit in the 16-bit world */
#define WORLD_AT  32700.0 /* the look-at point's */
#define ORBIT_NEAR_START 700.0
#define ORBIT_FAR_START  2200.0 /* beyond it the start is a cutscene's wide shot, not the chase camera */
#define ORBIT_DEFAULT    1400.0

double TheatreCam_Clamp(double v, double lo, double hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

/* Forward from yaw and pitch: y is down, a positive pitch looks up. */
static void dir_of(double yaw, double pitch, double f[3]) {
    f[0] = sin(yaw) * cos(pitch);
    f[1] = -sin(pitch);
    f[2] = cos(yaw) * cos(pitch);
}

static void angles_of(const double d[3], double *yaw, double *pitch) {
    double h = sqrt(d[0] * d[0] + d[2] * d[2]);
    *yaw = atan2(d[0], d[2]);
    *pitch = atan2(-d[1], h > 1e-6 ? h : 1e-6);
}

static double length(const double d[3]) {
    return sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}

void TheatreCam_Reset(TheatreCam *c) {
    memset(c, 0, sizeof(*c));
    c->mode = THEATRE_CAM_PLAYER;
    c->pitch = -0.3;
    c->dist = ORBIT_DEFAULT;
    c->lift = 180;
    c->zoom = 1;
}

void TheatreCam_FollowReset(TheatreCamFollow *f) {
    memset(f, 0, sizeof(*f));
    f->shown_dist = -1;
}

void TheatreCam_OrbitFrom(TheatreCam *c, TheatreCamFollow *f, int target, const double root[3], const double eye[3]) {
    double d[3], dist, pitch;
    int i;

    for (i = 0; i < 3; i++) {
        d[i] = root[i] - (i == 1 ? c->lift : 0) - eye[i];
    }
    dist = length(d);
    angles_of(d, &c->yaw, &pitch);
    if (c->mode == THEATRE_CAM_PLAYER && target == 0 && dist <= ORBIT_FAR_START) {
        c->pitch = TheatreCam_Clamp(pitch, -1.35, 1.35);
        c->dist = dist < ORBIT_NEAR_START ? ORBIT_NEAR_START : dist;
    } else {
        c->pitch = -0.3;
        c->dist = ORBIT_DEFAULT;
    }
    c->target = target;
    c->mode = THEATRE_CAM_ORBIT;
    TheatreCam_FollowReset(f);
}

void TheatreCam_FreeFrom(TheatreCam *c, const double eye[3], const double at[3]) {
    double d[3];
    int i;

    for (i = 0; i < 3; i++) {
        c->pos[i] = eye[i];
        d[i] = at[i] - eye[i];
    }
    angles_of(d, &c->fyaw, &c->fpitch);
    c->fpitch = TheatreCam_Clamp(c->fpitch, -1.4, 1.4);
    c->mode = THEATRE_CAM_FREE;
}

void TheatreCam_Move(TheatreCam *c, double lx, double ly, double rx, double ry, int down, int up, double dt) {
    int i;

    if (c->mode == THEATRE_CAM_ORBIT) {
        c->yaw = fmod(c->yaw + rx * 2.4 * dt, 2 * PI);
        c->pitch = TheatreCam_Clamp(c->pitch - ry * 1.7 * dt, -1.35, 1.35);
        c->dist = TheatreCam_Clamp(c->dist * exp(ly * 1.6 * dt), 250, 12000);
        c->lift = TheatreCam_Clamp(c->lift + ((up != 0) - (down != 0)) * 700 * dt, -1500, 3000);
    } else if (c->mode == THEATRE_CAM_FREE) {
        double f[3], r[3], v = 3200 * dt;
        c->fyaw = fmod(c->fyaw + rx * 2.2 * dt, 2 * PI);
        c->fpitch = TheatreCam_Clamp(c->fpitch - ry * 1.6 * dt, -1.4, 1.4);
        dir_of(c->fyaw, c->fpitch, f);
        r[0] = cos(c->fyaw);
        r[1] = 0;
        r[2] = -sin(c->fyaw);
        for (i = 0; i < 3; i++) {
            c->pos[i] += (-ly * f[i] + lx * r[i]) * v;
        }
        c->pos[1] += ((down != 0) - (up != 0)) * 1800 * dt;
        for (i = 0; i < 3; i++) {
            c->pos[i] = TheatreCam_Clamp(c->pos[i], -WORLD, WORLD);
        }
    }
}

/* The point looked at follows the machine eased, as the game's chase camera does: the machine's own speed
 * changes 22 times a second, and a camera fixed to it passes every change to the whole picture. 0.12 s across,
 * 0.3 s up and down (a stride's bob); at once after a jump. */
static void follow(TheatreCamFollow *f, const double c[3], double dt, double speed) {
    double d[3], sp = speed > 2 ? speed / 2 : 1;
    int i;

    for (i = 0; i < 3; i++) {
        d[i] = c[i] - f->c[i];
    }
    if (!f->valid || dt <= 0 || length(d) > 3000) {
        memcpy(f->c, c, sizeof(f->c));
        f->valid = 1;
        return;
    }
    for (i = 0; i < 3; i++) {
        f->c[i] += d[i] * (1 - exp(-dt * sp / (i == 1 ? 0.3 : 0.12)));
    }
}

void TheatreCam_Orbit(const TheatreCam *c, TheatreCamFollow *f, const double *root, double dt, double speed,
                      double eye[3], double at[3]) {
    double d[3], p[3];
    int i;

    if (root) {
        memcpy(p, root, sizeof(p));
        p[1] -= c->lift;
        follow(f, p, dt, speed);
    }
    dir_of(c->yaw, c->pitch, d);
    for (i = 0; i < 3; i++) {
        at[i] = f->c[i];
        eye[i] = f->c[i] - d[i] * c->dist;
    }
}

/* In quickly but not at once, out only after a third of a second clear, and slowly: in a corridor, snapping in
 * and easing out into the next wall pumps the picture. */
void TheatreCam_Walls(TheatreCamFollow *f, double allowed, double dt, double eye[3], const double at[3]) {
    double d[3], len, want;
    int i;

    for (i = 0; i < 3; i++) {
        d[i] = eye[i] - at[i];
    }
    len = length(d);
    want = allowed < 0 ? len : allowed - 100;
    if (want < 150) want = 150;
    if (want > len) want = len;
    if (f->shown_dist < 0) {
        f->shown_dist = want;
    } else if (want < f->shown_dist) {
        f->shown_dist += (want - f->shown_dist) * (1 - exp(-dt / 0.07));
        f->hold = 0.33;
    } else if (f->hold > 0) {
        f->hold -= dt;
    } else {
        f->shown_dist += (want - f->shown_dist) * (1 - exp(-dt / 0.45));
    }
    if (len > 1 && f->shown_dist < len) {
        for (i = 0; i < 3; i++) {
            eye[i] = at[i] + d[i] / len * f->shown_dist;
        }
    }
}

void TheatreCam_Free(const TheatreCam *c, double eye[3], double at[3]) {
    double d[3];
    int i;

    dir_of(c->fyaw, c->fpitch, d);
    for (i = 0; i < 3; i++) {
        eye[i] = c->pos[i];
        at[i] = c->pos[i] + d[i] * 2048;
    }
}

/* The look-at point goes as far along the line as the world allows (16384 at most): the game rounds both points
 * to whole units, and from a point close to the eye that rounding turns the view visibly. */
void TheatreCam_ToGame(const double eye[3], const double at[3], int16_t out[8]) {
    double d[3], len, far_at = 16384;
    int i;

    memset(out, 0, 8 * sizeof(out[0]));
    for (i = 0; i < 3; i++) {
        d[i] = at[i] - eye[i];
        out[i] = (int16_t)floor(TheatreCam_Clamp(eye[i], -WORLD, WORLD) + 0.5);
    }
    len = length(d);
    if (len < 1) {
        d[0] = d[1] = 0;
        d[2] = len = 1;
    }
    for (i = 0; i < 3; i++) {
        double u = d[i] / len;
        double lim = u > 1e-9 ? (WORLD_AT - out[i]) / u : u < -1e-9 ? (-WORLD_AT - out[i]) / u : 1e9;
        if (lim < far_at) far_at = lim;
    }
    for (i = 0; i < 3; i++) {
        out[4 + i] = (int16_t)floor(TheatreCam_Clamp(out[i] + d[i] / len * far_at, -WORLD_AT, WORLD_AT) + 0.5);
    }
}

static double mix(double a, double b, double f) {
    return a + (b - a) * f;
}

static double mix_angle(double a, double b, double f) {
    return a + remainder(b - a, 2 * PI) * f;
}

void TheatreCam_Mix(const TheatreCam *a, const TheatreCam *b, double f, TheatreCam *out) {
    int i;

    *out = *a;
    if (a->zoom > 0 && b->zoom > 0) {
        out->zoom = exp(mix(log(a->zoom), log(b->zoom), f));
    }
    if (a->mode != b->mode || a->target != b->target) {
        return;
    }
    out->yaw = mix_angle(a->yaw, b->yaw, f);
    out->pitch = mix(a->pitch, b->pitch, f);
    out->dist = mix(a->dist, b->dist, f);
    out->lift = mix(a->lift, b->lift, f);
    for (i = 0; i < 3; i++) {
        out->pos[i] = mix(a->pos[i], b->pos[i], f);
    }
    out->fyaw = mix_angle(a->fyaw, b->fyaw, f);
    out->fpitch = mix(a->fpitch, b->fpitch, f);
}
