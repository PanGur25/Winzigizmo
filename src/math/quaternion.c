#include "quaternion.h"
#include "vector.h"

winzigizmo_quat winzigizmo_quat_axis_angle(winzigizmo_vec3 axis, float radians)
{
    quat q;
    float s = sinf(radians * 0.5f);
    q.x = axis.x * s; q.y = axis.y * s; q.z = axis.z * s;
    q.w = cosf(radians * 0.5f);
    return q;
}

winzigizmo_quat winzigizmo_quat_mul(winzigizmo_quat a, winzigizmo_quat b)
{
    quat q;
    q.x = a.x * b.w + a.w * b.x + a.y * b.z - a.z * b.y;
    q.y = a.y * b.w + a.w * b.y + a.z * b.x - a.x * b.z;
    q.z = a.z * b.w + a.w * b.z + a.x * b.y - a.y * b.x;
    q.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return q;
}

winzigizmo_vec3 winzigizmo_quat_rotate(winzigizmo_quat q, winzigizmo_vec3 v)
{
    vec3 u = v3(q.x, q.y, q.z);
    vec3 t = mul(cross(u, v), 2);
    return add(madd(v, t, q.w), cross(u, t));
}

quat wz_quat_norm(quat q)
{
    float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (l < 1e-12f) { q.x = q.y = q.z = 0; q.w = 1; return q; }
    q.x /= l; q.y /= l; q.z /= l; q.w /= l;
    return q;
}
