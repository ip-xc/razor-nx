# razor-nx

<p align="center">
  <img src="hero.png" alt="razorNX" />
</p>

**Need for Speed: Most Wanted** (original Xbox, 2005) on the **Nintendo Switch**, statically recompiled from the Xbox
executable into a native ARM64 homebrew program (`.nro`). No emulator: the game's x86 code is translated to C++ ahead
of time, and a runtime stands in for the Xbox kernel, Direct3D 8 (drawn with **deko3d**, the Switch's own low level
graphics API), DirectSound and the controllers.

> [!IMPORTANT]
> This repository contains **no game files and no code generated from them**, and its releases contain no `.nro`. You
> need your own legally obtained copy of *Need for Speed: Most Wanted* for the original Xbox (title ID `4541007B`,
> XDK 5849). The recompiled code is generated on your own PC from your own XBE, see [Building](#building).

https://github.com/user-attachments/assets/d4b2c7a6-6971-445c-84c9-044dae43895b

<sub>Ten seconds of a quick race in 720p, recorded on the Switch. The console records at 30 fps, the game itself runs at the
rate shown by the counter.</sub>

![A race through the city, 59 fps in 720p](images/race-statue.jpg)

## Status

An early version: quick races are playable from the start to the finish line.

| Area | State |
|---|---|
| Boot, language selection, intro videos, title screen, main menu | ✅ |
| Quick Race: driving, opponents, traffic, results | ✅ Several races driven to the finish |
| Sound | ✅ |
| **Switch Settings** in the game's options | ✅ Resolution and Framerate tested. The other rows are not tested one by one |
| Performance | 52 to 60 fps in races at 1280x720 in handheld mode, 60 fps in the main menu. See [Measured on a Switch](#measured-on-a-switch) |
| Career, police chases, profiles and saves | Not tested yet |
| Docked mode, long sessions | Not tested yet |
| Frame Generation (Lossless Scaling) | Not used yet. The code from fable-nx is included but off, and not tested with this game |
| Online | ❌ (network is stubbed: link down) |
| Tested on | One Switch in handheld mode, started in title mode. No emulator |

### Known problems
- The picture sometimes gets slightly blurry for a moment and then sharp again.
- The first race can stutter while its shaders are compiled. They are kept on the SD card, so the next race is smoother.
- Black in the videos is a dark grey.
- In the main menu the lower edge of the car's front bumper looks cut off.

## How it works

```
 default.xbe (x86, your copy)
      │  xbe_symbols  ── finds the XDK library functions the runtime replaces (signatures for XDK 5849)
      │  xbe_recomp   ── decodes every function (Zydis) and writes it as C++ (28,968 functions, about 170 MB)
      ▼
 game/generated/game/*.cpp ──┐
 sdk/runtime  (Xbox kernel, D3D8, DirectSound, XAPI, render thread)
 switch/      (libnx host: deko3d renderer, audio renderer, HID input, threads, clocks)
      │  devkitA64 GCC, statically linked
      ▼
 razor.nro  (ARM64, runs on Horizon via the homebrew loader)
```

**Recompiled game code.** Every x86 instruction becomes C++ that operates on an `X86Context` (registers, flags, x87
stack) and on a 4 GB guest address space. Every recompiled function is replaceable: hooks and HLE functions override
them by name.

**Xbox kernel.** Threads, events, timers, DPCs and APCs, files, memory, crypto and the EEPROM are implemented in
`sdk/runtime/kernel`. One guest thread runs at a time, as on the Xbox's single CPU core.

**Direct3D 8.** The XDK functions that matter (draws, state, shaders, surfaces, push buffers) are replaced at the API
level. The game's thread records every draw for a **render thread**, which translates it:
- **Shaders:** NV2A vertex programs and register combiners become HLSL. HLSL is compiled with glslang to SPIR-V,
  SPIRV-Cross turns that into GLSL, and **uam** (deko3d's shader compiler, built into the program) produces DKSH.
  Compiled shaders are cached on the SD card (`shadercache/`).
- **Resources:** textures are unswizzled and uploaded, render targets and depth buffers become deko3d images.
- **Drawing:** command lists are recorded into deko3d command buffers and presented through a deko3d swapchain.

**DirectSound** is mixed in software and played through libnx's audio renderer. The videos run as recompiled game code.

## Performance

- **Native 720p.** The Xbox draws the game at 640x480. The port draws the world at 1280x720, exactly the pixels of the
  handheld's screen, instead of scaling a small picture up.
- **Small effects stay small.** Effects such as glow use render targets of 320x240 on the Xbox. They keep that size at
  720p and read one shrunk copy of the picture. This lowered the GPU time in races from about 18 to 21 ms to about 13
  to 16 ms a frame.
- **Threads on several cores.** The game's threads, the render thread and audio are placed on the three application
  cores by role.
- **CPU at its official 1785 MHz boost clock** while the game runs (restored on exit).
- **Less work per draw:** unchanged vertices come from a GPU copy, equal shader constants are reused, only changed
  states are sent, and draws are handed to the render thread with fewer locks.
- **GPU Boost:** in handheld mode the GPU runs at 460 MHz instead of 307 MHz.

The shared optimizations are described in detail in
[GRAPHICSMODS.md of fable-nx](https://github.com/ip-xc/fable-nx/blob/main/GRAPHICSMODS.md), which comments in the code
refer to as well.

### Measured on a Switch

Handheld mode, CPU at 1785 MHz, GPU Boost on, 30.12.2026. The frame rates are averages over 10 seconds each, during
quick races with traffic. The races were on different tracks, so the rows are not an exact comparison.

| Resolution | Framerate setting | Frame rate in races | GPU time a frame |
|---|---|---|---|
| **1.5x** (1280x720) | 60 FPS | 52 to 60 fps, half of the time 57 fps or more | 12 to 16 ms |
| **1x** (640x480) | 60 FPS | 55 to 60 fps, half of the time 59 fps or more | 5 to 8 ms |

- The lowest values come from the dense inner city with about 1,700 draws a frame. There the CPU is the limit.
- The row for 1x was measured with a slightly older build, before the last improvements to the CPU side.
- The speed of the game is the same with 30 and 60 FPS.
- Not measured: docked mode, police chases, career.

| Stadium | Highway | Main menu |
|---|---|---|
| ![Race past the stadium, 48 fps in 720p](images/race-stadium.jpg) | ![Race on the highway, 60 fps in 720p](images/race-highway.jpg) | ![Main menu, 60 fps](images/main-menu.jpg) |

The pictures were taken on the Switch at 1280x720 with the FPS counter on. The race pictures show the build before the
last improvements to the CPU side.

## Building

Everything runs on Windows. The commands are for PowerShell, in the folder of this repository.

### 1. Tools
- **Visual Studio 2022 Build Tools** with "Desktop development with C++" and "C++ Clang tools for Windows" (Clang,
  CMake, Ninja, Windows SDK). They build the recompiler.
- **devkitPro** with `switch-dev`, `deko3d`, `uam`, `switch-zlib`, `switch-libzstd`, `switch-libexpat`, and in its
  MSYS2: `cmake ninja bison flex` (MSYS2's own `cmake` and `ninja`, not the ucrt64 ones). `bauen.ps1` looks for MSYS2 in
  `C:\msys64` and `C:\devkitPro\msys2`.
- **Python 3**.

All libraries are in `third_party/`, there are no submodules.

### 2. The game
Put `default.xbe` and the `NFS` folder of your own disc into `game/assets/` (a junction to your dump works). Never
commit them.

### 3. The recompiler and the recompile
```powershell
& $env:ComSpec /c tools\build_tools.cmd
```
```powershell
.\recompile.ps1
```
The second command writes the C++ code to `game/generated/`. That code is made from the game: keep it to yourself.

`game/config/game.toml` holds hand-made entries marked `# by hand`. **Do not regenerate it with `xbe_symbols`**, which
would drop them.

### 4. The NRO
```powershell
.\bauen.ps1 -Jobs 12
```
This builds `build-switch\razor.nro`. Lower `-Jobs` if GCC runs out of memory. `.\bauen.ps1 -NurHost` compiles only the
runtime and the host as a quick check. For an icon, put a 256x256 JPEG at `switch/icon.jpg` before the first build.

Do not share the `.nro`: it contains code translated from the game.

## Installing

For a Switch with Atmosphère:
```
sdmc:/switch/razor/razor.nro
sdmc:/switch/razor/razor-settings.toml     (from switch/, optional; without it the defaults apply)
sdmc:/switch/razor/game/default.xbe        <- from your disc
sdmc:/switch/razor/game/NFS/...            <- from your disc
```
- **Copy your game files once.** Updates of the port only replace `razor.nro`. The game files are only read, never
  changed.
- Start it in **title mode**: hold **R** while starting any installed game, then pick the port in the homebrew menu.
  Applet mode (album) does not have enough memory.
- For a forwarder, pick the **39-bit** address space: the game reserves 4 GB of addresses for the Xbox's memory.
  Forwarders are not tested yet.
- Logs: `sdmc:/switch/razor/logs/razor.log`. Saves: `sdmc:/switch/razor/hdd/`.

## Controls

A/B/X/Y are mapped **by position**, so the buttons lie under your thumb where they are on an Xbox controller.
`buttons_by_name = true` in the settings file maps them by letter instead.

| Xbox controller and prompts in the game | Switch |
|---|---|
| A (bottom) | **B** (bottom) |
| B (right) | **A** (right) |
| X (left) | **Y** (left) |
| Y (top) | **X** (top) |
| Right trigger (gas) | **ZR** |
| Left trigger (brake, reverse) | **ZL** |
| Black | R |
| White | L |
| Start / Back | + / − |
| Sticks, D-pad | Sticks, D-pad |

The Switch's triggers are buttons: gas and brake are fully on or off.

**FPS counter:** hold **+** and **−** together for 3 seconds to show or hide the frame rate, the frame time and a graph
of the last frames. `fps_counter` in the settings file decides whether it is on at the start.

## Settings

### Switch Settings (in the game)

**Switch Settings** is an entry in the options of the main menu, behind Controls. Left and right change a value. The
values are saved in `razor-settings.toml`, never in the game's own profile. Rows marked `*` apply after a restart.

![The Switch Settings page](images/switch-settings.jpg)

| Setting | Values (default) | What it does |
|---|---|---|
| **Resolution** | 1x (native), 1.5x (720p) (**1.5x**) | The size the game is drawn at. **1x** is the Xbox's 640x480, **1.5x** is 1280x720, the pixels of the handheld's screen. 1x is softer and takes the GPU about half the time or less |
| **Framerate** | 30 FPS, 60 FPS (**30 FPS**) | The highest frame rate. 60 is a limit, not a promise |
| **GPU Boost** | Off, On (**On**) | GPU at 460 MHz in handheld mode instead of 307 MHz, the highest handheld clock Nintendo itself lets games use. Uses more battery. No effect docked |
| **Fast Vertex Copy** | Off, On (**On**) | Copies each draw's vertices at once, so the game does not wait for the render thread |
| **Reuse Constants** | Off, On (**On**) | Shader constants equal to the previous draw's are not uploaded again |
| **Geometry Cache \*** | Off, On (**On**) | Unchanged models are drawn from a GPU copy |
| **State Tracking \*** | Off, On (**On**) | Only render states the game changed go to the render thread |
| **Partial Constants \*** | Off, On (**On**) | Only changed vertex shader constants go to the GPU |

### Settings file

`razor-settings.toml` next to the NRO holds everything above and some more, each with a comment. Changes there apply at
the next start. The most useful ones:

| Key | Default | What it does |
|---|---|---|
| `render_scale` | `"720p"` | `"720p"`, `1` (640x480) or `2` (1280x960, not tested for speed) |
| `fps_cap` | `30` | Frame rate limit, `0` for none |
| `aspect_ratio` | `"stretched"` | `"stretched"` fills the screen, `"4:3"` adds black bars at the sides |
| `language` | `"auto"` | `"auto"` takes the console's language. The game can only show what its disc has |
| `texture_check_frames` | `8` | Every how many frames textures are checked for changes. `1` if a texture updates late |
| `anisotropic_filtering` | `0` | `0` as the game asks; `2` to `16` sharpen slanted surfaces and cost GPU time |
| `cpu_mhz` | `1785` | CPU clock while the game runs. Set `0` with sys-clk or Horizon OC |
| `fps_counter` | `true` | FPS counter on from the start |
| `video_recording` | `false` | `true`: hold the Capture button to save about the last 25 seconds as a video (720p, 30 fps). Takes 96 MB of memory. Whether it works can depend on the installed game the homebrew menu was started from |
| `frame_generation` | `false` | Lossless Scaling's frame generation. **Not used yet:** leave it off, it is not tested with this game |

## Debugging
- `logs/razor.log`: every 10 s `perf:` lines (frame rate, frame times, GPU time, render thread), `slow:` lines for single
  long frames, and guest traps (`indirect call to … has no recompiled function`).
- **Hang watchdog:** if no frame is presented for several seconds, the registers and stacks of the guest threads are
  logged.

## Repository layout

| Path | What |
|---|---|
| `switch/` | The Switch host: startup and settings (`main.cpp`), deko3d renderer (`deko.cpp`, `dk_core.*`, `dk_glsl.*`, `vk_shader.*`), audio, input, clocks, profiler, overlays |
| `sdk/` | The recompilation SDK: recompiler, XDK signatures (hashes, no library code), runtime (kernel, D3D8, DirectSound, render thread) |
| `game/` | `config/game.toml` (recompiler input: addresses and names), `src/` (hooks and the Switch Settings page) |
| `tools/` | Build scripts, and git hooks that block game files and executables |
| `third_party/` | Zydis, toml++, glslang, SPIRV-Cross, uam, lsfg-deko3d, Dear ImGui, Vulkan headers |

## Credits
- **[XboxXBE-Recomp](https://github.com/TGP482/XboxXBE-Recomp)** (recompiler and runtime): TGP482.
- **[mvp-nx](https://github.com/xsaja/mvp-nx)** (the Switch layer and deko3d renderer this port is based on): xsaja.
  It credits ChanseyIsTheBest, maddog847, gerisson1996 (BLACK-NX-PORT), RanggaCasper, StevensND, R-drg and others.
- **[fable-nx](https://github.com/ip-xc/fable-nx)**: my own port of Fable: The Lost Chapters, which this one starts from.
- **Frame generation** (not used yet): the library in `third_party/lsfg-deko3d` (PalindromicBreadLoaf, Dolphin-NX) and its GPU side, from
  [NetherSX2_nx](https://github.com/NaGaa95/NetherSX2_nx), GPL-3.0-or-later. No part of Lossless Scaling is included.
- **[deko3d](https://github.com/devkitPro/deko3d)** and **[uam](https://github.com/devkitPro/uam)**: fincs.
  **[libnx](https://github.com/switchbrew/libnx)** and **[devkitPro](https://devkitpro.org)**.
- glslang, SPIRV-Cross (Khronos Group), Zydis, toml++, Dear ImGui, zstd, expat, zlib.

## License
The code in this repository is released under the **GPL-3.0** ([LICENSE](LICENSE)), as mvp-nx, which it is based on.
Third-party parts keep their own licenses ([THIRD_PARTY.txt](THIRD_PARTY.txt)).

<sub>Need for Speed: Most Wanted is © Electronic Arts Inc. This is an unofficial fan project, not affiliated with
Electronic Arts, Microsoft or Nintendo. The screenshots show the game and belong to its publisher. You need your own
legally obtained copy.</sub>
