#include "picking.h"
#include "../camera.h"
#include "../handles/shapes.h"
#include "../math/scalar.h"

#define PICK_ALPHA      0.3f    /* handles more faded than this ignore the mouse */

/* Small solid handles win over planes, planes over axes, axes over rings */
enum { LAYER_CIRCLE, LAYER_TIP, LAYER_PLANE, LAYER_AXIS, LAYER_RING };

static float seg_dist(vec2 p, vec2 a, vec2 b)
{
    float dx = b.x - a.x, dy = b.y - a.y, l = dx * dx + dy * dy, t = 0;
    if (l > 0) t = clampf(((p.x - a.x) * dx + (p.y - a.y) * dy) / l, 0, 1);
    return dist2d(v2(a.x + dx * t, a.y + dy * t), p);
}

/* Distance to a convex polygon, 0 inside. */
static float poly_dist(vec2 p, const vec2 *q, int n)
{
    int i, pos = 0, neg = 0;
    float best = 1e30f;
    for (i = 0; i < n; ++i) {
        vec2 a = q[i], b = q[(i + 1) % n];
        float t = turn(a, b, p), d = seg_dist(p, a, b);
        if (t > 0) pos = 1;
        if (t < 0) neg = 1;
        if (d < best) best = d;
    }
    return n > 2 && !(pos && neg) ? 0 : best;
}

static void vote(winzigizmo *g, uint32_t id, int handle, int layer, float dist, float tolerance)
{
    float score = layer * 1000 + dist;
    if (dist > tolerance || score >= g->candidate.score) return;
    g->candidate.id = id;
    g->candidate.handle = handle;
    g->candidate.score = score;
}

void wz_pick(winzigizmo *g, uint32_t id, const layout *l)
{
    float tol = g->style.pick_tolerance;
    vec2 m = g->mouse, p[RING_SEGMENTS];
    int i, k, n, ops = l->ops;

    if (ops & (WINZIGIZMO_TRANSLATE_VIEW | WINZIGIZMO_SCALE_XYZ))
        vote(g, id, ops & WINZIGIZMO_TRANSLATE_VIEW ? WINZIGIZMO_TRANSLATE_VIEW : WINZIGIZMO_SCALE_XYZ,
             LAYER_CIRCLE, dist2d(m, l->center), g->style.circle_radius + 2);

    for (i = 0; i < 3; ++i) {
        if ((ops & (WINZIGIZMO_TRANSLATE_X << i)) && wz_axis_alpha(l, l->move[i]) > PICK_ALPHA) {
            n = wz_cone_shape(g, l, i, p);
            vote(g, id, WINZIGIZMO_TRANSLATE_X << i, LAYER_TIP, poly_dist(m, p, n), tol * 0.6f);
            if (!(ops & (WINZIGIZMO_SCALE_X << i))) /* otherwise the line belongs to the cube */
                vote(g, id, WINZIGIZMO_TRANSLATE_X << i, LAYER_AXIS,
                     seg_dist(m, l->center, wz_project(g, madd(l->pos, l->move[i], l->unit))), tol);
        }
        if ((ops & (WINZIGIZMO_SCALE_X << i)) && wz_axis_alpha(l, l->scale[i]) > PICK_ALPHA) {
            vec3 tip = madd(l->pos, l->scale[i], l->unit * wz_scale_reach(l, i));
            n = wz_cube_shape(g, l, i, 1, p);
            vote(g, id, WINZIGIZMO_SCALE_X << i, LAYER_TIP, poly_dist(m, p, n), tol * 0.6f);
            vote(g, id, WINZIGIZMO_SCALE_X << i, LAYER_AXIS, seg_dist(m, l->center, wz_project(g, tip)), tol);
        }
        if (ops & (WINZIGIZMO_TRANSLATE_YZ << i)) {
            wz_plane_shape(g, l, l->move, i, 1, p);
            if (wz_plane_alpha(l, l->move[i]) > PICK_ALPHA)
                vote(g, id, WINZIGIZMO_TRANSLATE_YZ << i, LAYER_PLANE, poly_dist(m, p, 4), tol * 0.5f);
        } else if (ops & (WINZIGIZMO_SCALE_YZ << i)) {
            wz_plane_shape(g, l, l->scale, i, 1, p);
            if (wz_plane_alpha(l, l->scale[i]) > PICK_ALPHA)
                vote(g, id, WINZIGIZMO_SCALE_YZ << i, LAYER_PLANE, poly_dist(m, p, 4), tol * 0.5f);
        }
    }
    for (i = 0; i < 4; ++i) {
        float best = 1e30f;
        if (!(ops & (WINZIGIZMO_ROTATE_X << i))) continue;
        wz_ring_shape(g, l, i, p);
        for (k = 0; k < RING_SEGMENTS; ++k) {
            float d = seg_dist(m, p[k], p[(k + 1) % RING_SEGMENTS]);
            if (d < best) best = d;
        }
        vote(g, id, WINZIGIZMO_ROTATE_X << i, LAYER_RING, best, tol);
    }
}
