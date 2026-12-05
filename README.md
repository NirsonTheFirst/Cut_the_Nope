# Cut the Nope

Course project for Physical Process Modeling.

## Demo

![The candy rolls into Om Nom's mouth, then falls into the pit on the next try](./Cut_the_Nope.gif)

Press **1** to see a miss or **2** to see a hit.

## Play on Windows

Download `Cut_the_Nope_SFML_Windows_x64.zip` from [Releases](https://github.com/NirsonTheFirst/Cut_the_Nope/releases). Extract it and run `Cut_the_Nope.exe`.

## Build

Use Visual Studio 2022 with the **Desktop development with C++** workload and [SFML 3.1.0 for Visual C++ 2022 x64](https://www.sfml-dev.org/download/sfml/3.1.0/).

1. Extract SFML into `libs/SFML` so it contains `bin`, `include`, and `lib`.
2. Open `Cut_the_Nope.sln`, select **Release | x64**, and press **Ctrl+F5**.

The build copies the SFML DLLs and game assets next to the executable.

## Controls

- **Left mouse button + drag** cuts the rope.
- **Space** starts, pauses, or resumes the simulation.
- **R** resets the scene.
- **X** cuts the rope near the candy.
- **Slider** or **+ / -** changes the rope length.

## Credits

Some sprites are from Kenney's CC0 packs. [Candy Caverns](https://opengameart.org/content/platformer-art-candy-caverns) and [New Platformer Pack](https://opengameart.org/content/new-platformer-pack).

The game uses [Tuffy](https://tulrich.com/fonts/) by Thatcher Ulrich.
