# Winzigizmo

**English** · [Українська](README.uk.md)

<p align="center">
  <img src="_Documents/gallery/gizmo.png" alt="Translation, rotation, scale"/>
</p>

Winzigizmo is a small, self-contained gizmo library, like the ones in the editors of game engines. It moves, rotates
and scales objects in 3D. It is written in plain C99 and has no dependencies. It does not draw anything itself:
every frame it gives a list of 2D shapes and labels in pixels, and the program draws them any way it likes.

It is based on [tinygizmo](https://github.com/ddiakopoulos/tinygizmo), rewritten from C++11 to C. The screen-space
handles are made in the spirit of [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo).

## Features

- Translation along an axis, in a plane and parallel to the screen
- Rotation around the axes and around the view direction
- Scale along an axis, in a plane and uniform
- Handles that are always at hand: one that would point away from the camera moves to the other side of its axis
  and becomes paler, with a dashed line
- Rings with depth: the far side is paler and lies under the near one
- Axes of the object or of the world
- Any set of handles: `WINZIGIZMO_TRANSLATE`, `WINZIGIZMO_ROTATE`, `WINZIGIZMO_SCALE`, all together
  (`WINZIGIZMO_UNIVERSAL`) or single ones, for example `WINZIGIZMO_TRANSLATE_X | WINZIGIZMO_ROTATE_Y`
- Snapping to a step for translation, rotation and scale: `g.snap`
- Size, thickness, colors and a label with the current change: `g.style`
- Canceling a drag, which returns the object to where it began: `frame.cancel`
- Several gizmos at once: only the nearest handle reacts to the mouse
- Perspective and orthographic cameras, any depth range
- Column-major and row-major matrices, clip space with Y up or down, reversed depth: `g.convention`
- Depth of every point, so that the scene can cover the gizmo: `g.depths`

## Building

`build.bat` (needs MSVC) makes `build\winzigizmo.lib` and the tests `build\winzigizmo_test.exe`.
For another compiler, add all `.c` files from `src` and its subfolders to your project and set `include` as
a path for headers.

## Usage

```c
#include "winzigizmo.h"

winzigizmo g;
winzigizmo_transform t = winzigizmo_transform_identity();

winzigizmo_init(&g); /* once */

/* every frame */
winzigizmo_frame frame = {0};
frame.view = view; /* float[16], column-major, as in OpenGL */
frame.proj = proj;
frame.w = width;   /* viewport, pixels */
frame.h = height;
frame.mouse_x = mouse_x;
frame.mouse_y = mouse_y;
frame.mouse_down = left_button;
frame.mouse_over = 1; /* 0 when the interface covers the mouse */

winzigizmo_begin(&g, &frame);
if (winzigizmo_manipulate(&g, winzigizmo_id("cube"),
        WINZIGIZMO_TRANSLATE, WINZIGIZMO_LOCAL, &t)) {
    /* t has changed */
}

for (int i = 0; i < g.cmd_count; ++i) {
    const winzigizmo_cmd *c = &g.cmds[i];
    const winzigizmo_vec2 *p = g.points + c->first; /* c->count points */
    switch (c->type) {
    case WINZIGIZMO_CMD_POLYGON:  /* filled convex polygon */ break;
    case WINZIGIZMO_CMD_POLYLINE: /* line, c->thickness thick */ break;
    case WINZIGIZMO_CMD_TEXT:     /* c->text at the point p[0] */ break;
    }
}

winzigizmo_free(&g); /* at the end */
```

- Do you have a 4x4 matrix instead of `winzigizmo_transform`? Then use `winzigizmo_manipulate_matrix`. A skewed matrix stays skewed.
- Scale along the axes of the world skews a turned object. Only a matrix can hold that; in `winzigizmo_transform` the
  object keeps its rotation and only the lengths of its own axes change.
- Matrices that are not like those of OpenGL are described once, after `winzigizmo_init`:
  `g.convention = WINZIGIZMO_ROW_MAJOR | WINZIGIZMO_CLIP_Y_DOWN | WINZIGIZMO_REVERSED_Z`, only the needed ones.
- `winzigizmo_is_over` and `winzigizmo_is_using` tell that the gizmo has the mouse: do not select objects or turn
  the camera then. Call them after `winzigizmo_manipulate`.

## What is where

| Place | What it is |
|---|---|
| `include/winzigizmo.h` | The only public header |
| `src/winzigizmo.c` | The context and the calls of every frame |
| `src/camera.*` | Camera: world → screen, rays from the mouse |
| `src/math/` | General math: scalars, vectors, quaternions, transforms |
| `src/handles/` | Handles: where the gizmo stands, the outlines of the handles |
| `src/interaction/` | Picking a handle with the mouse, dragging, applying the change |
| `src/draw/` | The list of shapes and the drawing itself |
| `tests/winzigizmo_test.c` | Tests with a simulated mouse |

Public names begin with `winzigizmo_` / `WINZIGIZMO_`, internal functions shared by several files begin with `wz_`.

The changes are in [CHANGELOG.md](CHANGELOG.md), the plans in [TODO.md](_Documents/TODO.md).

## Credits

Winzigizmo grew out of [tinygizmo](https://github.com/ddiakopoulos/tinygizmo) by Dimitri Diakopoulos and contributors.
tinygizmo itself relied on the reference implementations in [workbench](https://github.com/sgorsten/workbench).

## License

Your choice: public domain ([Unlicense](https://unlicense.org)) or the Boost Software License 1.0.
The full text is in [LICENSE](LICENSE).
