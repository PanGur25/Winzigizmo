#include "draw_list.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define DASH 7.0f /* pixels */
#define GAP  4.0f

static int grow(void **data, int *cap, int need, size_t item)
{
    void *p;
    int n = *cap ? *cap : 256;
    if (need <= *cap) return 1;
    while (n < need) n *= 2;
    p = realloc(*data, (size_t)n * item);
    if (!p) return 0;
    *data = p;
    *cap = n;
    return 1;
}

winzigizmo_cmd *wz_push_cmd(winzigizmo *g, int type, const vec3 *pts, int count, winzigizmo_color color)
{
    winzigizmo_cmd *c;
    void *points = g->points, *depths = g->depths, *cmds = g->cmds;
    int i, ok = grow(&points, &g->point_cap, g->point_count + count, sizeof *g->points) &&
                grow(&depths, &g->depth_cap, g->point_count + count, sizeof *g->depths) &&
                grow(&cmds, &g->cmd_cap, g->cmd_count + 1, sizeof *g->cmds);
    g->points = (vec2 *)points;
    g->depths = (float *)depths;
    g->cmds = (winzigizmo_cmd *)cmds;
    if (!ok) return NULL;
    c = &g->cmds[g->cmd_count++];
    memset(c, 0, sizeof *c);
    c->type = type;
    c->first = g->point_count;
    c->count = count;
    c->color = color;
    c->antialias = 1;
    for (i = 0; i < count; ++i, ++g->point_count) {
        g->points[g->point_count] = v2(pts[i].x, pts[i].y);
        g->depths[g->point_count] = pts[i].z;
    }
    return c;
}

void wz_push_line(winzigizmo *g, const vec3 *p, int n, int closed, winzigizmo_color color, float thickness)
{
    winzigizmo_cmd *c = wz_push_cmd(g, WINZIGIZMO_CMD_POLYLINE, p, n, color);
    if (c) { c->closed = closed; c->thickness = thickness; }
}

void wz_push_dashes(winzigizmo *g, const vec3 line[2], float skip, winzigizmo_color color, float thickness)
{
    float length = dist2d(line[0], line[1]), rest = length - skip, stretch;
    int i, k, n;
    if (rest < 1) return;
    n = (int)((rest + GAP) / (DASH + GAP) + 0.5f);
    if (n < 1) n = 1;
    stretch = rest / ((float)n * (DASH + GAP) - GAP); /* so that whole dashes fill the line */
    for (i = 0; i < n; ++i) {
        vec3 p[2];
        for (k = 0; k < 2; ++k) {
            float t = (skip + ((float)i * (DASH + GAP) + (float)k * DASH) * stretch) / length;
            p[k] = v3(line[0].x + (line[1].x - line[0].x) * t, line[0].y + (line[1].y - line[0].y) * t,
                      line[0].z + (line[1].z - line[0].z) * t);
        }
        wz_push_line(g, p, 2, 0, color, thickness);
    }
}

void wz_push_poly(winzigizmo *g, const vec3 *p, int n, winzigizmo_color color, int antialias)
{
    winzigizmo_cmd *c;
    float area = 0;
    int i;
    for (i = 1; i + 1 < n; ++i)
        area += (p[i].x - p[0].x) * (p[i + 1].y - p[0].y) - (p[i].y - p[0].y) * (p[i + 1].x - p[0].x);
    if (fabsf(area) < 1e-3f) return;
    c = wz_push_cmd(g, WINZIGIZMO_CMD_POLYGON, p, n, color);
    if (!c) return;
    c->antialias = antialias;
    if (area < 0)
        for (i = 0; i < n; ++i) { /* the other way round */
            g->points[c->first + i] = v2(p[n - 1 - i].x, p[n - 1 - i].y);
            g->depths[c->first + i] = p[n - 1 - i].z;
        }
}
