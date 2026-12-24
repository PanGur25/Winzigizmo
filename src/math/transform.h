/* Matrices. The conversions from and to a transform are public, see winzigizmo.h. */
#ifndef WZ_TRANSFORM_H
#define WZ_TRANSFORM_H

/* Row-major <-> column-major; the two must not be the same array */
void wz_transpose(const float from[16], float to[16]);

#endif /* WZ_TRANSFORM_H */
