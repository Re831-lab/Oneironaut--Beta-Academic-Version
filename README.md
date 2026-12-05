# Oneironaut

A 3D first-person lucid dream game built with C++, FreeGLUT, OpenGL, DevIL, and Assimp.
Academic project for the Computer Graphics course (2025/2026).

You play Noira, a girl who knows she is dreaming but cannot wake up. To escape, she must travel through three dream worlds and find the golden gate in each one. The core rule: never walk the same place twice. Every revisit drains the breath meter, and if it reaches zero, the dream swallows you.

## Controls

| Key | Action |
| --- | --- |
| W A S D | Move |
| Space | Run |
| Mouse | Look |
| Enter | Start (title screen) |
| P | Pause |
| R | Restart the current dream |
| F | Fullscreen |
| Esc | Quit |

## Graphics concepts

- Camera: `gluLookAt`, perspective projection, mouse look
- Geometry with Vertex Buffer Objects (and an index buffer for the arm model)
- Lighting and materials: the 7 nearest lamps plus one ambient light each frame
- Texture mapping with DevIL
- Hierarchical modeling with `glPushMatrix` / `glPopMatrix`
- 2D HUD and live map with `gluOrtho2D`
- Grid-based collision with wall sliding
- Procedural maze generation (recursive backtracker + BFS) and a data-driven level system

## Project structure

- `src/` : source files
- `media/` : wall and floor textures for the three dreams
- `models/` : arm model and texture
- `libs/` : copies of DevIL, FreeGLUT, and GLEW (Windows SDKs, not used by CMake)

## Build (Windows, x64)

This project uses [vcpkg](https://github.com/microsoft/vcpkg) for its libraries.

1. Install vcpkg (this project expects it in `C:/dev/vcpkg`) and run:
   `vcpkg install assimp glew freeglut devil --triplet x64-windows`
2. Configure and build with CMake in **Debug x64**:
   `cmake -B build -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake`
   `cmake --build build --config Debug`
3. Make sure the vcpkg debug DLLs (`C:/dev/vcpkg/installed/x64-windows/debug/bin`) are next to the executable.
4. Run the executable from the project folder, so `media/` and `models/` are found.

## Author

Rasha Zreiq
