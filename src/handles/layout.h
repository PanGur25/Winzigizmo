/* Where one gizmo sits this frame and how visible its handles are. */
#ifndef WZ_LAYOUT_H
#define WZ_LAYOUT_H

#include "../math/vector.h"

typedef struct layout {
    vec3 pos, dir;          /* origin; unit direction camera -> origin */
    vec2 center;
    float unit;             /* world length of style.size pixels */
    vec3 move[3], scale[3]; /* axes of the translate/rotate and scale groups */
    int ops;
} layout;

/* Returns 0 when the gizmo is behind the camera */
int wz_make_layout(const winzigizmo *g, const winzigizmo_transform *t, int ops, int mode, layout *l);

/* Axes pointing at the viewer and planes seen edge-on fade away */
float wz_axis_alpha(const layout *l, vec3 axis);
float wz_plane_alpha(const layout *l, vec3 normal);

#endif /* WZ_LAYOUT_H */
