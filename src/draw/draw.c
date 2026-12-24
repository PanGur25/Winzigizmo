#include "draw.h"
#include "draw_list.h"
#include "../camera.h"
#include "../handles/handle.h"
#include "../handles/shapes.h"
#include "../math/scalar.h"

#include <stdio.h>
#include <string.h>

#define CIRCLE_SEGMENTS 32
#define FAR_ALPHA 0.4f      /* opacity of the far side of a ring */
#define FLIPPED_ALPHA 0.65f /* opacity of the handles on the negative side of an axis */

typedef struct paint { winzigizmo_color color; float thickness; } paint;

static winzigizmo_color fade(winzigizmo_color c, float a) { c.a *= a; return c; }

static vec3 between(vec3 a, vec3 b, float t) { return add(mul(a, 1 - t), mul(b, t)); }

static paint handle_paint(const winzigizmo *g, uint32_t id, int handle, winzigizmo_color c, float alpha)
{
    paint p;
    int active = g->drag.id == id && g->drag.handle == handle;
    int hot = !g->drag.id && g->can_pick && g->hot.id == id && g->hot.handle == handle;
    p.thickness = g->style.line_thickness;
    if (active || hot) {
        c.r += (1 - c.r) * 0.4f;
        c.g += (1 - c.g) * 0.4f;
        c.b += (1 - c.b) * 0.4f;
        c.a = 1;
        p.thickness += 1;
    }
    if (!active) c = fade(c, g->drag.id ? alpha * g->style.inactive_alpha : alpha);
    p.color = c;
    return p;
}

/* Handles on the negative side of an axis are paler, and their line is dashed */
static float side_alpha(const layout *l, int i)
{
    return l->side[i] < 0 ? FLIPPED_ALPHA : 1;
}

/* The far or the near side of a ring. The far one is paler, but not when the ring faces the
   viewer: then all of it is equally far away. */
static void draw_ring(winzigizmo *g, uint32_t id, const layout *l, int i, int far_side)
{
    vec3 p[RING_SEGMENTS], arc[RING_SEGMENTS + 2];
    float behind[RING_SEGMENTS], alpha = 1;
    int k, first, count = 0, handle = WINZIGIZMO_ROTATE_X << i;
    paint c;
    if (!(l->ops & handle)) return;
    wz_ring_shape(g, l, i, p, behind);
    for (k = 0; k < RING_SEGMENTS; ++k) count += (behind[k] > 0) == far_side;
    if (!count) return;
    if (far_side && i < 3) {
        float facing = fabsf(dot(l->axis[i], l->dir));
        alpha = 1 - (1 - FAR_ALPHA) * clampf((1 - facing) / 0.1f, 0, 1);
    }
    c = handle_paint(g, id, handle, i < 3 ? g->style.axis[i] : g->style.neutral, alpha);
    if (count == RING_SEGMENTS) {
        wz_push_line(g, p, RING_SEGMENTS, 1, c.color, c.thickness);
        return;
    }
    for (first = 0; first < RING_SEGMENTS; ++first) {
        int a = first, b = (first + 1) % RING_SEGMENTS, n = 0;
        if ((behind[a] > 0) == far_side || (behind[b] > 0) != far_side) continue;
        arc[n++] = between(p[a], p[b], behind[a] / (behind[a] - behind[b]));
        while ((behind[b] > 0) == far_side) {
            arc[n++] = p[b];
            a = b; b = (b + 1) % RING_SEGMENTS;
        }
        arc[n++] = between(p[a], p[b], behind[a] / (behind[a] - behind[b]));
        wz_push_line(g, arc, n, 0, c.color, c.thickness);
    }
}

/* Swept angle, drawn under the rings */
static void draw_sector(winzigizmo *g, const layout *l, winzigizmo_color color)
{
    const winzigizmo_drag *d = &g->drag;
    float radius = l->unit * (d->handle == WINZIGIZMO_ROTATE_VIEW ? VIEW_RING : 1);
    float total = d->value[0], shown = clampf(total, -2 * PI, 2 * PI);
    vec3 p[RING_SEGMENTS / 2 + 3];
    int half, k, n = (int)(fabsf(shown) / (4 * PI) * RING_SEGMENTS) + 2;

    p[0] = l->center;
    for (half = 0; half < 2; ++half) { /* a sector is convex only up to 180 degrees */
        for (k = 0; k < n; ++k)
            p[k + 1] = wz_ring_point(g, l->pos, d->u, d->v, radius,
                                  shown * 0.5f * ((float)half + (float)k / (n - 1)));
        wz_push_poly(g, p, n + 1, fade(color, 0.25f), 0);
    }
    p[1] = wz_ring_point(g, l->pos, d->u, d->v, radius, 0);
    wz_push_line(g, p, 2, 0, fade(color, 0.6f), g->style.line_thickness);
    p[1] = wz_ring_point(g, l->pos, d->u, d->v, radius, total);
    wz_push_line(g, p, 2, 0, color, g->style.line_thickness);
}

static void draw_text(winzigizmo *g, const layout *l)
{
    static const char names[] = "XYZ";
    const winzigizmo_drag *d = &g->drag;
    winzigizmo_color white = { 1, 1, 1, 1 }, black = { 0, 0, 0, 0.8f };
    char text[sizeof(((winzigizmo_cmd *)0)->text)] = "";
    int rot = rotate_index(d->handle), scl = scale_index(d->handle);
    int h = scl >= 0 ? scl : translate_index(d->handle), i;
    size_t n = 0;
    vec3 p = v3(g->mouse.x + 18, g->mouse.y + 18, l->center.z), shadow = v3(p.x + 1, p.y + 1, p.z);
    winzigizmo_cmd *c;

    if (rot >= 0) {
        float deg = d->value[0] * 180 / PI;
        if (rot < 3) snprintf(text, sizeof text, "%c %+.1f\xC2\xB0", names[rot], deg);
        else snprintf(text, sizeof text, "%+.1f\xC2\xB0", deg);
    } else if (scl == 6) {
        snprintf(text, sizeof text, "x%.2f", d->value[0]);
    } else {
        for (i = 0; i < 3 && n < sizeof text; ++i) {
            if (h < 3 ? i != h : i == h - 3) continue;
            snprintf(text + n, sizeof text - n, scl >= 0 ? "%s%c x%.2f" : "%s%c %+.2f",
                     n ? "  " : "", names[i], d->value[i]);
            n = strlen(text);
        }
    }
    c = wz_push_cmd(g, WINZIGIZMO_CMD_TEXT, &shadow, 1, black);
    if (c) memcpy(c->text, text, sizeof text);
    c = wz_push_cmd(g, WINZIGIZMO_CMD_TEXT, &p, 1, white);
    if (c) memcpy(c->text, text, sizeof text);
}

/* Dot and line showing where the object came from */
static void draw_trail(winzigizmo *g, const layout *l)
{
    winzigizmo_color color = fade(g->style.neutral, 0.6f);
    vec3 p[12], line[2];
    int k;
    if (wz_clip_w(g, g->drag.start.position) <= 1e-4f) return;
    line[0] = wz_project(g, g->drag.start.position);
    line[1] = l->center;
    if (dist2d(line[0], line[1]) < 1) return;
    wz_push_line(g, line, 2, 0, color, g->style.line_thickness);
    for (k = 0; k < 12; ++k)
        p[k] = v3(line[0].x + 3.5f * cosf(k * PI / 6), line[0].y + 3.5f * sinf(k * PI / 6), line[0].z);
    wz_push_poly(g, p, 12, color, 1);
}

static void draw_plane(winzigizmo *g, uint32_t id, const layout *l, int i)
{
    int move = l->ops & (WINZIGIZMO_TRANSLATE_YZ << i);
    int handle = move ? move : l->ops & (WINZIGIZMO_SCALE_YZ << i);
    float factor = 1;
    vec3 p[4];
    paint c;
    if (!handle) return;
    c = handle_paint(g, id, handle, g->style.axis[i], wz_plane_alpha(l, i));
    if (c.color.a < 0.01f) return;
    if (!move && g->drag.id == id && g->drag.handle == handle)
        factor = clampf(g->drag.value[(i + 1) % 3], 0, 3);
    wz_plane_shape(g, l, i, factor, p);
    wz_push_poly(g, p, 4, fade(c.color, 0.5f), 1);
    wz_push_line(g, p, 4, 1, c.color, c.thickness * 0.75f);
}

/* From the centre to the arrow or cube */
static void draw_arm(winzigizmo *g, const layout *l, int i, float reach, paint c)
{
    vec3 line[2];
    line[0] = l->center;
    line[1] = wz_project(g, madd(l->pos, l->arm[i], l->unit * reach));
    if (l->side[i] < 0) {
        int circle = l->ops & (WINZIGIZMO_TRANSLATE_VIEW | WINZIGIZMO_SCALE_XYZ);
        wz_push_dashes(g, line, circle ? g->style.circle_radius : 0, c.color, c.thickness);
    } else wz_push_line(g, line, 2, 0, c.color, c.thickness);
}

static void draw_axis(winzigizmo *g, uint32_t id, const layout *l, int i)
{
    int move = l->ops & (WINZIGIZMO_TRANSLATE_X << i), scl = l->ops & (WINZIGIZMO_SCALE_X << i), n;
    vec3 p[9];
    float alpha = wz_axis_alpha(l, i) * side_alpha(l, i);
    paint c;
    if (move) {
        c = handle_paint(g, id, move, g->style.axis[i], alpha);
        if (c.color.a >= 0.01f) {
            if (!scl) draw_arm(g, l, i, 1 - CONE_LENGTH, c);
            n = wz_cone_shape(g, l, i, p);
            wz_push_poly(g, p, n, c.color, 1);
        }
    }
    if (scl) {
        c = handle_paint(g, id, scl, g->style.axis[i], alpha);
        if (c.color.a >= 0.01f) {
            float factor = 1;
            /* The cube follows the mouse, but must not reach the camera */
            if (g->drag.id == id && scale_index(g->drag.handle) >= 0)
                factor = clampf(g->drag.value[i], 0, 3);
            draw_arm(g, l, i, wz_scale_reach(l, i) * factor, c);
            n = wz_cube_shape(g, l, i, factor, p);
            wz_push_poly(g, p, n, c.color, 1);
        }
    }
}

void wz_draw(winzigizmo *g, uint32_t id, const layout *l)
{
    const winzigizmo_style *s = &g->style;
    int dragging = g->drag.id == id && id, ops = l->ops, i, j, order[3] = { 0, 1, 2 };
    vec3 p[CIRCLE_SEGMENTS];
    paint c;

    /* From the far side to the near one: half of the rings, what is inside of them, the other half */
    for (i = 0; i < 4; ++i) draw_ring(g, id, l, i, 1);
    if (dragging && (i = rotate_index(g->drag.handle)) >= 0)
        draw_sector(g, l, i < 3 ? s->axis[i] : s->neutral);
    if (dragging && translate_index(g->drag.handle) >= 0) draw_trail(g, l);
    for (i = 0; i < 3; ++i) draw_plane(g, id, l, i);

    /* Axes, farthest first, so that the near ones end up on top */
    for (i = 0; i < 2; ++i)
        for (j = 0; j < 2 - i; ++j)
            if (dot(l->arm[order[j]], l->dir) < dot(l->arm[order[j + 1]], l->dir)) {
                int t = order[j]; order[j] = order[j + 1]; order[j + 1] = t;
            }
    for (i = 0; i < 3; ++i) draw_axis(g, id, l, order[i]);

    if (ops & (WINZIGIZMO_TRANSLATE_VIEW | WINZIGIZMO_SCALE_XYZ)) {
        int handle = ops & WINZIGIZMO_TRANSLATE_VIEW ? WINZIGIZMO_TRANSLATE_VIEW : WINZIGIZMO_SCALE_XYZ;
        c = handle_paint(g, id, handle, s->neutral, 1);
        for (i = 0; i < CIRCLE_SEGMENTS; ++i) {
            float a = 2 * PI * i / CIRCLE_SEGMENTS;
            p[i] = v3(l->center.x + s->circle_radius * cosf(a), l->center.y + s->circle_radius * sinf(a), l->center.z);
        }
        wz_push_line(g, p, CIRCLE_SEGMENTS, 1, c.color, c.thickness);
    }
    for (i = 0; i < 4; ++i) draw_ring(g, id, l, i, 0);
    if (dragging && s->show_text) draw_text(g, l);
}
