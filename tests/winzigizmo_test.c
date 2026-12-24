/* Drives the gizmo with a simulated mouse and checks the resulting transforms. */
#include "winzigizmo.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define W 800.0f
#define H 600.0f
#define PI 3.14159265f

static int failures, checks;
static void near_(float a, float b, float eps, const char *what, int line)
{
    ++checks;
    if (!(fabsf(a - b) <= eps)) { ++failures; printf("FAIL line %d: %s = %g, expected %g\n", line, what, a, b); }
}
#define NEAR(a, b, eps) near_((a), (b), (eps), #a, __LINE__)
#define CHECK(x) near_((float)!!(x), 1, 0, #x, __LINE__)

static float view[16], proj[16];
static winzigizmo g;
static winzigizmo_transform T, U;       /* U: optional second gizmo */
static int convention, ops, mode, two, down, cancel, over = 1, changed;
static winzigizmo_vec2 mouse;

static winzigizmo_vec3 vec(float x, float y, float z) { winzigizmo_vec3 v; v.x = x; v.y = y; v.z = z; return v; }
static float dot3(winzigizmo_vec3 a, winzigizmo_vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static winzigizmo_vec3 cross3(winzigizmo_vec3 a, winzigizmo_vec3 b)
{ return vec(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static winzigizmo_vec3 norm3(winzigizmo_vec3 a) { float l = sqrtf(dot3(a, a)); return vec(a.x / l, a.y / l, a.z / l); }

/* kind 0: right-handed perspective, 1: left-handed 0..1 depth, 2: orthographic */
static void look(winzigizmo_vec3 eye, int kind)
{
    winzigizmo_vec3 b = norm3(eye), r = norm3(cross3(vec(0, 1, 0), b)), u = cross3(b, r); /* at the origin */
    float s = kind == 1 ? -1.0f : 1.0f;
    memset(view, 0, sizeof view); memset(proj, 0, sizeof proj);
    view[0] = r.x; view[4] = r.y; view[8] = r.z; view[12] = -dot3(r, eye);
    view[1] = u.x; view[5] = u.y; view[9] = u.z; view[13] = -dot3(u, eye);
    view[2] = s * b.x; view[6] = s * b.y; view[10] = s * b.z; view[14] = -s * dot3(b, eye);
    view[15] = 1;
    proj[5] = kind == 2 ? 0.25f : 1.8f;
    proj[0] = proj[5] * H / W;
    if (kind == 0) { proj[10] = -1.002f; proj[11] = -1; proj[14] = -0.2f; }
    if (kind == 1) { proj[10] = 1.001f; proj[11] = 1; proj[14] = -0.1f; }
    if (kind == 2) { proj[10] = -0.02f; proj[14] = -1; proj[15] = 1; }
}

static winzigizmo_vec2 scr(winzigizmo_vec3 p)
{
    float v[4], x, y, w;
    winzigizmo_vec2 r;
    int i;
    for (i = 0; i < 4; ++i) v[i] = view[i] * p.x + view[4 + i] * p.y + view[8 + i] * p.z + view[12 + i];
    x = proj[0] * v[0]; y = proj[5] * v[1]; w = proj[11] * v[2] + proj[15];
    r.x = (x / w * 0.5f + 0.5f) * W; r.y = (0.5f - y / w * 0.5f) * H;
    return r;
}

static void transpose(const float from[16], float to[16])
{
    int i;
    for (i = 0; i < 16; ++i) to[i] = from[i % 4 * 4 + i / 4];
}

/* The matrices the way a program with this convention would have them */
static void convert(const float from[16], float to[16], int is_proj)
{
    float m[16];
    int i;
    memcpy(m, from, sizeof m);
    for (i = 0; is_proj && i < 4; ++i) {
        if (convention & WINZIGIZMO_CLIP_Y_DOWN) m[i * 4 + 1] = -m[i * 4 + 1];
        if (convention & WINZIGIZMO_REVERSED_Z) m[i * 4 + 2] = m[i * 4 + 3] - m[i * 4 + 2];
    }
    if (convention & WINZIGIZMO_ROW_MAJOR) transpose(m, to);
    else memcpy(to, m, sizeof m);
}

static void frame(void)
{
    winzigizmo_frame f;
    float v[16], p[16];
    convert(view, v, 0); convert(proj, p, 1);
    memset(&f, 0, sizeof f);
    f.view = v; f.proj = p; f.w = W; f.h = H;
    f.mouse_x = mouse.x; f.mouse_y = mouse.y;
    f.mouse_down = down; f.mouse_over = over; f.cancel = cancel;
    winzigizmo_begin(&g, &f);
    changed = winzigizmo_manipulate(&g, 1, ops, mode, &T);
    if (two) winzigizmo_manipulate(&g, 2, ops, mode, &U);
}

static void at(winzigizmo_vec3 p) { mouse = scr(p); frame(); }
static void press(winzigizmo_vec3 p) { at(p); down = 1; frame(); frame(); }
static void release(void) { down = 0; frame(); frame(); }

/* World length of the gizmo at T */
static float unit(void)
{
    float w = proj[11] * (view[2] * T.position.x + view[6] * T.position.y + view[10] * T.position.z + view[14]) + proj[15];
    return g.style.size * w / (proj[5] * H * 0.5f);
}

static void reset(int new_ops, int new_mode)
{
    winzigizmo_free(&g);
    winzigizmo_init(&g);
    g.convention = convention;
    T = U = winzigizmo_transform_identity();
    ops = new_ops; mode = new_mode; two = down = cancel = 0; over = 1;
    frame();
}

static void test_camera(int kind)
{
    float s;
    winzigizmo_vec3 v;
    look(vec(3, 4, 6), kind);

    reset(WINZIGIZMO_TRANSLATE, WINZIGIZMO_WORLD);
    s = unit();
    press(vec(s * 0.7f, 0, 0));
    CHECK(winzigizmo_is_using(&g) && g.drag.handle == WINZIGIZMO_TRANSLATE_X);
    CHECK(!changed || fabsf(T.position.x) < 1e-3f); /* no jump on click */
    at(vec(s * 0.7f + 1.25f, 0, 0));
    NEAR(T.position.x, 1.25f, 2e-3f); NEAR(T.position.y, 0, 1e-4f); NEAR(T.position.z, 0, 1e-4f);
    release();
    CHECK(!winzigizmo_is_using(&g));

    reset(WINZIGIZMO_TRANSLATE, WINZIGIZMO_WORLD); /* XZ plane */
    press(vec(s * 0.4f, 0, s * 0.4f));
    CHECK(g.drag.handle == WINZIGIZMO_TRANSLATE_ZX);
    at(vec(s * 0.4f - 0.5f, 0, s * 0.4f + 0.75f));
    NEAR(T.position.x, -0.5f, 3e-3f); NEAR(T.position.y, 0, 1e-4f); NEAR(T.position.z, 0.75f, 3e-3f);
    release();

    reset(WINZIGIZMO_TRANSLATE, WINZIGIZMO_WORLD); /* centre circle keeps the object under the mouse */
    press(vec(0, 0, 0));
    CHECK(g.drag.handle == WINZIGIZMO_TRANSLATE_VIEW);
    mouse.x += 90; mouse.y -= 40; frame();
    NEAR(scr(T.position).x, mouse.x, 0.1f); NEAR(scr(T.position).y, mouse.y, 0.1f);
    release();

    reset(WINZIGIZMO_ROTATE, WINZIGIZMO_WORLD); /* 270 degrees and beyond, in steps */
    {
        int i;
        press(vec(s * cosf(0.6f), 0, -s * sinf(0.6f)));
        CHECK(g.drag.handle == WINZIGIZMO_ROTATE_Y);
        for (i = 1; i <= 40; ++i) at(vec(s * cosf(0.6f + i * 0.2f), 0, -s * sinf(0.6f + i * 0.2f)));
        NEAR(g.drag.value[0], 8, 1e-2f);
        v = winzigizmo_quat_rotate(T.orientation, vec(1, 0, 0));
        NEAR(v.x, cosf(8), 1e-2f); NEAR(v.z, -sinf(8), 1e-2f);
        release();
    }

    reset(WINZIGIZMO_SCALE, WINZIGIZMO_LOCAL);
    T.scale = vec(2, 3, 4);
    press(vec(0, s * 0.6f, 0));
    CHECK(g.drag.handle == WINZIGIZMO_SCALE_Y);
    at(vec(0, s * 0.9f, 0));
    NEAR(T.scale.x, 2, 0); NEAR(T.scale.y, 4.5f, 1e-2f); NEAR(T.scale.z, 4, 0);
    release();

    reset(WINZIGIZMO_SCALE, WINZIGIZMO_LOCAL); /* plane */
    press(vec(s * 0.4f, 0, s * 0.4f));
    CHECK(g.drag.handle == WINZIGIZMO_SCALE_ZX);
    at(vec(s * 0.8f, 0, s * 0.8f));
    NEAR(T.scale.x, 2, 1e-2f); NEAR(T.scale.y, 1, 0); NEAR(T.scale.z, 2, 1e-2f);
    release();

    reset(WINZIGIZMO_SCALE, WINZIGIZMO_LOCAL); /* uniform */
    press(vec(0, 0, 0));
    mouse.x += g.style.size; frame();
    NEAR(T.scale.x, 2, 1e-4f); NEAR(T.scale.y, 2, 1e-4f); NEAR(T.scale.z, 2, 1e-4f);
    release();
}

static void test_behaviour(void)
{
    float s;
    winzigizmo_vec3 v;
    int i;
    look(vec(3, 4, 6), 0);

    /* Local axis of a rotated object; X points away, so its handle is on the other side */
    reset(WINZIGIZMO_TRANSLATE, WINZIGIZMO_LOCAL);
    T.orientation = winzigizmo_quat_axis_angle(vec(0, 1, 0), 0.5f);
    s = unit();
    v = winzigizmo_quat_rotate(T.orientation, vec(1, 0, 0));
    press(vec(-v.x * s * 0.7f, 0, -v.z * s * 0.7f));
    CHECK(g.drag.handle == WINZIGIZMO_TRANSLATE_X);
    at(vec(v.x * (1 - s * 0.7f), 0, v.z * (1 - s * 0.7f)));
    NEAR(T.position.x, v.x, 3e-3f); NEAR(T.position.z, v.z, 3e-3f);
    release();

    /* Snapping */
    reset(WINZIGIZMO_TRANSLATE, WINZIGIZMO_WORLD);
    g.snap.translate = 0.5f;
    press(vec(s * 0.7f, 0, 0));
    at(vec(s * 0.7f + 0.8f, 0, 0)); NEAR(T.position.x, 1, 1e-5f);
    at(vec(s * 0.7f - 0.8f, 0, 0)); NEAR(T.position.x, -1, 1e-5f);
    release();
    reset(WINZIGIZMO_ROTATE, WINZIGIZMO_WORLD);
    g.snap.rotate = PI / 12;
    press(vec(s * cosf(0.6f), 0, -s * sinf(0.6f)));
    at(vec(s * cosf(1.2f), 0, -s * sinf(1.2f)));
    NEAR(g.drag.value[0], PI / 6, 1e-5f);
    release();

    /* Cancel restores the start and the drag does not resume while held */
    reset(WINZIGIZMO_TRANSLATE, WINZIGIZMO_WORLD);
    press(vec(s * 0.7f, 0, 0));
    at(vec(s * 0.7f + 1, 0, 0));
    cancel = 1; frame(); cancel = 0;
    NEAR(T.position.x, 0, 0);
    at(vec(s * 0.7f, 0, 0)); frame(); frame();
    CHECK(!winzigizmo_is_using(&g));
    release();

    /* Pressing elsewhere and dragging onto a handle, or through UI, does nothing */
    reset(WINZIGIZMO_TRANSLATE, WINZIGIZMO_WORLD);
    mouse.x = mouse.y = 5; down = 1; frame(); frame();
    at(vec(s * 0.7f, 0, 0)); frame();
    CHECK(!winzigizmo_is_using(&g) && !winzigizmo_is_over(&g));
    release();
    over = 0;
    press(vec(s * 0.7f, 0, 0));
    CHECK(!winzigizmo_is_using(&g));
    release();

    /* Two coincident gizmos: only one moves */
    reset(WINZIGIZMO_TRANSLATE, WINZIGIZMO_WORLD);
    two = 1;
    press(vec(s * 0.7f, 0, 0));
    at(vec(s * 0.7f + 1, 0, 0));
    CHECK((T.position.x != 0) != (U.position.x != 0));
    release();

    /* A dragged gizmo that disappears lets go */
    reset(WINZIGIZMO_TRANSLATE, WINZIGIZMO_WORLD);
    press(vec(s * 0.7f, 0, 0));
    CHECK(winzigizmo_is_using(&g));
    ops = WINZIGIZMO_ROTATE; frame();
    CHECK(!winzigizmo_is_using(&g));
    release();

    /* Edge-on ring: near side of the Y ring from the front, dragging right is positive */
    look(vec(0, 0.2f, 7), 0);
    reset(WINZIGIZMO_ROTATE_Y, WINZIGIZMO_WORLD);
    s = unit();
    press(vec(0, 0, s));
    CHECK(g.drag.edge_on);
    mouse.x += g.style.size * PI / 2; frame();
    CHECK(g.drag.value[0] > 1.2f && g.drag.value[0] < 2.0f);
    release();

    /* The axis that points at the viewer is not grabbed; the view ring works */
    look(vec(0, 0.001f, 7), 0);
    reset(WINZIGIZMO_TRANSLATE_Z, WINZIGIZMO_WORLD);
    press(vec(0, 0, s * 0.5f));
    CHECK(!winzigizmo_is_using(&g));
    release();
    reset(WINZIGIZMO_ROTATE_VIEW, WINZIGIZMO_WORLD);
    press(vec(s * 1.2f, 0, 0));
    CHECK(g.drag.handle == WINZIGIZMO_ROTATE_VIEW);
    at(vec(0, s * 1.2f, 0));
    v = winzigizmo_quat_rotate(T.orientation, vec(1, 0, 0));
    NEAR(v.x, 0, 2e-2f); NEAR(v.y, 1, 2e-2f);
    release();

    /* Behind the camera: nothing is drawn */
    reset(WINZIGIZMO_UNIVERSAL, WINZIGIZMO_LOCAL);
    CHECK(g.cmd_count > 0);
    T.position = vec(0, 0, 20); frame();
    CHECK(g.cmd_count == 0);

    /* Output contract: finite points, clockwise convex polygons */
    look(vec(3, 4, 6), 0);
    for (i = 0; i < 200; ++i) {
        int c, k;
        reset(WINZIGIZMO_UNIVERSAL | WINZIGIZMO_ROTATE_VIEW, WINZIGIZMO_LOCAL);
        T.orientation = winzigizmo_quat_axis_angle(norm3(vec(sinf(i * 1.3f), cosf(i * 0.7f), sinf(i * 2.1f + 1))), i * 0.37f);
        frame();
        for (c = 0; c < g.cmd_count; ++c) {
            const winzigizmo_cmd *m = &g.cmds[c];
            const winzigizmo_vec2 *p = g.points + m->first;
            int bad = m->first + m->count > g.point_count;
            for (k = 0; k < m->count; ++k) {
                winzigizmo_vec2 a = p[k], b = p[(k + 1) % m->count], q = p[(k + 2) % m->count];
                if (!(fabsf(a.x) < 1e5f && fabsf(a.y) < 1e5f)) bad = 1;
                if (m->type == WINZIGIZMO_CMD_POLYGON && (b.x - a.x) * (q.y - b.y) - (b.y - a.y) * (q.x - b.x) < -1e-2f) bad = 1;
            }
            if (bad) CHECK(!"valid command");
        }
    }
}

/* Opacity of the pyramid at the tip of an axis of the only handle shown */
#define FLIPPED_ALPHA 0.65f /* as in src/draw/draw.c */

static float tip_alpha(void)
{
    int i;
    for (i = g.cmd_count; i-- > 0;) if (g.cmds[i].type == WINZIGIZMO_CMD_POLYGON) return g.cmds[i].color.a;
    return -1;
}

/* Lines that lead to the tip, for the only handle shown: 1 or the number of dashes */
static int arm_lines(void)
{
    int i, n = 0;
    for (i = 0; i < g.cmd_count; ++i) if (g.cmds[i].type == WINZIGIZMO_CMD_POLYLINE) ++n;
    return n;
}

/* Handles are on the side of the viewer. Looks from all eight corners. */
static void test_flip(int kind)
{
    int corner, i;
    for (corner = 0; corner < 8; ++corner) {
        winzigizmo_vec3 sign = vec(corner & 1 ? -1.0f : 1.0f, corner & 2 ? -1.0f : 1.0f, corner & 4 ? -1.0f : 1.0f);
        float side[3], s;
        side[0] = sign.x; side[1] = sign.y; side[2] = sign.z;
        look(vec(3 * sign.x, 4 * sign.y, 6 * sign.z), kind);
        for (i = 0; i < 3; ++i) {
            winzigizmo_vec3 e = vec(i == 0 ? side[0] : 0, i == 1 ? side[1] : 0, i == 2 ? side[2] : 0);
            winzigizmo_vec3 q = vec(i == 0 ? 0 : side[0], i == 1 ? 0 : side[1], i == 2 ? 0 : side[2]);
            float moved[3], scale[3];

            reset(WINZIGIZMO_TRANSLATE_X << i, WINZIGIZMO_WORLD);
            s = unit();
            NEAR(tip_alpha(), side[i] < 0 ? FLIPPED_ALPHA : 1, 1e-5f);
            CHECK(side[i] < 0 ? arm_lines() > 1 : arm_lines() == 1); /* dashed on the negative side */
            press(vec(e.x * s * 0.7f, e.y * s * 0.7f, e.z * s * 0.7f));
            CHECK(g.drag.handle == WINZIGIZMO_TRANSLATE_X << i);
            NEAR(g.drag.value[i], 0, 1e-3f);
            at(vec(e.x * (s * 0.7f + 0.5f), e.y * (s * 0.7f + 0.5f), e.z * (s * 0.7f + 0.5f)));
            moved[0] = T.position.x; moved[1] = T.position.y; moved[2] = T.position.z;
            NEAR(moved[i], 0.5f * side[i], 3e-3f);
            NEAR(g.drag.value[i], 0.5f * side[i], 3e-3f); /* the label shows the real sign */
            release();

            reset(WINZIGIZMO_TRANSLATE, WINZIGIZMO_WORLD); /* plane */
            press(vec(q.x * s * 0.4f, q.y * s * 0.4f, q.z * s * 0.4f));
            CHECK(g.drag.handle == WINZIGIZMO_TRANSLATE_YZ << i);
            release();

            reset(WINZIGIZMO_SCALE, WINZIGIZMO_LOCAL); /* away from the object is always larger */
            press(vec(e.x * s * 0.6f, e.y * s * 0.6f, e.z * s * 0.6f));
            CHECK(g.drag.handle == WINZIGIZMO_SCALE_X << i);
            at(vec(e.x * s * 0.9f, e.y * s * 0.9f, e.z * s * 0.9f));
            scale[0] = T.scale.x; scale[1] = T.scale.y; scale[2] = T.scale.z;
            NEAR(scale[i], 1.5f, 1e-2f);
            release();

            reset(WINZIGIZMO_SCALE, WINZIGIZMO_LOCAL);
            press(vec(q.x * s * 0.4f, q.y * s * 0.4f, q.z * s * 0.4f));
            CHECK(g.drag.handle == WINZIGIZMO_SCALE_YZ << i);
            at(vec(q.x * s * 0.8f, q.y * s * 0.8f, q.z * s * 0.8f));
            scale[0] = T.scale.x; scale[1] = T.scale.y; scale[2] = T.scale.z;
            NEAR(scale[i], 1, 0); NEAR(scale[(i + 1) % 3], 2, 2e-2f); NEAR(scale[(i + 2) % 3], 2, 2e-2f);
            release();
        }
    }

    /* The side stays the same during a drag, even if the camera moves over */
    look(vec(3, 4, 6), kind);
    reset(WINZIGIZMO_TRANSLATE_X, WINZIGIZMO_WORLD);
    press(vec(unit() * 0.7f, 0, 0));
    look(vec(-3, 4, 6), kind);
    frame();
    NEAR(g.drag.side[0], 1, 0); NEAR(tip_alpha(), 1, 1e-5f);
    release();
    NEAR(tip_alpha(), FLIPPED_ALPHA, 1e-5f);

    /* Exact front view: X and Y stay where they are */
    look(vec(0, 0, 7), kind);
    for (i = 0; i < 2; ++i) {
        reset(WINZIGIZMO_TRANSLATE_X << i, WINZIGIZMO_WORLD);
        NEAR(tip_alpha(), 1, 1e-5f);
    }
}

/* Points of the output have the depth of the place they show */
static void test_depth(int kind)
{
    int i;
    float s, z, w, at_tip = 1e30f;
    winzigizmo_vec2 tip;
    look(vec(3, 4, 6), kind);
    reset(WINZIGIZMO_TRANSLATE_Y, WINZIGIZMO_WORLD);
    s = unit();
    tip = scr(vec(0, s, 0));
    z = view[6] * s + view[14]; /* in front of the camera */
    w = proj[11] * z + proj[15];
    z = (proj[10] * z + proj[14]) / w;
    for (i = 0; i < g.point_count; ++i)
        if (fabsf(g.points[i].x - tip.x) < 0.01f && fabsf(g.points[i].y - tip.y) < 0.01f) at_tip = g.depths[i];
    NEAR(at_tip, z, 1e-5f);
}

/* Every kind of matrix has to give the same result as the one of OpenGL */
static void test_conventions(void)
{
    int kind;
    for (convention = 1; convention < 8; ++convention)
        for (kind = 0; kind < 3; ++kind) { test_camera(kind); test_flip(kind); }
    convention = 0;
}

/* ---- matrices ---- */

static float M[16]; /* column-major */

static void matrix_frame(void)
{
    winzigizmo_frame f;
    float v[16], p[16], m[16];
    convert(view, v, 0); convert(proj, p, 1); convert(M, m, 0);
    memset(&f, 0, sizeof f);
    f.view = v; f.proj = p; f.w = W; f.h = H;
    f.mouse_x = mouse.x; f.mouse_y = mouse.y;
    f.mouse_down = down; f.mouse_over = 1; f.cancel = cancel;
    winzigizmo_begin(&g, &f);
    changed = winzigizmo_manipulate_matrix(&g, 1, ops, mode, m);
    convert(m, M, 0);
}
static void matrix_at(winzigizmo_vec3 p) { mouse = scr(p); matrix_frame(); }
static void matrix_press(winzigizmo_vec3 p) { matrix_at(p); down = 1; matrix_frame(); matrix_frame(); }
static void matrix_release(void) { down = 0; matrix_frame(); matrix_frame(); }
static void same(const float *a, const float *b, float eps)
{
    int i;
    for (i = 0; i < 16; ++i) NEAR(a[i], b[i], eps);
}

static void test_skewed_matrix(void)
{
    /* turned by 0.5 around Y, then Y leans over to X */
    const float c = cosf(0.5f), n = sinf(0.5f);
    const float start[16] = { c, 0, -n, 0,  0.4f * c, 1.5f, -0.4f * n, 0,  n, 0, c, 0,  0, 0, 0, 1 };
    float want[16], s;
    int i;
    look(vec(3, 4, 6), 0);

    /* Nothing changes without a drag, nor by a click */
    memcpy(M, start, sizeof M);
    reset(WINZIGIZMO_TRANSLATE, WINZIGIZMO_WORLD);
    s = unit();
    matrix_press(vec(s * 0.7f, 0, 0));
    CHECK(winzigizmo_is_using(&g) && !changed);
    same(M, start, 0);
    matrix_at(vec(s * 0.7f + 1, 0, 0)); /* translation */
    CHECK(changed);
    memcpy(want, start, sizeof want); want[12] = 1;
    same(M, want, 3e-3f);
    for (i = 0; i < 12; ++i) NEAR(M[i], start[i], 0);
    cancel = 1; matrix_frame(); cancel = 0;
    same(M, start, 0);
    matrix_release();

    /* Rotation turns every column and keeps the shear */
    memcpy(M, start, sizeof M);
    reset(WINZIGIZMO_ROTATE_Y, WINZIGIZMO_WORLD);
    matrix_press(vec(s * cosf(0.6f), 0, -s * sinf(0.6f)));
    matrix_at(vec(s * cosf(1.1f), 0, -s * sinf(1.1f)));
    for (i = 0; i < 4; ++i) {
        float x = start[i * 4], z = start[i * 4 + 2];
        want[i * 4] = c * x + n * z; want[i * 4 + 1] = start[i * 4 + 1]; want[i * 4 + 2] = c * z - n * x;
        want[i * 4 + 3] = start[i * 4 + 3];
    }
    same(M, want, 1e-2f);
    matrix_release();

    /* Local scale: only the column of this axis */
    memcpy(M, start, sizeof M);
    reset(WINZIGIZMO_SCALE, WINZIGIZMO_LOCAL);
    matrix_press(vec(n * s * 0.6f, 0, c * s * 0.6f));
    CHECK(g.drag.handle == WINZIGIZMO_SCALE_Z);
    matrix_at(vec(n * s * 1.2f, 0, c * s * 1.2f));
    memcpy(want, start, sizeof want); want[8] *= 2; want[10] *= 2;
    same(M, want, 2e-2f);
    matrix_release();

    /* World scale along X: the X of every column */
    memcpy(M, start, sizeof M);
    reset(WINZIGIZMO_SCALE, WINZIGIZMO_WORLD);
    matrix_press(vec(s * 0.6f, 0, 0));
    CHECK(g.drag.handle == WINZIGIZMO_SCALE_X && !changed);
    matrix_at(vec(s * 1.2f, 0, 0));
    memcpy(want, start, sizeof want);
    for (i = 0; i < 3; ++i) want[i * 4] *= 2;
    same(M, want, 2e-2f);
    matrix_release();
}

/* A transform cannot be skewed: it keeps the rotation and changes the lengths */
/* Do the lines a and b cross? Gives the place and the depth of both there. */
static int crossing(int a, int b, winzigizmo_vec2 *at_point, float *za, float *zb)
{
    winzigizmo_vec2 p = g.points[a], r = g.points[a + 1], q = g.points[b], s = g.points[b + 1];
    float d, t, u;
    r.x -= p.x; r.y -= p.y; s.x -= q.x; s.y -= q.y;
    d = r.x * s.y - r.y * s.x;
    if (fabsf(d) < 1e-6f) return 0;
    t = ((q.x - p.x) * s.y - (q.y - p.y) * s.x) / d;
    u = ((q.x - p.x) * r.y - (q.y - p.y) * r.x) / d;
    if (t < 0 || t > 1 || u < 0 || u > 1) return 0;
    at_point->x = p.x + r.x * t; at_point->y = p.y + r.y * t;
    *za = g.depths[a] + (g.depths[a + 1] - g.depths[a]) * t;
    *zb = g.depths[b] + (g.depths[b + 1] - g.depths[b]) * u;
    return 1;
}

/* Where rings cross on the screen, the near one is drawn later and the mouse takes it */
static void test_ring_order(int kind)
{
    int look_from, a, b, i, k, seen = 0;
    for (look_from = 0; look_from < 40; ++look_from) {
        winzigizmo_vec3 eye = norm3(vec(sinf(look_from * 1.7f), sinf(look_from * 0.9f + 1), cosf(look_from * 2.3f)));
        winzigizmo_vec2 places[32];
        winzigizmo_color colors[32];
        float low = 1e30f, high = -1e30f;
        int count = 0;
        look(vec(eye.x * 7, eye.y * 7, eye.z * 7), kind);
        reset(WINZIGIZMO_ROTATE, WINZIGIZMO_WORLD);
        for (i = 0; i < g.point_count; ++i) { low = fminf(low, g.depths[i]); high = fmaxf(high, g.depths[i]); }
        for (a = 0; a < g.cmd_count; ++a) for (b = a + 1; b < g.cmd_count; ++b) {
            const winzigizmo_cmd *first = &g.cmds[a], *second = &g.cmds[b];
            if (!memcmp(&first->color, &second->color, 3 * sizeof(float))) continue;
            for (i = 0; i + 1 < first->count; ++i) for (k = 0; k + 1 < second->count; ++k) {
                float za, zb;
                winzigizmo_vec2 place;
                if (!crossing(first->first + i, second->first + k, &place, &za, &zb)) continue;
                if (fabsf(za - zb) < 0.05f * (high - low)) continue; /* they meet in space */
                CHECK(zb < za);
                if (count < 32) { places[count] = place; colors[count++] = second->color; }
            }
        }
        seen += count;
        for (i = 0; i < count; ++i) {
            int near_others = 0;
            for (k = 0; k < count; ++k)
                near_others += k != i && hypotf(places[k].x - places[i].x, places[k].y - places[i].y) < 12;
            if (near_others) continue;
            mouse = places[i]; down = 1; frame(); frame();
            for (k = 0; k < 3 && g.drag.handle != WINZIGIZMO_ROTATE_X << k; ++k) {}
            CHECK(k < 3 && !memcmp(&g.style.axis[k], &colors[i], 3 * sizeof(float)));
            release();
            T = winzigizmo_transform_identity(); frame();
        }
    }
    CHECK(seen >= 100);
}

static void test_world_scale(void)
{
    int quarter;
    float s;
    look(vec(3, 4, 6), 0);
    for (quarter = 0; quarter < 2; ++quarter) {
        float a = quarter ? PI / 2 : PI / 4;
        winzigizmo_quat q = winzigizmo_quat_axis_angle(vec(0, 1, 0), a);
        reset(WINZIGIZMO_SCALE, WINZIGIZMO_WORLD);
        T.orientation = q;
        T.scale = vec(1, 1, 2);
        s = unit();
        press(vec(s * 0.6f, 0, 0));
        CHECK(g.drag.handle == WINZIGIZMO_SCALE_X && !changed);
        at(vec(s * 1.2f, 0, 0));
        if (quarter) { /* Z of the object lies along X of the world: exact */
            NEAR(T.scale.x, 1, 1e-3f); NEAR(T.scale.y, 1, 1e-6f); NEAR(T.scale.z, 4, 3e-2f);
        } else {
            NEAR(T.scale.x, sqrtf(2.5f), 1e-2f); NEAR(T.scale.y, 1, 1e-6f); NEAR(T.scale.z, 2 * sqrtf(2.5f), 2e-2f);
        }
        CHECK(!memcmp(&T.orientation, &q, sizeof q));
        release();
    }
}

static void test_matrix(void)
{
    int i, k;
    for (i = 0; i < 300; ++i) {
        winzigizmo_transform t;
        float a[16], b[16], worst = 0;
        t.position = vec(1, -2, 3);
        t.orientation = winzigizmo_quat_axis_angle(norm3(vec(sinf(i * 1.1f), cosf(i * 2.3f), sinf(i * 0.4f + 2))), i * 0.21f);
        t.scale = vec(i % 2 ? -0.5f : 0.5f, 2, i % 3 ? 3.0f : -3.0f); /* includes mirrored */
        winzigizmo_transform_to_matrix(&t, a);
        winzigizmo_transform_from_matrix(&t, a);
        winzigizmo_transform_to_matrix(&t, b);
        for (k = 0; k < 16; ++k) if (fabsf(a[k] - b[k]) > worst) worst = fabsf(a[k] - b[k]);
        NEAR(worst, 0, 2e-3f);
    }
    CHECK(winzigizmo_id("a") != winzigizmo_id("b") && winzigizmo_id("") != 0);
}

int main(void)
{
    int kind;
    for (kind = 0; kind < 3; ++kind) { printf("camera %d\n", kind); test_camera(kind); }
    for (kind = 0; kind < 3; ++kind) { test_flip(kind); test_depth(kind); test_ring_order(kind); }
    test_conventions();
    test_behaviour();
    test_world_scale();
    for (convention = 0; convention < 2; ++convention) test_skewed_matrix(); /* column- and row-major */
    convention = 0;
    test_matrix();
    winzigizmo_free(&g);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
