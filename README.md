# Graphics Project 2 – 3D World Navigation (Horror Hospital)

DMET 502 Computer Graphics, Winter 2026, Project 2.
Theme: an abandoned, survival-horror hospital (two scenes).

## Build
Open `Template.sln` in Visual Studio, choose **Debug | x64**, build and run.
Includes, libraries (GLFW, Assimp) and GLM are in `include/`, `External/include/` and `lib/`.
The Assimp DLL is copied next to the exe automatically after each build.
Sound uses miniaudio (`include/miniaudio.h`, one open-source header, public domain / MIT-0) in place of
the irrKlang library from LearnOpenGL's Audio chapter, which can no longer be downloaded. Sound files go in `sounds/`.

## Layout
- `main.cpp`: window, main loop, input, scene switching
- `camera.h`, `shader.h`, `model.h`, `mesh.h`: from the Lab 4 (3D models) template
- `player.h`: the player (position, facing, speed, model, first/third person)
- `scene.h`: `SceneObject` and `Scene` (objects, interactables, bounds, lights, player start)
- `interactable.h`: interactive objects (range, view angle, camera focus, animation, reset values)
- `scene_lobby.h`, `scene_surgery.h`: build the two rooms
- `horror.h`: horror effect toggle
- `ui.h`: the Top / Front / Side / Perspective view buttons
- `shaders/`: `lighting.vert/.frag` (models), `ui.vert/.frag` (buttons)
- `models/`: 3D models (`.obj`/`.fbx`) with their textures: `player/`, `lobby/`, `surgery/`; credits in `models/CREDITS.txt`
- `textures/ui/`: button images
- `reference/lab4`, `reference/lab5`: lab code (camera, LearnOpenGL lighting chapters) kept for reference only, not compiled

