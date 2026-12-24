#include "camera.h"
#include "math/transform.h"

#include <math.h>
#include <string.h>

/* Everything behind this point sees column-major matrices with Y up */
static void read_matrix(const winzigizmo *g, const float *from, float to[16])
{
    if (g->convention & WINZIGIZMO_ROW_MAJOR) wz_transpose(from, to);
    else memcpy(to, from, 16 * sizeof *to);
}

/* Does the camera look along -z of view space? */
static int looks_along_minus_z(const winzigizmo *g, const float *p)
{
    if (!g->ortho) return p[11] < 0;
    return (p[10] < 0) != ((g->convention & WINZIGIZMO_REVERSED_Z) != 0);
}

void wz_camera_begin(winzigizmo *g, const winzigizmo_frame *f)
{
    float v[16], p[16];
    vec3 r0, r1, r2, c0, c1, c2;
    float inv_det, nx, ny;
    int i, j, k;

    read_matrix(g, f->view, v);
    read_matrix(g, f->proj, p);
    if (g->convention & WINZIGIZMO_CLIP_Y_DOWN)
        for (i = 0; i < 4; ++i) p[i * 4 + 1] = -p[i * 4 + 1];

    r0 = v3(v[0], v[4], v[8]); r1 = v3(v[1], v[5], v[9]); r2 = v3(v[2], v[6], v[10]);
    c0 = cross(r1, r2); c1 = cross(r2, r0); c2 = cross(r0, r1); /* inverse * det */
    inv_det = 1 / dot(r0, c0);

    for (i = 0; i < 4; ++i)
        for (j = 0; j < 4; ++j) {
            float s = 0;
            for (k = 0; k < 4; ++k) s += p[k * 4 + j] * v[i * 4 + k];
            g->vp[i * 4 + j] = s;
        }
    g->vx = f->x; g->vy = f->y; g->vw = f->w; g->vh = f->h;
    g->ortho = p[11] == 0;
    g->px_scale = fabsf(p[5]) * f->h * 0.5f * len(r1);

    c0 = mul(c0, inv_det); c1 = mul(c1, inv_det); c2 = mul(c2, inv_det);
    g->eye = mul(add(add(mul(c0, v[12]), mul(c1, v[13])), mul(c2, v[14])), -1);
    g->forward = norm(mul(c2, looks_along_minus_z(g, p) ? -1.0f : 1.0f));

    g->prev_ray_o = g->ray_o;
    g->prev_ray_d = g->ray_d;
    g->prev_mouse = g->mouse;
    g->mouse = v2(f->mouse_x, f->mouse_y);

    /* Mouse ray, derived from clip x, y and w only: the depth range is irrelevant */
    nx = (f->mouse_x - f->x) / f->w * 2 - 1;
    ny = 1 - (f->mouse_y - f->y) / f->h * 2;
    if (g->ortho) {
        g->ray_o = add(g->eye, add(mul(c0, (nx - p[12]) / p[0]), mul(c1, (ny - p[13]) / p[5])));
        g->ray_d = g->forward;
    } else {
        float z = 1 / p[11];
        vec3 d = add(mul(c0, (nx - p[8] * z) / p[0]), mul(c1, (ny - p[9] * z) / p[5]));
        g->ray_o = g->eye;
        g->ray_d = norm(madd(d, c2, z));
    }
}

float wz_clip_w(const winzigizmo *g, vec3 p)
{
    return g->vp[3] * p.x + g->vp[7] * p.y + g->vp[11] * p.z + g->vp[15];
}

vec3 wz_project(const winzigizmo *g, vec3 p)
{
    const float *m = g->vp;
    float w = wz_clip_w(g, p);
    float x = (m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12]) / w;
    float y = (m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13]) / w;
    float z = (m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]) / w;
    return v3(g->vx + (x * 0.5f + 0.5f) * g->vw, g->vy + (0.5f - y * 0.5f) * g->vh, z);
}

vec3 wz_view_dir(const winzigizmo *g, vec3 p)
{
    return g->ortho ? g->forward : norm(sub(p, g->eye));
}

int wz_ray_plane(const winzigizmo *g, vec3 ro, vec3 rd, vec3 p, vec3 n, vec3 *hit)
{
    float d = dot(rd, n), t;
    if (fabsf(d) < 1e-5f) return 0;
    t = dot(sub(p, ro), n) / d;
    if (!g->ortho && t <= 0) return 0;
    *hit = madd(ro, rd, t);
    return 1;
}

int wz_ray_axis(const winzigizmo *g, vec3 ro, vec3 rd, vec3 p, vec3 axis, float *s)
{
    vec3 w = sub(p, ro);
    float b = dot(axis, rd), denom = 1 - b * b, r;
    if (denom < 1e-5f) return 0;
    r = (b * dot(rd, w) - dot(axis, w)) / denom;
    if (!g->ortho && dot(rd, madd(w, axis, r)) <= 0) return 0;
    *s = r;
    return 1;
}
