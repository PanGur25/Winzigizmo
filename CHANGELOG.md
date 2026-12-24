# Changelog

All notable changes of Winzigizmo. The form follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), the version numbers follow
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.1.0] - 2026-12-24

### Added

- Handles are always on the side of the camera. One that would point away from it moves to the negative side of its
  axis and becomes paler, its line is dashed. During a drag the handles stay where they are.
- Other matrices: `convention` with `WINZIGIZMO_ROW_MAJOR`, `WINZIGIZMO_CLIP_Y_DOWN` and `WINZIGIZMO_REVERSED_Z`.
- `depths`: the depth of every point, to let the objects of the scene cover the gizmo.

### Changed

- The rings are drawn by depth: the far side is paler and lies under everything else, the near side on top. Where two
  rings cross, the mouse takes the near one. Before, the ring of Z always covered the others.
- Scale follows the axes of the world with `WINZIGIZMO_WORLD`. Before, it always followed the axes of the object.
  A matrix is scaled exactly; `winzigizmo_transform` keeps its rotation, its own axes get the new lengths.

### Fixed

- `winzigizmo_manipulate_matrix()` keeps the shear of the matrix. Before, a change lost it.

## [1.0.0] - 2026-12-23

The first edition of Winzigizmo. It grew out of
[tinygizmo](https://github.com/ddiakopoulos/tinygizmo), rewritten from C++11 to C99.
The changes below are compared with tinygizmo.

### Added

- A ring that rotates around the view direction.
- Scale in a plane.
- Any set of handles at once, `WINZIGIZMO_UNIVERSAL` shows translation, rotation and scale together.
- Work with a 4x4 matrix: `winzigizmo_manipulate_matrix()`.
- A label with the current change, the swept angle and the trail of the object during a drag.
- Canceling a drag: `frame.cancel`.
- Style: size, thickness, colors, label.
- Right- and left-handed coordinate systems, any axis up, perspective and orthographic cameras.
- Tests with a simulated mouse.

### Changed

- The output is a list of 2D polygons, lines and labels in pixels instead of triangles in the world.
- Uniform scale has its own handle instead of the Ctrl key.
- The gizmo always keeps its size on the screen.
- The code is split by topic: math, handles, interaction, drawing.

### Removed

- Built-in hotkeys: the program chooses the mode itself.
- The example on GLFW.

[1.1.0]: https://github.com/PanGur25/Winzigizmo
[1.0.0]: https://github.com/PanGur25/Winzigizmo
