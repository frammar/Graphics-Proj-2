# Graphics Project 2 – 3D World Navigation (Horror Hospital)

DMET 502 Computer Graphics, Winter 2026, Project 2.
Theme: an abandoned, survival-horror hospital (two scenes).

## Build
Open `Template.sln` in Visual Studio, choose **Debug | x64**, build and run.
Includes, libraries (GLFW, Assimp) and GLM are in `include/`, `External/include/` and `lib/`.
The Assimp DLL is copied next to the exe automatically after each build.

## Layout
- `main.cpp`, `camera.h`, `shader.h`, `model.h`, `mesh.h`, `model.vert/.frag`: starting code from the Lab 4 (3D models) template
- `models/`: 3D models (`.obj`/`.fbx`) with their textures
- `reference/lab4`, `reference/lab5`: lab code (camera, LearnOpenGL lighting chapters) kept for reference only, not compiled

## Deadline
Saturday, December 12, 2026 @ 11:59 PM
