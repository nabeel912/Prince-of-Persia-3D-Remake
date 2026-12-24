# Prince of Persia 3D Remake

**The 1989 DOS game, played in real 3D. One button changes the look while you play.**

![The same moment in four looks](docs/four-looks.jpg)

Watch the video: https://youtu.be/O7oN7OP3f_4

## Play
1. Download `PrinceOfPersia3D.exe` from [Releases](../../releases/latest). It is one file: nothing to install.
2. Start it and give it **your own** copy of the DOS game: `PRINCE.EXE`, or the ZIP it came in.

Windows 10 or 11 and a graphics card with OpenGL 3.3. Made and tuned on an RTX 2070 SUPER.

**F5 / L2** changes the look: 3D with a free camera, 3D in the perspective of 1989, Enhanced, the original in detail, 1989. **F1** shows 1989 and brings 3D back. **F4 / Start** opens the settings.

## What is open and what is not
This project is **partly open source**.

| Open (MIT), in this repository | Closed, only inside the program |
|---|---|
| `ourdos.cpp`: a small DOS computer in one file (8086, VGA, Sound Blaster, FM music, DOS calls) | The hero and the guards: bodies, clothes, every move |
| `unzip.h`: a small ZIP reader | Free movement, sword fighting, the ULTRA |
| `headless.cpp`: runs the game without a window, for tests | The 3D world, light, looks and sounds |

## Try the open part
```
g++ -O2 -std=gnu++17 ourdos.cpp headless.cpp -o ourdos
./ourdos /path/to/PRINCE.EXE 2000 out "" 300,900,1500
```
It runs 2000 pictures of the game without a window, writes three of them (`out_00300.ppm` ...) and the sound (`out.wav`). Another front end can use the machine through the few functions in `core_api.h`.

## Not included
**No game files.** You need your own copy. Please do not ask for them or link to them here.

Unofficial, non-commercial fan project, not connected with Ubisoft or Jordan Mechner. *Prince of Persia* is a trademark of its owner.
