#include "layout.h"
#include "../camera.h"
#include "../math/scalar.h"

static float smooth(float a, float b, float x)
{
    x = clampf((x - a) / (b - a), 0, 1);
    return x * x * (3 - 2 * x);
}

int wz_make_layout(const winzigizmo *g, const winzigizmo_transform *t, int ops, int mode, layout *l)
{
    float w = wz_clip_w(g, t->position);
    int i;
    if (!(w > 1e-4f) || !(g->vw > 0) || !(g->vh > 0)) return 0;
    l->pos = t->position;
    l->dir = wz_view_dir(g, t->position);
    l->center = wz_project(g, t->position);
    l->unit = g->style.size * w / g->px_scale;
    l->ops = ops;
    for (i = 0; i < 3; ++i) {
        vec3 e = v3((float)(i == 0), (float)(i == 1), (float)(i == 2));
        l->scale[i] = winzigizmo_quat_rotate(t->orientation, e);
        l->move[i] = mode == WINZIGIZMO_WORLD ? e : l->scale[i];
    }
    return 1;
}

float wz_axis_alpha(const layout *l, vec3 axis)
{
    return 1 - smooth(0.97f, 0.99f, fabsf(dot(axis, l->dir)));
}

float wz_plane_alpha(const layout *l, vec3 normal)
{
    return smooth(0.03f, 0.10f, fabsf(dot(normal, l->dir)));
}
