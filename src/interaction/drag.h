/* Turns mouse movement into a change of the transform. */
#ifndef WZ_DRAG_H
#define WZ_DRAG_H

#include "../handles/layout.h"

/* Leaves g->drag.id at 0 when the drag cannot start from here */
void wz_drag_start(winzigizmo *g, uint32_t id, int handle, const layout *l, const winzigizmo_transform *t);
/* Writes the new transform, or the starting one on cancel */
void wz_drag_update(winzigizmo *g, winzigizmo_transform *t);

#endif /* WZ_DRAG_H */
