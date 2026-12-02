# Empire Earth: The Art of Conquest resolution patch

This is a binary patch for the expansion "The Art of Conquest" from the game "Empire Earth". <br>
This patch makes the game use the size in `resolution.conf`, to render it natively instead of just upscaling.

## IMPORTANT

This patch makes the game render in the chosen resolution natively! So expect some more pixels and smaller text depending on your resolution!

---

It knows the Gold Edition build from Steam. `EE-AOC.exe` must be 6278504 bytes. The base game, `Empire Earth.exe`, is not changed. Art of Conquest still needs that base-game directory next to it.

## Files

Get the following files from the [release page](https://github.com/Trypezz/Empire-Earth-AoC-resolution-patch/releases/latest). <br> 
Copy these (depending on your OS) into the Art of Conquest directory, next to `EE-AOC.exe`.

- `ee-resolution-patch` on Linux
- `ee-resolution-patch.exe` on Windows
- `resolution.conf`

No extra install. It is a normal program.

`resolution.conf` only has the size. 1440p example (change if needed):

```
width = 2560
height = 1440
```

This patch currently does not support ultrawide-resolutions.

## Apply

Open a terminal in the Art of Conquest directory.

On Linux:

```
./ee-resolution-patch apply
```

On Windows, in Command Prompt or PowerShell:

```
ee-resolution-patch.exe apply
```

That rewrites `EE-AOC.exe` so the game asks for your size instead of the forced 640x480 or 1024x768. It does not change `ddraw.dll`, `dxcfg.ini`, or how the window is shown, like some other patches do. Start the game the same way you did before.

Change the two numbers in `resolution.conf` and run apply again to pick a different size.

## Revert

On Linux:

```
./ee-resolution-patch revert
```

On Windows:

```
ee-resolution-patch.exe revert
```

That writes the original resolution values back into `EE-AOC.exe`.

## Proton (Linux only)

With plain Wine it works flawless. With Proton not. <br>
I tested it with multiple Proton Versions and the only ones that seems to work are the GE-Proton Versions.
