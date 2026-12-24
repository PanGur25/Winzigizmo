#include "shapes.h"
#include "../camera.h"
#include "../math/scalar.h"

static vec3 any_perp(vec3 n)
{
    return norm(cross(n, fabsf(n.x) < 0.7f ? v3(1, 0, 0) : v3(0, 1, 0)));
}

/* Andrew's monotone chain. Sorts p in place; out needs room for n + 1 points. */
static int convex_hull(vec3 *p, int n, vec3 *out)
{
    int i, j, k = 0, lower;
    for (i = 1; i < n; ++i) {
        vec3 t = p[i];
        for (j = i; j > 0 && (p[j - 1].x > t.x || (p[j - 1].x == t.x && p[j - 1].y > t.y)); --j)
            p[j] = p[j - 1];
        p[j] = t;
    }
    for (i = 0; i < n; ++i) {
        while (k >= 2 && turn(out[k - 2], out[k - 1], p[i]) <= 0) --k;
        out[k++] = p[i];
    }
    lower = k + 1;
    for (i = n - 2; i >= 0; --i) {
        while (k >= lower && turn(out[k - 2], out[k - 1], p[i]) <= 0) --k;
        out[k++] = p[i];
    }
    return k - 1;
}

float wz_scale_reach(const layout *l, int i)
{
    return (l->ops & (WINZIGIZMO_TRANSLATE_X << i)) ? SCALE_INNER : 1 - CUBE_HALF;
}

int wz_cone_shape(const winzigizmo *g, const layout *l, int i, vec3 out[6])
{
    static const float sx[4] = { 1, 1, -1, -1 }, sy[4] = { 1, -1, -1, 1 };
    vec3 a = l->arm[i], b = l->axis[(i + 1) % 3], c = l->axis[(i + 2) % 3];
    vec3 base = madd(l->pos, a, l->unit * (1 - CONE_LENGTH));
    float r = l->unit * CONE_RADIUS;
    vec3 p[5];
    int k;
    for (k = 0; k < 4; ++k) p[k] = wz_project(g, madd(madd(base, b, r * sx[k]), c, r * sy[k]));
    p[4] = wz_project(g, madd(l->pos, a, l->unit));
    return convex_hull(p, 5, out);
}

int wz_cube_shape(const winzigizmo *g, const layout *l, int i, float factor, vec3 out[9])
{
    vec3 c = madd(l->pos, l->arm[i], l->unit * wz_scale_reach(l, i) * factor);
    float h = l->unit * CUBE_HALF;
    vec3 p[8];
    int k;
    for (k = 0; k < 8; ++k) {
        vec3 q = madd(c, l->axis[0], k & 1 ? h : -h);
        q = madd(q, l->axis[1], k & 2 ? h : -h);
        p[k] = wz_project(g, madd(q, l->axis[2], k & 4 ? h : -h));
    }
    return convex_hull(p, 8, out);
}

void wz_plane_shape(const winzigizmo *g, const layout *l, int i, float factor, vec3 out[4])
{
    vec3 a = l->arm[(i + 1) % 3], b = l->arm[(i + 2) % 3];
    float c = PLANE_CENTER * factor * l->unit, h = PLANE_HALF * l->unit;
    vec3 m = madd(madd(l->pos, a, c), b, c);
    out[0] = wz_project(g, madd(madd(m, a, -h), b, -h));
    out[1] = wz_project(g, madd(madd(m, a,  h), b, -h));
    out[2] = wz_project(g, madd(madd(m, a,  h), b,  h));
    out[3] = wz_project(g, madd(madd(m, a, -h), b,  h));
}

vec3 wz_ring_point(const winzigizmo *g, vec3 pos, vec3 u, vec3 v, float radius, float angle)
{
    return wz_project(g, madd(madd(pos, u, cosf(angle) * radius), v, sinf(angle) * radius));
}

void wz_ring_shape(const winzigizmo *g, const layout *l, int i, vec3 out[RING_SEGMENTS], float behind[RING_SEGMENTS])
{
    vec3 n = i < 3 ? l->axis[i] : l->dir, u = any_perp(n), v = cross(n, u);
    float r = l->unit * (i < 3 ? 1 : VIEW_RING);
    int k;
    for (k = 0; k < RING_SEGMENTS; ++k) {
        float a = 2 * PI * k / RING_SEGMENTS;
        vec3 out_of = add(mul(u, cosf(a)), mul(v, sinf(a)));
        out[k] = wz_ring_point(g, l->pos, u, v, r, a);
        behind[k] = i < 3 ? dot(out_of, wz_view_dir(g, madd(l->pos, out_of, r))) : -1;
    }
}
