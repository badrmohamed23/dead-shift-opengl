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

Walk up to an object and look at it. An **E** prompt appears at the bottom of the screen. Press E and the camera glides over to frame the object for 3 seconds while it animates and plays its own sound, with a caption. Then it goes back to how it was.

| Room | Object | What happens | Animation type |
|---|---|---|---|
| Apartment | AC unit | Dexter's blood-slide box slides out from inside the AC, then back in | `SLIDE_OUT` (translation) |
| Apartment | Walkman (on the coffee table) | plays a short tune and pulses to the beat | `BEAT` (scale) |
| Apartment | Shisha (next to the sofa) | the coal glows, water bubbles | `GLOW` (colour) |
| Apartment | Tul8te cutout (by the door) | poked, it wobbles on its base | `ROCK` (rotation) |
| Kill room | Surgical lamps | switch on: they glow and the room light turns bright white over the table | `LIGHT_UP` (colour + light) |
| Kill room | Katanas (on the wall) | come off the wall mount with a metal "shing" | `SLIDE_OUT` (translation) |
| Kill room | M99 syringe (on the table) | picked up, turned around, put back | `LIFT` (translation + rotation) |
| Kill room | Garbage bag | something inside it struggles | `SHAKE` (rotation) |

Each object has its own `range`, `viewAngle`, `cameraDistance` and `cameraAngle` in the `objects` table at the top of `main.cpp`. Its `key` names its sound (`sounds/obj_<key>.wav`) and its prompt and caption images (`ui/prompt_<key>.png`, `ui/caption_<key>.png`).

## Where things are in main.cpp

- `objects` table: every model, its position, rotation, size and interaction settings.
- `processInput` / `pushOutOf`: time-based movement, the room boundaries, and not walking through furniture.
- `keyCallback` / `mouseButtonCallback`: keys and button clicks.
- `setLights`: directional (moon), point (ceiling lamp) and spot (flashlight) lights, plus horror flicker.
- `setupCamera`: first/third person, inspection camera, and the top/front/side views (`glm::ortho`).
- `drawObjects`: model matrices and the animation of each type (one `switch`).
- `drawOverlay`: the view buttons, the E prompt, the caption and the crosshair.

The shaders are `model.vert` / `model.frag` (Lab 5 lighting) and `button.vert` / `button.frag` (the on-screen buttons).

## Building

**Visual Studio:** open `Template.sln`, choose `Debug | x64`, and press F5. `assimp-vc143-mt.dll` must be next to the project files (it already is).

**MinGW (g++):** run `build.bat`. This needs the static libraries in `deps/install`, which were built once from the GLFW and Assimp sources. It produces `DarkPassenger.exe`.

## Regenerating assets

- `python tools/make_sounds.py sounds` builds every sound effect (footsteps, horror, the object sounds).
- `python tools/make_ui.py ui` builds the buttons, prompts and captions. Edit the `TEXT` table there to change a prompt or caption.

Run the game from the project folder so it can find `models/`, `textures/`, `sounds/`, `ui/` and the shader files.
