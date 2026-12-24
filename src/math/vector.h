/* 2D and 3D vectors. */
#ifndef WZ_VECTOR_H
#define WZ_VECTOR_H

#include "winzigizmo.h"

#include <math.h>

typedef winzigizmo_vec2 vec2;
typedef winzigizmo_vec3 vec3;

/* ---- 2D ---- */

static inline vec2 v2(float x, float y) { vec2 r; r.x = x; r.y = y; return r; }

/* ---- 3D ---- */

static inline vec3 v3(float x, float y, float z) { vec3 r; r.x = x; r.y = y; r.z = z; return r; }
static inline vec3 add(vec3 a, vec3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 sub(vec3 a, vec3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 mul(vec3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static inline vec3 madd(vec3 a, vec3 b, float s) { return add(a, mul(b, s)); }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 cross(vec3 a, vec3 b)
{
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline vec3 norm(vec3 a)
{
    float l = len(a);
    return l > 0 ? mul(a, 1 / l) : a;
}

/* ---- points on the screen: pixels in x and y, depth in z ---- */

/* These two look at x and y only */
static inline float dist2d(vec3 a, vec3 b) { return hypotf(a.x - b.x, a.y - b.y); }
/* Which side of the line o -> a is b on? The sign tells, 0 is on the line. */
static inline float turn(vec3 o, vec3 a, vec3 b)
{
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

/* Component by index */
static inline float get(vec3 v, int i) { return i == 0 ? v.x : i == 1 ? v.y : v.z; }
static inline void set(vec3 *v, int i, float f)
{
    if (i == 0) v->x = f; else if (i == 1) v->y = f; else v->z = f;
}

#endif /* WZ_VECTOR_H */
