/* Where one gizmo sits this frame and how visible its handles are. */
#ifndef WZ_LAYOUT_H
#define WZ_LAYOUT_H

#include "../math/vector.h"

typedef struct layout {
    vec3 pos, dir;          /* origin; unit direction camera -> origin */
    vec3 center;            /* on the screen */
    float unit;             /* world length of style.size pixels */
    vec3 axis[3];
    float side[3];          /* -1: the handles are on the negative side of this axis */
    vec3 arm[3];            /* where they point: axis * side */
    int ops, mode;
} layout;

/* Returns 0 when the gizmo is behind the camera */
int wz_make_layout(const winzigizmo *g, uint32_t id, const winzigizmo_transform *t, int ops, int mode, layout *l);

/* Axes pointing at the viewer and planes seen edge-on fade away */
float wz_axis_alpha(const layout *l, int i);
float wz_plane_alpha(const layout *l, int i);

#endif /* WZ_LAYOUT_H */
