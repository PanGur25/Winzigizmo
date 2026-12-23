/* Which handle is under the mouse. */
#ifndef WZ_PICKING_H
#define WZ_PICKING_H

#include "../handles/layout.h"

/* Puts the handles of this gizmo up for g->candidate; the best score of the frame wins */
void wz_pick(winzigizmo *g, uint32_t id, const layout *l);

#endif /* WZ_PICKING_H */
