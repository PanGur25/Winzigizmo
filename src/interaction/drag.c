#include "drag.h"
#include "../camera.h"
#include "../handles/handle.h"
#include "../math/quaternion.h"
#include "../math/scalar.h"

#include <string.h>

#define EDGE_ON_LIMIT   0.25f   /* |cos| between ring axis and view direction */
#define MIN_FACTOR      0.001f

static float snap_to(float v, float step)
{
    return step > 0 ? floorf(v / step + 0.5f) * step : v;
}

void wz_drag_start(winzigizmo *g, uint32_t id, int handle, const layout *l, const winzigizmo_transform *t)
{
    winzigizmo_drag *d = &g->drag;
    vec3 ro = g->prev_ray_o, rd = g->prev_ray_d; /* where the button went down */
    int rot = rotate_index(handle), scl = scale_index(handle);
    int linear = scl >= 0 ? scl : translate_index(handle), ok, i;

    memset(d, 0, sizeof *d);
    d->handle = handle;
    d->start = *t;
    d->mouse = g->prev_mouse;
    for (i = 0; i < 3; ++i) d->axes[i] = scl >= 0 ? l->scale[i] : l->move[i];
    if (scl >= 0) d->value[0] = d->value[1] = d->value[2] = 1;

    if (rot >= 0) {
        vec3 arm;
        d->normal = rot < 3 ? l->move[rot] : l->dir;
        d->edge_on = fabsf(dot(d->normal, l->dir)) < EDGE_ON_LIMIT;
        if (!d->edge_on) {
            ok = wz_ray_plane(g, ro, rd, l->pos, d->normal, &d->hit);
            arm = sub(d->hit, l->pos);
        } else {
            /* The plane is useless for an edge-on ring: follow the mouse along
               the tangent at the point of the ring nearest to the viewer. */
            vec3 p;
            vec2 a, b;
            float dx, dy, dd;
            arm = norm(sub(mul(d->normal, dot(l->dir, d->normal)), l->dir));
            p = madd(l->pos, arm, l->unit);
            a = wz_project(g, p);
            b = wz_project(g, madd(p, cross(d->normal, arm), l->unit * 0.01f));
            dx = (b.x - a.x) * 100; dy = (b.y - a.y) * 100; /* pixels per radian */
            dd = dx * dx + dy * dy;
            ok = dd > 1e-6f;
            if (ok) d->tangent = v2(dx / dd, dy / dd);
        }
        if (len(arm) < l->unit * 1e-3f) ok = 0;
        d->u = norm(arm);
        d->v = cross(d->normal, d->u);
    } else if (linear < 3) {
        ok = wz_ray_axis(g, ro, rd, l->pos, d->axes[linear], &d->grab);
    } else {
        d->normal = linear < 6 ? d->axes[linear - 3] : g->forward;
        ok = wz_ray_plane(g, ro, rd, l->pos, d->normal, &d->hit);
        if (scl >= 0 && linear < 6) {
            d->u = norm(add(d->axes[(linear - 2) % 3], d->axes[(linear - 1) % 3]));
            d->grab = dot(sub(d->hit, l->pos), d->u);
        }
    }
    /* Scaling divides by this distance */
    if (scl >= 0 && d->grab < l->unit * 0.05f) d->grab = l->unit * 0.05f;
    if (ok) d->id = id;
}

static void drag_translate(winzigizmo *g, int h, winzigizmo_transform *t)
{
    winzigizmo_drag *d = &g->drag;
    int i;
    if (h < 3) {
        float s;
        if (!wz_ray_axis(g, g->ray_o, g->ray_d, d->start.position, d->axes[h], &s)) return;
        d->value[h] = snap_to(s - d->grab, g->snap.translate);
    } else {
        vec3 hit;
        if (!wz_ray_plane(g, g->ray_o, g->ray_d, d->start.position, d->normal, &hit)) return;
        hit = sub(hit, d->hit);
        for (i = 0; i < 3; ++i)
            if (i != h - 3) d->value[i] = snap_to(dot(hit, d->axes[i]), g->snap.translate);
    }
    t->position = d->start.position;
    for (i = 0; i < 3; ++i) t->position = madd(t->position, d->axes[i], d->value[i]);
}

static void drag_rotate(winzigizmo *g, winzigizmo_transform *t)
{
    winzigizmo_drag *d = &g->drag;
    if (d->edge_on) {
        d->angle = (g->mouse.x - d->mouse.x) * d->tangent.x + (g->mouse.y - d->mouse.y) * d->tangent.y;
    } else {
        vec3 hit;
        float raw, delta;
        if (!wz_ray_plane(g, g->ray_o, g->ray_d, d->start.position, d->normal, &hit)) return;
        hit = sub(hit, d->start.position);
        raw = atan2f(dot(hit, d->v), dot(hit, d->u));
        delta = raw - d->raw_angle;
        if (delta > PI) delta -= 2 * PI;
        if (delta < -PI) delta += 2 * PI;
        d->raw_angle = raw;
        d->angle += delta;
    }
    d->value[0] = snap_to(d->angle, g->snap.rotate);
    t->orientation = wz_quat_norm(winzigizmo_quat_mul(winzigizmo_quat_axis_angle(d->normal, d->value[0]),
                                              d->start.orientation));
}

static void drag_scale(winzigizmo *g, int h, winzigizmo_transform *t)
{
    winzigizmo_drag *d = &g->drag;
    float f;
    int i;
    if (h < 3) {
        if (!wz_ray_axis(g, g->ray_o, g->ray_d, d->start.position, d->axes[h], &f)) return;
        f /= d->grab;
    } else if (h < 6) {
        vec3 hit;
        if (!wz_ray_plane(g, g->ray_o, g->ray_d, d->start.position, d->normal, &hit)) return;
        f = dot(sub(hit, d->start.position), d->u) / d->grab;
    } else {
        f = 1 + ((g->mouse.x - d->mouse.x) - (g->mouse.y - d->mouse.y)) / g->style.size;
    }
    f = snap_to(f, g->snap.scale);
    if (f < MIN_FACTOR) f = g->snap.scale > 0 ? g->snap.scale : MIN_FACTOR;
    for (i = 0; i < 3; ++i) {
        if (h < 3 ? i != h : i == h - 3) continue;
        d->value[i] = f;
        set(&t->scale, i, get(d->start.scale, i) * f);
    }
}

void wz_drag_update(winzigizmo *g, winzigizmo_transform *t)
{
    int handle = g->drag.handle;
    if (g->cancel) {
        *t = g->drag.start;
        g->drag.id = 0;
    } else if (translate_index(handle) >= 0) {
        drag_translate(g, translate_index(handle), t);
    } else if (scale_index(handle) >= 0) {
        drag_scale(g, scale_index(handle), t);
    } else {
        drag_rotate(g, t);
    }
}
