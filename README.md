# Cut the Nope

Course project for Physical Process Modeling. Cut the rope so the candy reaches Om Nom.

## Demo

![The candy rolls into Om Nom's mouth, then falls into the pit on the next try](./Cut_the_Nope.gif)

## Play on Windows

Download `Cut_the_Nope_Windows_x64.zip` from [Releases](https://github.com/NirsonTheFirst/Cut_the_Nope/releases). Extract it and run `Cut_the_Nope.exe`.

## Build

Use Visual Studio 2022 with the **Desktop development with C++** workload and [SFML 3.1.0 for Visual C++ 2022 x64](https://www.sfml-dev.org/download/sfml/3.1.0/).

1. Extract SFML into `libs/SFML` so it contains `bin`, `include`, and `lib`.
2. Open `Cut_the_Nope.sln`, select **Release | x64**, and press **Ctrl+F5**.

The build copies the SFML DLLs and game assets next to the executable.

## Controls

- **Left mouse button + drag** cuts the rope.
- **Space** or **Esc** starts, pauses, or resumes the simulation.
- **Reset** or **R** resets the scene and restores the default parameters.
- **C** cuts near the candy, **V** cuts in the middle, and **B** cuts the first link by the anchor.
- **Step** or **N** pauses the simulation and advances it by up to 0.05 s (12 physics steps).
- **1–4** run demos with different cut times.
- **Slider** or **+ / -** changes the rope length from 0.10 to 3.80 m.
- The sliders change the physical parameters and reset the scene. The panel shows the current maximum link stretch and the peak for the attempt.
- **Debug** or **D** shows rope points, collision borders, the mouth hit zone, and arrows for velocity and contact normals.
- **F3** shows frame timings. **F4** switches vertical sync on or off.

## Simulation

The rope is a chain of points with maximum link lengths. The physics runs at 240 Hz and checks collisions on each step. After a cut, the candy keeps its velocity. A miss is recorded when the candy falls into the pit or stays almost still on the platform for 7 seconds.

## Credits

Some sprites are from Kenney's CC0 packs. [Candy Caverns](https://opengameart.org/content/platformer-art-candy-caverns) and [New Platformer Pack](https://opengameart.org/content/new-platformer-pack).

The game uses [Tuffy](https://tulrich.com/fonts/) by Thatcher Ulrich.
