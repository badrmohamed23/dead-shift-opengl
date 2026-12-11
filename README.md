# Dark Passenger — DMET502 Project 2 (Fantastic 3.5)

Two rooms you can walk around in: Dexter's apartment and the kill room.

## Controls

| Key | Action |
|---|---|
| W / A / S / D | Move |
| Arrow keys | Turn and look up/down |
| E | Interact with the object you are looking at (you must be close enough and facing it) |
| Tab | Switch room |
| 1 / 2 / 3 | Top / front / side view (you can still walk) |
| 4 | Back to normal view; when already there, switches between first and third person |
| L | Change the ceiling lamp colour |
| H | Horror mode on/off |
| Esc | Quit |

You can also click the four buttons at the bottom of the screen.

## Interactive objects

| Apartment | Animation | Kill room | Animation |
|---|---|---|---|
| Shisha | glows | Surgical lamp | glows |
| Tul8te cutout | grows | M99 syringe | grows |
| Blood slides | slide out | Garbage bag | slides out |
| Walkman | spins | Katanas | spin |

Each object has its own `range`, `viewAngle`, `cameraDistance` and `cameraAngle`, set in the `objects` table near the top of `main.cpp`. During an interaction the camera frames the object for 3 seconds, the animation plays and the object returns to how it was.

## Where things are in main.cpp

- `objects` table: every model, its position, rotation, size and interaction settings.
- `processInput`: time-based movement and the room boundaries.
- `keyCallback` / `mouseButtonCallback`: keys and button clicks.
- `setLights`: directional (moon), point (ceiling lamp) and spot (flashlight) lights, plus horror flicker.
- `setupCamera`: first/third person, inspection camera, and the top/front/side views (`glm::ortho`).
- `drawObjects`: model matrices and the four animation types.

The shaders are `model.vert` / `model.frag` (Lab 5 lighting) and `button.vert` / `button.frag` (the on-screen buttons).

## Building

**Visual Studio:** open `Template.sln`, choose `Debug | x64`, and press F5. `assimp-vc143-mt.dll` must be next to the project files (it already is).

**MinGW (g++):** run `build.bat`. This needs the static libraries in `deps/install`, which were built once from the GLFW and Assimp sources. It produces `DarkPassenger.exe`.

Run the game from the project folder so it can find `models/`, `textures/`, `sounds/`, `ui/` and the shader files.
