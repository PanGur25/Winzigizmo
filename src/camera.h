/* The view: world <-> screen and rays under the mouse. */
#ifndef WZ_CAMERA_H
#define WZ_CAMERA_H

#include "math/vector.h"

/* Takes the matrices, the viewport and the mouse of a new frame */
void wz_camera_begin(winzigizmo *g, const winzigizmo_frame *f);

/* Clip-space w of p; positive in front of the camera */
float wz_clip_w(const winzigizmo *g, vec3 p);
/* World -> pixels, with the depth in z */
vec3 wz_project(const winzigizmo *g, vec3 p);

/* Unit direction from the camera towards p */
vec3 wz_view_dir(const winzigizmo *g, vec3 p);

/* The rays return 0 when there is no usable hit in front of the camera */
int wz_ray_plane(const winzigizmo *g, vec3 ro, vec3 rd, vec3 p, vec3 n, vec3 *hit);
/* Parameter of the point on the line p + axis * s closest to the ray */
int wz_ray_axis(const winzigizmo *g, vec3 ro, vec3 rd, vec3 p, vec3 axis, float *s);

#endif /* WZ_CAMERA_H */
