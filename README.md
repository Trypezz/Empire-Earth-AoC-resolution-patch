# Empire Earth: The Art of Conquest resolution patch

This is a binary patch for the expansion "The Art of Conquest" from the game "Empire Earth". <br>
This patch makes the game use the size in `resolution.conf`, to render it natively instead of just upscaling.

## Comparison

Example is in 1440p (2560x1440)

#### Intro Video

| Without patch                                | With patch                                          |
| -------------------------------------------- | --------------------------------------------------- |
| <img src="screens/Logo-Vid.png" width="400"> | <img src="screens/Logo-Vid-wPatch.png" width="400"> |

#### Main Menu

| Without patch                                 | With patch                                           |
| --------------------------------------------- | ---------------------------------------------------- |
| <img src="screens/Main-Menu.png" width="400"> | <img src="screens/Main-Menu-wPatch.png" width="400"> |

## **Disclaimer**

This is an unofficial fan-made tool. It is not affiliated with, endorsed by, or connected to Sierra Entertainment, Mad Doc Software, Rebellion Developments, or any other rights holder of Empire Earth.  
You need a legally obtained copy of the game. This tool only modifies your local `EE-AOC.exe`.  
Always keep a backup of your original executable. Use at your own risk.

## IMPORTANT

This patch makes the game render in the chosen resolution natively! So expect some more pixels and smaller text depending on your resolution!

---

It only knows the Gold Edition build from Steam (only tested on that version). `EE-AOC.exe` must be 6278504 bytes. The base game, `Empire Earth.exe`, is not changed. Art of Conquest still needs that base-game directory next to it.

## Known issues

- It was only tested on the Steam Version. I don't have the other Versions so I cannot test them.

- There are still traces of previous solutions (like patching the GOG-Wrapper). I try to remove those in the next update, because they are not really needed anymore.

- If you use the middle mouse button to scroll, the mouse can be softly blocked so you need to push the mouse more into that direction for it to work correctly again.

- If you tab out the game can become a small window, forcing the old resolution on it again. Forcing fullscreen again fixes that. Because with that patch it renders on the resolution its given.

- The Scenario-Editor is bugged out with that patch. The window stays in the native resolution you've set but all other things are still in the old forced resolution. So the editor itself is still in 640x480 or 1024x768.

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

**Note:** The tool overwrites `EE-AOC.exe`. Make a backup first if you want to be safe. You can always restore the original values with the `revert` command, explained in the next topic.

Open a terminal in the Art of Conquest directory.

On Linux:

```
./ee-resolution-patch apply
```

On Windows, in Command Prompt or PowerShell:

```
start ee-resolution-patch.exe apply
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
start ee-resolution-patch.exe revert
```

That writes the original resolution values back into `EE-AOC.exe`.

## Recommendations

I recommend using the [ZoomChanger](https://github.com/j-frei/EmpireEarthZoomChanger) by [j-frei](https://github.com/j-frei) together with this patch.  
I tested both tools in combination and they work without interfering with each other.

It lets you zoom further out, so you can see more of the map on higher resolutions.

## Proton (Linux only)

With plain Wine it works flawless. With Proton not. <br>
I tested it with multiple Proton Versions and the only ones that seems to work are the GE-Proton Versions. <br>
Other Proton Versions mess with the rendering or how its displayed. Some versions re-render the frame when the mouse moves for example, which causes flickering, others makes it freeze or crash with this patch.

## License

This project is licensed under the GNU General Public License v3.0.  
See the [LICENSE](LICENSE) file for the full text.

## Source Code

The source code (`ee-resolution-patch.c`) is available in this repository.  
Binaries for Linux and Windows are provided in the [Releases](https://github.com/Trypezz/Empire-Earth-AoC-resolution-patch/releases).

## Deep Dive?

If you are interested how I worked through this and created this patch you can read it here in my [Deep Dive](DeepDive.md).

<img align="right" src="https://visitor-badge.laobi.icu/badge?page_id=Trypezz.Empire-Earth-AoC-resolution-patch&"  />
