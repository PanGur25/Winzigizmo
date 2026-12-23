#include "draw_list.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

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

winzigizmo_cmd *wz_push_cmd(winzigizmo *g, int type, const vec2 *pts, int count, winzigizmo_color color)
{
    winzigizmo_cmd *c;
    void *points = g->points, *cmds = g->cmds;
    int ok = grow(&points, &g->point_cap, g->point_count + count, sizeof *g->points) &&
             grow(&cmds, &g->cmd_cap, g->cmd_count + 1, sizeof *g->cmds);
    g->points = (vec2 *)points;
    g->cmds = (winzigizmo_cmd *)cmds;
    if (!ok) return NULL;
    c = &g->cmds[g->cmd_count++];
    memset(c, 0, sizeof *c);
    c->type = type;
    c->first = g->point_count;
    c->count = count;
    c->color = color;
    c->antialias = 1;
    memcpy(g->points + g->point_count, pts, (size_t)count * sizeof *pts);
    g->point_count += count;
    return c;
}

void wz_push_line(winzigizmo *g, const vec2 *p, int n, int closed, winzigizmo_color color, float thickness)
{
    winzigizmo_cmd *c = wz_push_cmd(g, WINZIGIZMO_CMD_POLYLINE, p, n, color);
    if (c) { c->closed = closed; c->thickness = thickness; }
}

void wz_push_poly(winzigizmo *g, const vec2 *p, int n, winzigizmo_color color, int antialias)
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
    if (area < 0) {
        vec2 *q = g->points + c->first;
        for (i = 0; i < n / 2; ++i) { vec2 t = q[i]; q[i] = q[n - 1 - i]; q[n - 1 - i] = t; }
    }
}
