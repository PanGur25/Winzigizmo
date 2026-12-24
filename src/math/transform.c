/* Transform <-> matrix. */
#include "transform.h"
#include "quaternion.h"
#include "vector.h"

void wz_transpose(const float from[16], float to[16])
{
    int i;
    for (i = 0; i < 16; ++i) to[i] = from[i % 4 * 4 + i / 4];
}

winzigizmo_transform winzigizmo_transform_identity(void)
{
    winzigizmo_transform t;
    t.position = v3(0, 0, 0);
    t.orientation.x = t.orientation.y = t.orientation.z = 0;
    t.orientation.w = 1;
    t.scale = v3(1, 1, 1);
    return t;
}

void winzigizmo_transform_to_matrix(const winzigizmo_transform *t, float m[16])
{
    vec3 x = mul(winzigizmo_quat_rotate(t->orientation, v3(1, 0, 0)), t->scale.x);
    vec3 y = mul(winzigizmo_quat_rotate(t->orientation, v3(0, 1, 0)), t->scale.y);
    vec3 z = mul(winzigizmo_quat_rotate(t->orientation, v3(0, 0, 1)), t->scale.z);
    m[0]  = x.x; m[1]  = x.y; m[2]  = x.z; m[3]  = 0;
    m[4]  = y.x; m[5]  = y.y; m[6]  = y.z; m[7]  = 0;
    m[8]  = z.x; m[9]  = z.y; m[10] = z.z; m[11] = 0;
    m[12] = t->position.x; m[13] = t->position.y; m[14] = t->position.z; m[15] = 1;
}

void winzigizmo_transform_from_matrix(winzigizmo_transform *t, const float m[16])
{
    vec3 x = v3(m[0], m[1], m[2]), y = v3(m[4], m[5], m[6]), z = v3(m[8], m[9], m[10]);
    quat q;
    float tr;

    t->position = v3(m[12], m[13], m[14]);
    t->scale = v3(len(x), len(y), len(z));
    if (dot(cross(x, y), z) < 0) { t->scale.x = -t->scale.x; x = mul(x, -1); } /* mirrored */

    x = norm(x);
    y = norm(sub(y, mul(x, dot(x, y))));
    z = cross(x, y);

    tr = x.x + y.y + z.z;
    if (tr > 0) {
        q.w = 1 + tr; q.x = y.z - z.y; q.y = z.x - x.z; q.z = x.y - y.x;
    } else if (x.x > y.y && x.x > z.z) {
        q.x = 1 + x.x - y.y - z.z; q.w = y.z - z.y; q.y = y.x + x.y; q.z = z.x + x.z;
    } else if (y.y > z.z) {
        q.y = 1 + y.y - x.x - z.z; q.w = z.x - x.z; q.x = y.x + x.y; q.z = z.y + y.z;
    } else {
        q.z = 1 + z.z - x.x - y.y; q.w = x.y - y.x; q.x = z.x + x.z; q.y = z.y + y.z;
    }
    t->orientation = wz_quat_norm(q);
}
