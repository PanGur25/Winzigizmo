/* Outlines of the handles on screen, shared by picking and drawing. The points have
   pixels in x and y and the depth in z. */
#ifndef WZ_SHAPES_H
#define WZ_SHAPES_H

#include "layout.h"

#define RING_SEGMENTS 64

/* Handle proportions, in units of the gizmo size */
#define CONE_LENGTH     0.17f
#define CONE_RADIUS     0.068f
#define CUBE_HALF       0.055f
#define PLANE_CENTER    0.40f
#define PLANE_HALF      0.085f
#define SCALE_INNER     0.50f   /* cube position when arrows are shown as well */
#define VIEW_RING       1.20f

/* How far along its axis the scale cube sits, in units of the gizmo size */
float wz_scale_reach(const layout *l, int i);

/* The solid shapes return the number of points */
/* Silhouette of the pyramid at the tip of a translation axis */
int wz_cone_shape(const winzigizmo *g, const layout *l, int i, vec3 out[6]);
/* Silhouette of the cube at the tip of a scale axis */
int wz_cube_shape(const winzigizmo *g, const layout *l, int i, float factor, vec3 out[9]);
/* Quad in the plane whose normal is axis i */
void wz_plane_shape(const winzigizmo *g, const layout *l, int i, float factor, vec3 out[4]);

/* Point of a circle around pos; u is the zero angle, v is +90 degrees */
vec3 wz_ring_point(const winzigizmo *g, vec3 pos, vec3 u, vec3 v, float radius, float angle);
/* Ring i of the rotate group; 3 is the view ring. The other three lie on one ball. "behind" is
   above 0 for the points on its far side, below 0 on the near one. Where two rings meet on
   the screen but not in space, one of them is always on the far side. */
void wz_ring_shape(const winzigizmo *g, const layout *l, int i, vec3 out[RING_SEGMENTS], float behind[RING_SEGMENTS]);

#endif /* WZ_SHAPES_H */
