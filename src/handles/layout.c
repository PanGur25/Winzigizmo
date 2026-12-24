#include "layout.h"
#include "../camera.h"
#include "../math/scalar.h"

/* An axis has to point this far away from the viewer before its handles change the
   side. Above 0, so that they do not flicker in exact front, side and top views. */
#define FLIP_LIMIT 0.02f

static float smooth(float a, float b, float x)
{
    x = clampf((x - a) / (b - a), 0, 1);
    return x * x * (3 - 2 * x);
}

int wz_make_layout(const winzigizmo *g, uint32_t id, const winzigizmo_transform *t, int ops, int mode, layout *l)
{
    float w = wz_clip_w(g, t->position);
    int i;
    if (!(w > 1e-4f) || !(g->vw > 0) || !(g->vh > 0)) return 0;
    l->pos = t->position;
    l->dir = wz_view_dir(g, t->position);
    l->center = wz_project(g, t->position);
    l->unit = g->style.size * w / g->px_scale;
    l->ops = ops;
    l->mode = mode;
    for (i = 0; i < 3; ++i) {
        vec3 e = v3((float)(i == 0), (float)(i == 1), (float)(i == 2));
        l->axis[i] = mode == WINZIGIZMO_WORLD ? e : winzigizmo_quat_rotate(t->orientation, e);
        if (g->drag.id == id) l->side[i] = g->drag.side[i]; /* no jumps under the mouse */
        else l->side[i] = dot(l->axis[i], l->dir) > FLIP_LIMIT ? -1.0f : 1.0f;
        l->arm[i] = mul(l->axis[i], l->side[i]);
    }
    return 1;
}

float wz_axis_alpha(const layout *l, int i)
{
    return 1 - smooth(0.97f, 0.99f, fabsf(dot(l->axis[i], l->dir)));
}

float wz_plane_alpha(const layout *l, int i)
{
    return smooth(0.03f, 0.10f, fabsf(dot(l->axis[i], l->dir)));
}
