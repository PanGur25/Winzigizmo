/* The output: polygons, lines and labels of the current frame. */
#ifndef WZ_DRAW_LIST_H
#define WZ_DRAW_LIST_H

#include "../math/vector.h"

/* Points have pixels in x and y and the depth in z. Returns NULL when out of memory */
winzigizmo_cmd *wz_push_cmd(winzigizmo *g, int type, const vec3 *pts, int count, winzigizmo_color color);
void wz_push_line(winzigizmo *g, const vec3 *p, int n, int closed, winzigizmo_color color, float thickness);
/* A straight line of dashes. It leaves out the first "skip" pixels and always ends
   with a whole dash. */
void wz_push_dashes(winzigizmo *g, const vec3 line[2], float skip, winzigizmo_color color, float thickness);
/* Convex polygon in any winding; emitted clockwise on screen. */
void wz_push_poly(winzigizmo *g, const vec3 *p, int n, winzigizmo_color color, int antialias);

#endif /* WZ_DRAW_LIST_H */
