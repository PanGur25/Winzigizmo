/* Puts the change of a drag onto the object it began with. */
#ifndef WZ_APPLY_H
#define WZ_APPLY_H

#include "winzigizmo.h"

/* Writes only the part that the handle changes: position, orientation or scale */
void wz_apply_to_transform(const winzigizmo_drag *d, winzigizmo_transform *t);
/* Column-major. Begins with d->matrix, so nothing in it gets lost, shear included */
void wz_apply_to_matrix(const winzigizmo_drag *d, float m[16]);

#endif /* WZ_APPLY_H */
