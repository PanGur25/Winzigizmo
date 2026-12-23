/* The output: polygons, lines and labels of the current frame. */
#ifndef WZ_DRAW_LIST_H
#define WZ_DRAW_LIST_H

#include "../math/vector.h"

/* Returns NULL when out of memory */
winzigizmo_cmd *wz_push_cmd(winzigizmo *g, int type, const vec2 *pts, int count, winzigizmo_color color);
void wz_push_line(winzigizmo *g, const vec2 *p, int n, int closed, winzigizmo_color color, float thickness);
/* Convex polygon in any winding; emitted clockwise on screen. */
void wz_push_poly(winzigizmo *g, const vec2 *p, int n, winzigizmo_color color, int antialias);

#endif /* WZ_DRAW_LIST_H */
