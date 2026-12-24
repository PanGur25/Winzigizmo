#include "apply.h"
#include "../handles/handle.h"
#include "../math/quaternion.h"
#include "../math/vector.h"

#include <string.h>

static vec3 translated(const winzigizmo_drag *d, vec3 p)
{
    int i;
    for (i = 0; i < 3; ++i) p = madd(p, d->axes[i], d->value[i]);
    return p;
}

static winzigizmo_quat rotation(const winzigizmo_drag *d)
{
    return winzigizmo_quat_axis_angle(d->normal, d->value[0]);
}

/* Scales v along the axes of the drag */
static vec3 stretched(const winzigizmo_drag *d, vec3 v)
{
    vec3 r = v;
    int i;
    for (i = 0; i < 3; ++i) r = madd(r, d->axes[i], (d->value[i] - 1) * dot(d->axes[i], v));
    return r;
}

/* The same factor everywhere needs no axes */
static int along_world(const winzigizmo_drag *d)
{
    return d->mode == WINZIGIZMO_WORLD && d->handle != WINZIGIZMO_SCALE_XYZ;
}

void wz_apply_to_transform(const winzigizmo_drag *d, winzigizmo_transform *t)
{
    int i;
    if (translate_index(d->handle) >= 0) {
        t->position = translated(d, d->start.position);
    } else if (rotate_index(d->handle) >= 0) {
        t->orientation = wz_quat_norm(winzigizmo_quat_mul(rotation(d), d->start.orientation));
    } else {
        for (i = 0; i < 3; ++i) {
            float f = d->value[i];
            if (along_world(d)) { /* how much longer the axis of the object gets */
                vec3 e = v3((float)(i == 0), (float)(i == 1), (float)(i == 2));
                e = winzigizmo_quat_rotate(d->start.orientation, e);
                f = len(stretched(d, e)) / len(e);
            }
            set(&t->scale, i, get(d->start.scale, i) * f);
        }
    }
}

void wz_apply_to_matrix(const winzigizmo_drag *d, float m[16])
{
    vec3 column[4];
    int i;
    memcpy(m, d->matrix, sizeof d->matrix);
    for (i = 0; i < 4; ++i) column[i] = v3(m[i * 4], m[i * 4 + 1], m[i * 4 + 2]);

    if (translate_index(d->handle) >= 0) {
        column[3] = translated(d, column[3]);
    } else {
        for (i = 0; i < 3; ++i) {
            if (rotate_index(d->handle) >= 0) column[i] = winzigizmo_quat_rotate(rotation(d), column[i]);
            else if (along_world(d)) column[i] = stretched(d, column[i]);
            else column[i] = mul(column[i], d->value[i]);
        }
    }
    for (i = 0; i < 4; ++i) {
        m[i * 4] = column[i].x;
        m[i * 4 + 1] = column[i].y;
        m[i * 4 + 2] = column[i].z;
    }
}
