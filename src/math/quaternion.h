/* Quaternions. The other operations are public, see winzigizmo.h. */
#ifndef WZ_QUATERNION_H
#define WZ_QUATERNION_H

#include "winzigizmo.h"

typedef winzigizmo_quat quat;

/* Unit length; identity when q is close to zero */
quat wz_quat_norm(quat q);

#endif /* WZ_QUATERNION_H */
