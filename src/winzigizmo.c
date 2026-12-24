/* winzigizmo - see winzigizmo.h. Public domain <http://unlicense.org>
 *
 * The context and the per-frame entry points. */
#include "winzigizmo.h"
#include "camera.h"
#include "draw/draw.h"
#include "handles/layout.h"
#include "interaction/apply.h"
#include "interaction/drag.h"
#include "interaction/picking.h"
#include "math/transform.h"

#include <stdlib.h>
#include <string.h>

uint32_t winzigizmo_id(const char *name)
{
    uint32_t h = 0x811C9DC5u;
    for (; *name; ++name) { h ^= (unsigned char)*name; h *= 0x01000193u; }
    return h ? h : 1;
}

void winzigizmo_init(winzigizmo *g)
{
    static const winzigizmo_color x = { 0.910f, 0.282f, 0.365f, 1 };
    static const winzigizmo_color y = { 0.525f, 0.820f, 0.216f, 1 };
    static const winzigizmo_color z = { 0.278f, 0.541f, 0.949f, 1 };
    static const winzigizmo_color n = { 1, 1, 1, 0.9f };
    memset(g, 0, sizeof *g);
    g->style.size = 95;
    g->style.line_thickness = 2;
    g->style.circle_radius = 10;
    g->style.pick_tolerance = 6;
    g->style.inactive_alpha = 0.25f;
    g->style.show_text = 1;
    g->style.axis[0] = x;
    g->style.axis[1] = y;
    g->style.axis[2] = z;
    g->style.neutral = n;
}

void winzigizmo_free(winzigizmo *g)
{
    free(g->cmds);
    free(g->points);
    free(g->depths);
    memset(g, 0, sizeof *g);
}

void winzigizmo_begin(winzigizmo *g, const winzigizmo_frame *f)
{
    int down = f->mouse_down != 0;

    g->cmd_count = g->point_count = 0;
    wz_camera_begin(g, f);

    /* All gizmos of the previous frame have voted: the winner is hot, and if the
       button went down on that frame, it gets the drag. */
    g->hot = g->candidate;
    memset(&g->grab, 0, sizeof g->grab);
    if (g->pressed && down && !f->cancel) g->grab = g->candidate;
    memset(&g->candidate, 0, sizeof g->candidate);
    g->candidate.score = 1e30f;

    g->pressed = down && !g->down && f->mouse_over;
    g->can_pick = f->mouse_over && (!down || g->pressed);
    g->down = down;
    g->cancel = f->cancel;
    if (!down || (g->drag.id && !g->drag.seen)) g->drag.id = 0;
    g->drag.seen = 0;
}

int winzigizmo_is_using(const winzigizmo *g) { return g->drag.id != 0; }
int winzigizmo_is_using_id(const winzigizmo *g, uint32_t id) { return id && g->drag.id == id; }
int winzigizmo_is_over(const winzigizmo *g) { return g->drag.id != 0 || g->candidate.id != 0; }

int winzigizmo_manipulate(winzigizmo *g, uint32_t id, int ops, int mode, winzigizmo_transform *t)
{
    winzigizmo_transform before = *t;
    layout l;

    if (!id) return 0;
    if (g->drag.id == id) {
        g->drag.seen = 1;
        if (!(ops & g->drag.handle)) g->drag.id = 0; /* the handle was switched off */
    }
    if (!g->drag.id && g->grab.id == id && (ops & g->grab.handle) && wz_make_layout(g, id, t, ops, mode, &l)) {
        wz_drag_start(g, id, g->grab.handle, &l, t);
        g->drag.seen = 1;
    }
    if (g->drag.id == id) wz_drag_update(g, t);

    if (wz_make_layout(g, id, t, ops, mode, &l)) {
        if (g->can_pick && !g->drag.id) wz_pick(g, id, &l);
        wz_draw(g, id, &l);
    }
    return memcmp(&before, t, sizeof before) != 0;
}

int winzigizmo_manipulate_matrix(winzigizmo *g, uint32_t id, int ops, int mode, float m[16])
{
    int row_major = g->convention & WINZIGIZMO_ROW_MAJOR, dragged = winzigizmo_is_using_id(g, id);
    winzigizmo_transform t;
    float before[16], after[16];

    if (row_major) wz_transpose(m, before);
    else memcpy(before, m, sizeof before);
    memcpy(after, before, sizeof after);

    /* The transform only places the gizmo: it cannot hold everything a matrix can */
    winzigizmo_transform_from_matrix(&t, before);
    winzigizmo_manipulate(g, id, ops, mode, &t);
    if (winzigizmo_is_using_id(g, id)) {
        if (!dragged) memcpy(g->drag.matrix, before, sizeof before);
        wz_apply_to_matrix(&g->drag, after);
    } else if (dragged && g->cancel) {
        memcpy(after, g->drag.matrix, sizeof after);
    }

    if (!memcmp(before, after, sizeof before)) return 0;
    if (row_major) wz_transpose(after, m);
    else memcpy(m, after, sizeof after);
    return 1;
}
