/* Scalar helpers. */
#ifndef WZ_SCALAR_H
#define WZ_SCALAR_H

#include <math.h>

#define PI 3.14159265359f

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

#endif /* WZ_SCALAR_H */
