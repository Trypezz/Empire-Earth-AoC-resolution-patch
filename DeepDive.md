# How this patch was made

This is the record of the work, not the user guide. `README.md` is the user guide.

> **Disclaimer**
>
> This document is a technical record of the investigation and development process behind this patch. It is not intended to be a general guide to reverse engineering or binary patching.
>
> It documents the observations, experiments, implementation decisions, and failed approaches that led to the current solution. Some details are specific to the Steam Gold Edition build of Empire Earth: The Art of Conquest and may not apply to other versions.
>
> The explanations are based on my own reverse engineering efforts and observations. They describe the behavior I encountered during testing and should not be considered a complete analysis of the game's internal architecture.
>
> The source code is the authoritative reference for the actual implementation. This document explains the reasoning behind it.

The goal was one thing. Art of Conquest on the Steam Gold Edition build should render at a chosen size, native, not stretched up from 640x480 or 1024x768. Menus, the intro, and a match all had to use that resolution. The base game exe is not touched because most players only use the expansion.

The build this knows is `EE-AOC.exe` at 6278504 bytes, image base `0x400000`. The GOG `ddraw.dll` next to it is 1658880 bytes, version 1.1.0.6046, image base `0x18000000`. A different build is refused. The check is the file size, then the original bytes at each site.

## What the game was doing

The exe does not have one resolution. It has a pile of them.

The intro asks for 640x480. The movie rectangle is a pair of floats, also 640 and 480. After the intro, and again when a match starts, when you return to the menu, and when the options screen resets, the code pushes 1024 and 768. If the device mode list has no match, a fallback writes 800x600. A saved mode in the registry can overwrite the two globals the rest of the game reads.

Those globals live at `0x93087C` (width) and `0x930878` (height). The registry key is `Software\Mad Doc Software\EE-AOC\Game Options`, values `Game Window Width` and `Game Window Height`. Writing the registry alone does not stick. The exe writes 1024x768 back over it from several call sites, and the intro never reads it.

The first visible bug from the float rectangle was worse than letterboxing. A 640-wide float on a 2560-wide mode made a thin window. That is why the movie rect is patched as floats, not as the integer pushes used everywhere else.

## The wrapper dead end

Gold Edition ships GOG's DirectX 1-7 wrapper as `ddraw.dll`. `dxcfg.ini` has `display`, `presentation`, `aspect`, `scaling`. It has no width and no height. The wrapper calls `EnumDisplaySettings` for the current mode and stores that width and height. On one monitor, that is the monitor. On two monitors, Windows and Wine report one desktop, so the wrapper takes the combined size.

An early patch forced those stores. A code cave in the `0xCC` padding at file `0x6B30` wrote the chosen width and height into the wrapper's screen-size globals and its mode-size globals. Every width store was turned into a call to that cave. The matching height stores were replaced with `nop`, because the cave already wrote both. `dxcfg.ini` was also changed to `aspect=disabled`.

On plain Wine that did what it said. The window was the chosen size. On Proton it fought the host. The picture flickered when the mouse moved. The cursor hit an invisible wall. If the cursor left the window the picture went black and the sound kept going. Turning Proton's fullscreen hack off, together with Xalia, froze the mouse instead.

The wrapper was not a resolution setting. It was a second window manager. The current program does not apply that patch. `ddraw_sites()` is still in the C file so an old patched `ddraw.dll` can be put back. Apply and revert both call `restore_old_files()`. If the cave at `0x6B30` still has the old `C7 05` pattern, the width and height are read out of it and every old site is restored. If `dxcfg.ini` says `aspect=disabled`, that is put back to `aspect=enabled`.

## What actually gets patched

`exe_sites()` builds the list. Each site is a file offset, the original bytes, the new bytes, and a label. `apply_site()` writes the new bytes only if the file still has the original bytes, or reports that it is already patched. Anything else is a hard stop. Revert is the same check in the other direction. That is why a Steam verify, or a different exe, cannot be half-patched into garbage.

The replacements are small.

A 5-byte `push 768` (`68 00 03 00 00`) or `push 1024` (`68 00 04 00 00`) becomes `push` of the configured height or width. Those sites cover the post-intro mode, the menu reset, both match-start paths, the return to the menu, and the options default.

The intro width is not a push. It is `mov edi, 640` (`BF 80 02 00 00`) at file `0x142719`. The height next to it is a normal push of 480.

The movie rectangle at `0x1439DE` and `0x1439E8` is two single-precision floats, `640.0` and `480.0`. `put_f32()` writes the IEEE bits of the new size. Integer pushes would not match what that code loads.

The fallback at `0x144707` and `0x144711` is the raw dwords 800 and 600, not instructions. They are overwritten in place.

Four "saved resolution" sites do not push a constant. They push the global:

```
FF 35 78 08 93 00    push dword ptr [0x930878]
FF 35 7C 08 93 00    push dword ptr [0x93087C]
```

Those become an immediate push plus one `nop`, so a saved 1024x768 cannot sneak back in at match start.

## The cave

File `0x436E00` is 21 zero bytes in the original exe. `exe_cave_bytes()` writes 21 bytes of code there:

```
C7 05 7C 08 93 00 xx xx xx xx    mov dword ptr [0x93087C], width
C7 05 78 08 93 00 yy yy yy yy    mov dword ptr [0x930878], height
C3                               ret
```

`0x93087C` and `0x930878` are the same globals the game already uses. The cave does not invent a new variable. It stamps the configured size into the ones the rest of the exe already reads.

The registry load at file `0x1D80D1` used to copy a saved mode into those globals. Sixteen bytes:

```
A3 7C 08 93 00
8B 85 50 FF FF FF
A3 78 08 93 00
```

That is replaced with `call` to the cave, then `nop`s for the leftover bytes. `put_rel32()` computes the relative offset. A near call is `E8` plus the delta from the end of the instruction to the destination. The image base is added on both sides because the file offsets are not the addresses the CPU sees.

`installed_size()` reads the cave back. If it still starts with `C7 05` and ends with `C3`, the width is the dword at cave+6 and the height is the dword at cave+16. Revert uses that size, not whatever `resolution.conf` says now. Otherwise a changed config could not match the bytes that were written. Apply uses it the other way. If the cave holds a different size, those bytes are reverted first, then the new size is applied. That is the "switching 1920x1080 to 2560x1440" path.

## The mode-list skip

`EESetVideoMode` walks the device's mode list. If the requested size is not in that list, file `0x140B07` calls an error dialog. The original bytes are three pushes, an indirect call, and `add esp, 0xC`. Twenty-four bytes. The patch writes `EB 2D` and fills the rest with `nop`.

`EB 2D` jumps 0x2D bytes past the next instruction, which lands past the dialog and on the continue path. Without this, a size the driver does not advertise never gets used, even if every push in the exe is correct. It is the part that lets a custom size survive `EESetVideoMode`. The log line from a working run was `EESetVideoMode: Video mode changed to 2560x1440x16`.

## How a run is decided

`main()` finds its own directory from `/proc/self/exe` on Linux, or `GetModuleFileNameA` on Windows. `resolution.conf` has to sit next to the program. It only reads `width` and `height`. A `#` starts a comment. Values outside 640x480 through 7680x4320 are rejected.

`find_aoc()` accepts the folder that contains `EE-AOC.exe`, or the Gold Edition folder that contains `Empire Earth - The Art of Conquest`. `write_exact()` writes a `.tmp` file and renames it over the target, so a crash mid-write does not leave a half exe.

The Linux and Windows binaries are the same C file. The Linux one was linked static so it does not need a matching glibc. The Windows one was built with `x86_64-w64-mingw32-gcc -static`.

## Proton, after the bytes were done

Plain Wine 9.21 ran the patched exe without the wrapper cave. Proton was a separate problem, and it was not fixed by more bytes in the exe.

Proton-CachyOS Latest is wine 11.0. On a window that is exactly one monitor, its fullscreen hack redraws while the mouse moves. The picture flickers. Disabling that hack from a direct Proton launch of the reverse-engineering copy stopped the flicker once. The same variable on a Steam Play launch of this Proton froze the cursor. Steam's prefix for app 254760 was already that Proton. A launch option could not turn Steam Play into the plain Wine launch.

Later comparison, recorded in `README.md`, is that GE-Proton is the Steam Play family that does not do this to the patched window. Other Proton builds re-render on mouse move, freeze, or crash. That is a host choice. It is not another site in `exe_sites()`.

## What was left alone on purpose

`Empire Earth.exe` is the base game. AoC checks that it is installed. Patching it does not change AoC's video mode.

`ddraw.dll` and `dxcfg.ini` stay stock on a new apply. Changing them is what made the mouse depend on the host.

## Technical References

The following resources provide additional information about the technologies, tools, and concepts relevant to this project. They are useful for readers who want to explore the underlying techniques in more detail.

### Reverse Engineering

- [Ghidra – Software Reverse Engineering Framework](https://github.com/NationalSecurityAgency/ghidra)  
  The reverse engineering framework used to inspect the game's executable, analyze functions, follow code paths, and identify relevant instructions.

### x86 Architecture and Assembly

- [Intel® 64 and IA-32 Architectures Software Developer's Manual](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html)  
  Official reference for the x86 instruction set and processor architecture. Particularly useful for understanding instruction encodings, relative calls, memory operands, and immediate values.

### Executable File Format

- [Microsoft PE Format Documentation](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format)  
  Documentation of the Portable Executable format used by Windows executables and DLLs. Covers image bases, sections, virtual addresses, and relative virtual addresses (RVAs).

### Graphics API

- [Microsoft DirectDraw Documentation](https://learn.microsoft.com/en-us/windows/win32/directdraw/directdraw-reference)  
  Reference documentation for the legacy DirectDraw API used by older Windows games, including surface management, display modes, and graphics operations.

### Compatibility Layers

- [Wine – Official Website](https://www.winehq.org/about)  
  Information about Wine and its approach to running Windows applications on Unix-like operating systems.

- [ValveSoftware/Proton](https://github.com/ValveSoftware/Proton)  
  Official Proton repository. Provides insight into the compatibility layer used by Steam to run Windows games on Linux.

## Glossary

| Term                         | Description                                                                                                                                                                                 |
| ---------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Binary**                   | A compiled executable or library containing machine code and data. In this project, primarily `EE-AOC.exe` and `ddraw.dll`.                                                                 |
| **File Offset**              | The position of a byte within the physical file. It is not necessarily the address at which that byte is loaded into memory.                                                                |
| **Image Base**               | The preferred base address at which a PE executable or DLL is loaded into memory. The image base is required when translating file locations and calculating certain instruction addresses. |
| **Memory Address**           | A virtual address used by the CPU to access code or data in the process memory.                                                                                                             |
| **Opcode**                   | The machine-code representation of an instruction. For example, `E8` represents a near relative `CALL` instruction in x86.                                                                  |
| **Immediate Value**          | A constant value encoded directly into a machine instruction rather than being read from another memory location.                                                                           |
| **Global Variable**          | A variable stored at a fixed memory location and accessible from multiple parts of the program. This patch modifies the game's existing resolution globals.                                 |
| **Disassembler**             | A tool that translates machine code into human-readable assembly instructions.                                                                                                              |
| **Reverse Engineering**      | The process of analyzing an existing program to understand its internal structure and behavior without necessarily having access to its original source code.                               |
| **Code Cave**                | An unused region of executable memory or file space that can be repurposed to hold custom machine code. This project uses existing padding in the executable.                               |
| **Relative CALL**            | An x86 instruction that transfers execution to another location using a signed offset relative to the instruction immediately following the call.                                           |
| **NOP (No Operation)**       | An instruction that performs no operation. It is commonly used to overwrite unused bytes when replacing existing machine code.                                                              |
| **Patch Site**               | A specific location in a binary where bytes are replaced with new instructions or data.                                                                                                     |
| **Patch Validation**         | The process of checking whether the bytes at a patch site match the expected original or already-patched state before modifying them.                                                       |
| **IEEE 754**                 | A widely used standard for representing floating-point numbers. This project uses single-precision IEEE 754 values for the movie rectangle dimensions.                                      |
| **PE (Portable Executable)** | The executable file format used by Windows applications and libraries, including the game's executable and DirectDraw wrapper.                                                              |
| **Wine**                     | A compatibility layer that allows Windows applications to run on Unix-like operating systems.                                                                                               |
| **Proton**                   | Valve's compatibility layer, based on Wine, used primarily to run Windows games through Steam on Linux.                                                                                     |
| **DirectDraw**               | A legacy Microsoft DirectX component used by older Windows games for graphics and display operations.                                                                                       |
| **Upscaling**                | Increasing the displayed size of an image rendered at a lower resolution. This does not add detail to the original image.                                                                   |
