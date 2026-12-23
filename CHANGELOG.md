# Changelog

All notable changes of Winzigizmo. The form follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), the version numbers follow
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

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

[1.0.0]: https://github.com/PanGur25/Winzigizmo
