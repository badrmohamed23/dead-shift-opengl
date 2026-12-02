# Dead Shift

Dead Shift is a keyboard-driven 3D horror exploration game built in C++ with OpenGL 3.3 Core. Explore the Triage Lobby and Morgue Ward of an abandoned hospital and inspect four pieces of equipment to finish the shift.

![Abandoned hospital corridor from the Dead Shift title screen](corridor.png)

## Highlights

- Two explorable rooms with 16 distinct low-poly props loaded from a bundled OBJ asset.
- Four animated inspections with distance and viewing-angle checks, automatic camera framing, and camera restoration.
- First-person, third-person, and three overview cameras.
- Custom GLSL lighting with directional, point, and spotlight sources. Horror Mode adds flickering lights, camera shake, and prop movement.
- Looping title and in-game ambience with independent background and game-effect volume controls.

## Build and run

On Windows, install MinGW with `g++` and `windres` on your PATH. A graphics driver supporting OpenGL 3.3 Core is required.

```powershell
.\build.ps1
.\DeadShift.exe
```

The build embeds the title image, OBJ meshes, and background audio in the executable.

## Controls

| Key | Action |
| --- | --- |
| Enter | Start the shift |
| WASD | Walk |
| Arrow keys | Look around |
| E | Inspect nearby equipment while facing it |
| Tab | Switch hospital rooms |
| 1 / 2 / 3 | Top / Front / Side camera |
| 4 | Return to perspective view or toggle first and third person |
| H | Toggle Horror Mode |
| M | Toggle master mute |
| Esc | Return to the title screen |

## Audio credit

*horror bells 11x.wav* by klankbeeld, via Freesound, is used under CC BY 4.0. The game loops a mono conversion of the full-length public preview with brief fades at the loop boundary. [Track](https://freesound.org/people/klankbeeld/sounds/582728/) · [License](https://creativecommons.org/licenses/by/4.0/)
