/* winzigizmo - immediate-mode 3D transform gizmo in plain C99.
 *
 * A C rewrite of the ideas in tinygizmo (public domain, Dimitri Diakopoulos),
 * with screen-space handles in the spirit of ImGuizmo. No dependencies, no
 * rendering: every frame the library produces a list of 2D polygons, polylines
 * and labels in pixels, and the program draws that list any way it likes.
 *
 * Conventions: matrices are column-major float[16] (OpenGL layout), vectors are
 * columns, screen origin is top-left. Right- and left-handed views, perspective
 * and orthographic projections and any depth range all work. For other matrices
 * see enum winzigizmo_convention.
 *
 * Per frame:
 *     winzigizmo_begin(&g, &frame);
 *     winzigizmo_manipulate(&g, winzigizmo_id("crate"), WINZIGIZMO_TRANSLATE, WINZIGIZMO_LOCAL, &t);
 *     ... draw g.cmds ...
 *
 * This is free and unencumbered software released into the public domain.
 * For more information, please refer to <http://unlicense.org>
 */
#ifndef WINZIGIZMO_H
#define WINZIGIZMO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct winzigizmo_vec2 { float x, y; } winzigizmo_vec2;
typedef struct winzigizmo_vec3 { float x, y, z; } winzigizmo_vec3;
typedef struct winzigizmo_quat { float x, y, z, w; } winzigizmo_quat;
typedef struct winzigizmo_color { float r, g, b, a; } winzigizmo_color;

/* Applied as scale, then rotation, then translation. */
typedef struct winzigizmo_transform {
    winzigizmo_vec3 position;
    winzigizmo_quat orientation;
    winzigizmo_vec3 scale;
} winzigizmo_transform;

/* Which handles to show. Combine freely. A single bit also names one handle. */
enum winzigizmo_op {
    WINZIGIZMO_TRANSLATE_X    = 1 << 0,
    WINZIGIZMO_TRANSLATE_Y    = 1 << 1,
    WINZIGIZMO_TRANSLATE_Z    = 1 << 2,
    WINZIGIZMO_TRANSLATE_YZ   = 1 << 3,
    WINZIGIZMO_TRANSLATE_ZX   = 1 << 4,
    WINZIGIZMO_TRANSLATE_XY   = 1 << 5,
    WINZIGIZMO_TRANSLATE_VIEW = 1 << 6,   /* white circle: move parallel to the screen */
    WINZIGIZMO_ROTATE_X       = 1 << 7,
    WINZIGIZMO_ROTATE_Y       = 1 << 8,
    WINZIGIZMO_ROTATE_Z       = 1 << 9,
    WINZIGIZMO_ROTATE_VIEW    = 1 << 10,  /* outer white ring: rotate around the view axis */
    WINZIGIZMO_SCALE_X        = 1 << 11,
    WINZIGIZMO_SCALE_Y        = 1 << 12,
    WINZIGIZMO_SCALE_Z        = 1 << 13,
    WINZIGIZMO_SCALE_YZ       = 1 << 14,
    WINZIGIZMO_SCALE_ZX       = 1 << 15,
    WINZIGIZMO_SCALE_XY       = 1 << 16,
    WINZIGIZMO_SCALE_XYZ      = 1 << 17,  /* white circle: uniform scale */

    WINZIGIZMO_TRANSLATE = 0x7F,
    WINZIGIZMO_ROTATE    = WINZIGIZMO_ROTATE_X | WINZIGIZMO_ROTATE_Y | WINZIGIZMO_ROTATE_Z,
    WINZIGIZMO_SCALE     = 0x7F << 11,
    /* Everything at once. The planes and the circle translate here, because
       the scale versions would sit in exactly the same place. */
    WINZIGIZMO_UNIVERSAL = WINZIGIZMO_TRANSLATE | WINZIGIZMO_ROTATE
                         | WINZIGIZMO_SCALE_X | WINZIGIZMO_SCALE_Y | WINZIGIZMO_SCALE_Z
};

/* Axes of the handles: those of the object or those of the world.
 *
 * Scaling a turned object along the axes of the world skews it. A matrix can hold
 * that, so winzigizmo_manipulate_matrix() does it exactly. winzigizmo_transform has
 * no place for it: there the object keeps its rotation, and its own axes get the
 * new lengths. Without a rotation, or with right angles only, both are the same. */
enum winzigizmo_mode { WINZIGIZMO_LOCAL, WINZIGIZMO_WORLD };

/* What the matrices of the program look like, for winzigizmo.convention. Combine
   freely; 0 is OpenGL. Matrices of Direct3D with row vectors (DirectXMath) lie in
   memory just like those of OpenGL and need nothing here. */
enum winzigizmo_convention {
    WINZIGIZMO_ROW_MAJOR   = 1 << 0,  /* row by row, the translation in m[3], m[7], m[11] */
    WINZIGIZMO_CLIP_Y_DOWN = 1 << 1,  /* clip space has Y down, as in Vulkan */
    WINZIGIZMO_REVERSED_Z  = 1 << 2   /* near objects have the larger depth */
};

typedef struct winzigizmo_style {
    float size;                /* axis length and ring radius, pixels */
    float line_thickness;
    float circle_radius;       /* centre circle, pixels */
    float pick_tolerance;      /* how far from a line the mouse still grabs it, pixels */
    float inactive_alpha;      /* opacity of the other handles during a drag */
    int   show_text;           /* label with the current change during a drag */
    winzigizmo_color axis[3];  /* X, Y, Z */
    winzigizmo_color neutral;  /* centre circle and view ring */
} winzigizmo_style;

/* Snapping steps; 0 disables. Steps count from where the drag began. */
typedef struct winzigizmo_snap {
    float translate;  /* world units */
    float rotate;     /* radians */
    float scale;      /* step of the scale factor, 0.1 = 10% */
} winzigizmo_snap;

/* ---- output ---- */

enum winzigizmo_cmd_type { WINZIGIZMO_CMD_POLYGON, WINZIGIZMO_CMD_POLYLINE, WINZIGIZMO_CMD_TEXT };

typedef struct winzigizmo_cmd {
    int type;
    int first, count;  /* range in winzigizmo.points; polygons are convex and
                          clockwise on screen; text uses one point */
    int closed;        /* polyline: join the last point to the first */
    int antialias;     /* polygon: 0 when it shares an edge with another */
    float thickness;
    winzigizmo_color color;
    char text[48];     /* UTF-8 */
} winzigizmo_cmd;

/* ---- input ---- */

typedef struct winzigizmo_frame {
    const float *view;       /* world -> view; only read during winzigizmo_begin */
    const float *proj;       /* view -> clip */
    float x, y, w, h;        /* viewport, pixels */
    float mouse_x, mouse_y;  /* same space as the viewport */
    int mouse_down;          /* left button is held */
    int mouse_over;          /* viewport is under the mouse, not covered by UI */
    int cancel;              /* abort the drag and restore the starting transform */
} winzigizmo_frame;

/* ---- context ---- */

typedef struct winzigizmo_hit { uint32_t id; int handle; float score; } winzigizmo_hit;

typedef struct winzigizmo_drag {
    uint32_t id;              /* 0: no drag */
    int handle, seen;
    winzigizmo_transform start;
    int mode;                 /* enum winzigizmo_mode */
    float matrix[16];         /* start, when a matrix is manipulated */
    float side[3];            /* 1 or -1: side of each axis the handles are on */
    winzigizmo_vec3 axes[3];  /* manipulation frame, fixed for the whole drag */
    winzigizmo_vec3 normal;   /* drag plane normal or rotation axis */
    winzigizmo_vec3 hit;      /* world point under the mouse at the start */
    winzigizmo_vec3 u, v;     /* rotation: zero-angle direction and its +90 */
    winzigizmo_vec2 mouse;
    winzigizmo_vec2 tangent;  /* rotation of an edge-on ring: radians per pixel */
    int edge_on;
    float grab;               /* axis parameter at the start */
    float raw_angle;          /* last measured angle */
    float angle;              /* unwrapped total */
    float value[3];           /* applied change, for labels and feedback */
} winzigizmo_drag;

typedef struct winzigizmo {
    /* settings, change at any time */
    winzigizmo_style style;
    winzigizmo_snap snap;
    int convention;            /* enum winzigizmo_convention, for all matrices */

    /* output of the current frame */
    winzigizmo_cmd *cmds;
    int cmd_count;
    winzigizmo_vec2 *points;
    float *depths;             /* one for each point: z / w after the projection. Draw with
                                  it and a depth test to let the scene cover the gizmo */
    int point_count;

    /* internal */
    int cmd_cap, point_cap, depth_cap;
    float vp[16];
    float vx, vy, vw, vh;
    float px_scale;
    int ortho;
    winzigizmo_vec3 eye, forward;
    winzigizmo_vec3 ray_o, ray_d, prev_ray_o, prev_ray_d;
    winzigizmo_vec2 mouse, prev_mouse;
    int down, pressed, can_pick, cancel;
    winzigizmo_hit hot, candidate, grab;
    winzigizmo_drag drag;
} winzigizmo;

void winzigizmo_init(winzigizmo *g);  /* overwrites *g with defaults */
void winzigizmo_free(winzigizmo *g);

void winzigizmo_begin(winzigizmo *g, const winzigizmo_frame *frame);

/* Both return 1 when the transform changed during this call. Several gizmos may
   be shown at once: only the best handle under the mouse reacts. The matrix may
   be skewed and stays so. */
int  winzigizmo_manipulate(winzigizmo *g, uint32_t id, int ops, int mode, winzigizmo_transform *t);
int  winzigizmo_manipulate_matrix(winzigizmo *g, uint32_t id, int ops, int mode, float m[16]);

/* Call after this frame's winzigizmo_manipulate calls. */
int  winzigizmo_is_over(const winzigizmo *g);   /* mouse is on a handle, or dragging */
int  winzigizmo_is_using(const winzigizmo *g);  /* a drag is in progress */
int  winzigizmo_is_using_id(const winzigizmo *g, uint32_t id);

uint32_t winzigizmo_id(const char *name);  /* FNV-1a hash, never 0 */

winzigizmo_transform winzigizmo_transform_identity(void);
void winzigizmo_transform_to_matrix(const winzigizmo_transform *t, float m[16]);  /* column-major */
void winzigizmo_transform_from_matrix(winzigizmo_transform *t, const float m[16]);  /* column-major; drops shear */
winzigizmo_quat winzigizmo_quat_axis_angle(winzigizmo_vec3 unit_axis, float radians);
winzigizmo_quat winzigizmo_quat_mul(winzigizmo_quat a, winzigizmo_quat b);          /* b first */
winzigizmo_vec3 winzigizmo_quat_rotate(winzigizmo_quat q, winzigizmo_vec3 v);

#ifdef __cplusplus
}
#endif
#endif /* WINZIGIZMO_H */
