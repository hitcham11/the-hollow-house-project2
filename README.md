# The Hollow House — Project 2

A small OpenGL 3.3 world-navigation game made from the provided GLFW/GLAD starter. The theme is a haunted mansion with two rooms: a library and a boiler room.

## Open and run

1. Open HauntedMansion.sln in Visual Studio.
2. Choose Debug and x64.
3. Select Local Windows Debugger. The program loads its room models and textures from the Assets folder beside the executable.

main.cpp contains the game logic, model loading, camera, interaction rules, shaders, and HUD. src/glad.cpp and the headers are the starter OpenGL support files.

## Controls

- W, A, S, D: move around the room
- Arrow keys: turn and tilt the view
- E: inspect the nearest object you are facing
- Tab: switch between the library and boiler room at any time
- V: switch between first-person and third-person camera
- H: toggle horror effects
- 1, 2, 3, 4: top, front, side, and perspective camera
- Click the four camera buttons at the top of the window to select a view

The four inspectable objects are the bookcase and reading table in the library, and the boiler and gear stand in the boiler room. Walk close and face one, then press E. The camera moves in for a few seconds, the object moves, and the camera returns.

## Project layout

- main.cpp: game, shaders, navigation, lighting, object interactions, and HUD
- Assets/Models: 16 room props plus the player, each as an OBJ model
- Assets/Textures: a matching PPM texture for every OBJ model
- MakeAssets.ps1: recreates the simple OBJ models and textures
- include, External/include, lib, src: GLAD and GLFW starter dependencies

The meshes are simple low-poly arrangements of boxes, with generated timber/metal textures. That keeps the models easy to inspect and edit while still loading them as OBJ files at runtime.

## Video still to record

The brief also asks for a 2–5 minute narrated demonstration. A logo and editable narration outline are in the Video folder. Replace the three student-name placeholders and record the demonstration separately. The source archive does not contain a video.

