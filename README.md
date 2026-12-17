<h1 align="center">SSXTNX</h1>

<p align="center">
  <b>SSX Tricky running natively on the Nintendo Switch.</b><br>
  A fork of <a href="https://github.com/DevCrashDay/OpenTrickyNX">OpenTrickyNX</a> by DevCrashDay, built on
  <a href="https://github.com/GiZcesi/OpenTricky">OpenTricky</a> by GiZcesi.<br>
  Widescreen, Switch controls and button prompts, rumble and two players, on the console's normal clocks.
</p>

<p align="center">
  <img alt="Status: playable" src="https://img.shields.io/badge/status-playable-brightgreen">
  <img alt="Platform: Nintendo Switch homebrew" src="https://img.shields.io/badge/platform-Nintendo%20Switch%20(homebrew)-e60012">
  <img alt="Version: 1.0.0" src="https://img.shields.io/badge/version-1.0.0-lightgrey">
  <a href="LICENSE"><img alt="License: GPL-3.0-only" src="https://img.shields.io/badge/license-GPL--3.0--only-green"></a>
</p>

> [!NOTE]
> **SSXTNX is a fork of [OpenTrickyNX](https://github.com/DevCrashDay/OpenTrickyNX) by [DevCrashDay](https://github.com/DevCrashDay)**,
> the SSX Tricky Switch port, which is itself built on [OpenTricky](https://github.com/GiZcesi/OpenTricky) by
> [GiZcesi](https://github.com/GiZcesi) and [SSX Tricky PC](https://github.com/MatiasRiveraC/SSX-Tricky-PC) by
> [MatiasRiveraC](https://github.com/MatiasRiveraC). The recompilation, the renderer and runtime, the Switch port and the
> builder are all their work. This fork adds QoL changes and a browser installer on top, and is released with DevCrashDay's
> permission. All credit for the port goes to them (see [Credits](#credits-and-acknowledgments)). Please report problems
> with this version here, not upstream.

> [!IMPORTANT]
> **You need your own copy of SSX Tricky for the original Xbox (USA / NTSC version).** No disc image or game data is
> included: the installer reads your copy in your browser and puts its files in the package for you. Keep the package
> to yourself.

## How to get it

**👉 [Open the SSXTNX installer](https://sbananz.github.io/SSXTNX-installer/)**. It runs in Chrome, Edge or Firefox on
any computer. Nothing to install, and no build.

**You need:**
- Your own **SSX Tricky for the original Xbox, USA version**: a disc image (`.iso`, full dump or xiso) or the game's
  files (the folder with `default.xbe` and `data`)
- A **Switch with custom firmware** and the Homebrew Menu, with about **3.5 GB free** on the SD card

**Then:**
1. **Choose your game** on the installer page: your disc image, or the game folder. The page checks that it is the
   USA release.
2. **Create SSXTNX.zip** (about 3 GB). It downloads straight to your computer.
3. **Extract the zip to the root of your SD card.** You get `sdmc:/switch/ssxtnx/`.

**Everything happens in your browser.** Your disc image and game files are read on your own computer and are
**never uploaded** anywhere. The page only downloads the SSXTNX program and checks its fingerprint. It then copies
your files straight into the zip on your computer. After the first visit, it even works offline.

**Only this exact game executable works**, because SSXTNX is translated from it:

| USA `default.xbe` | |
|---|---|
| SHA-256 | `0128bbf6f86cc27307156f9206245115a9950541317d05b7037cab6ef063c84a` |
| SHA-1 | `0b68516a3ac825049d906adbbc523673e46e2eb0` |
| Size | 1,847,296 bytes (title ID `45410004`) |

The PAL and Japanese releases and modified copies are refused, and the page tells you which one you have.

**Updating:** on the installer page, choose your game again (only `default.xbe` is needed) and press
**Create SSXTNX-update.zip**. It holds only the new `SSXTNX.nro`, README and licences, so your settings and saves stay
as they are. Extract it the same way.

**Coming from OpenTrickyNX** (`sdmc:/switch/opentricky/`, `SSX Tricky.nro`)? Install SSXTNX as above. On its first
start it moves your saves over from `opentricky/Saves` by itself. After that you can delete the old `opentricky` folder.

## Playing

On the Switch, **hold R while starting any game** to open the Homebrew Menu, then pick **SSX Tricky (SSXTNX)**.
(Starting it from the Album doesn't give it enough memory.)

> [!WARNING]
> Your saves are in `switch/ssxtnx/Saves/` on the SD card. Don't delete that folder.
> To update to a new version, just replace `SSXTNX.nro`.

## What's in it

- 🏂 **Runs on the Switch's normal clocks**, no overclock: races are drawn at 30 FPS while the game still runs at its
  original 60 Hz underneath, and the menus run at 60. The original 60 FPS in races needs an overclock (see Settings).
- 📺 **Widescreen**, menus included (the game's own 16:9 layout).
- 🎮 **Switch controls**: Switch button prompts everywhere, a Pro Controller on the controller page and in the trick
  tutorial, A to confirm and B to go back in every menu, and the PS2 riding layout.
- 📳 **Rumble** on every controller: Joy-Cons, Pro Controller and handheld.
- 👥 **Two players**: connect a second controller and the game offers two-player races.
- 💾 **Saves, music and speech** all work. Everything [OpenTricky](https://github.com/GiZcesi/OpenTricky) restores
  (fog, lens flares, colours and more) comes along.

## Controls

| Riding | |
|---|---|
| **B** | Jump |
| **Y** | Boost / tweak |
| **L R ZL ZR** | Grabs (together for more grabs) |
| **Left stick** | Turn, crouch |
| **D-pad** | Spins and flips |
| **−** | Reset |
| **+** | Pause |

The buttons work **by position, like the Xbox pad** (the Switch's B is where the Xbox A was, and so on), and the
on-screen prompts show the Switch button to press. Menus use **A** to confirm and **B** to go back. Joy-Cons and the
Pro Controller both work.

**Two players:** connect a second controller, or hold **−** and **+** together to open the console's Controllers
screen and choose players 1 and 2 (a Joy-Con each, held sideways, works). Then pick a two-player event in the game.

## Settings

All the settings are in **`SSX Tricky env.txt`** in `switch/ssxtnx/` on the SD card, each one explained. Open it with
Notepad. Popular ones:

| Setting | What it does |
|---|---|
| `XBOX_SHOW_FPS=1` | Shows the frame rate in the corner. |
| `OT_FPS30=0` | Draws every frame in races too (needs an overclock to hold 60). `3` goes up to 60 while there is time. |
| `OT_CPU_MHZ=1785`, `OT_GPU_MHZ=768`, `OT_MEM_MHZ=1600` | Overclock, for 60 FPS races. More heat and battery. |
| `OT_MENU_AB=0` | Menus by position too (B confirms, A goes back), as on the Xbox pad. |
| `XBOX_BUTTON_ICONS=0` | The original Xbox button prompts. |
| `XBOX_WIDE_MENUS=4:3` | The original 4:3 menus. |

To turn a setting on, remove the `#` in front of it.

## If something goes wrong

| Problem | Try |
|---|---|
| The installer refuses your game | It shows a code: your copy is not the USA release (see the table above), or it is damaged or modified. Include that code in a bug report. |
| The installer can't save the download | Use a normal (not private) window of Chrome, Edge or Firefox, with about 3.5 GB free on the computer. |
| "Not enough memory" on the Switch | Start it by holding R over a game, not from the Album. |
| Black screen or broken picture | `XBOX_VK_PRESENT=fb` in the settings file |
| Stutter the first time an effect appears | Normal on the first race of each kind: the shaders are compiled once and kept in `vk_pipeline.cache`. |
| Crackling music or speech | `XBOX_AUDIO_QUEUE=12` |

More switches are in the "Speed and troubleshooting" section of the settings file.

**Reporting a bug:** make it happen again, and [open an issue](https://github.com/sBananz/OpenTrickyNX/issues) with
what you did, what happened, and `SSXTNX.log` from the SD card.

**Known issues:**
- **Snowdream** flashes white now and then while riding, more often at 30 FPS. Its grey sky is how the Xbox version looks.
- **Race HUD animations** (score pulses, banner fades) run at half speed at 30 FPS, as when the original game drops frames.
- **Not on the Switch yet:** post-processing, SMAA and soft shadows. Four-player split screen is not available.

## Building it yourself

You don't need to: the installer has the ready-made program. To build `SSXTNX.nro` from source anyway, see
**[docs/building.md](docs/building.md)** (Linux, macOS, Windows by hand), or use the Windows
**[SSXTNX Builder](docs/windows-guide.md)**. building.md also explains how the port works. The PC version of the game
is [OpenTricky](https://github.com/GiZcesi/OpenTricky).

## Credits and acknowledgments

SSXTNX stands on the work of these projects and people:

| Who | What |
|---|---|
| [**DevCrashDay**](https://github.com/DevCrashDay) | [**OpenTrickyNX**](https://github.com/DevCrashDay/OpenTrickyNX), the SSX Tricky Switch port this is: the Switch platform layer (libnx entry, settings file, clocks, audio, input, Mesa NVK renderer work, Switch save fixes), the build scripts and the Windows builder (GPL-3.0-only). |
| [**GiZcesi**](https://github.com/GiZcesi) | [**OpenTricky**](https://github.com/GiZcesi/OpenTricky), the PC port OpenTrickyNX is built on ([Discord](https://discord.gg/r38sThsqnj), [Ko-fi](https://ko-fi.com/giz_music/)). |
| [**MatiasRiveraC**](https://github.com/MatiasRiveraC) | [SSX Tricky PC](https://github.com/MatiasRiveraC/SSX-Tricky-PC), the recompilation OpenTricky continues: the runtime, renderer, launcher and the reverse engineering. |
| [**sp00nznet**](https://github.com/sp00nznet) | [**xboxrecomp**](https://github.com/sp00nznet/xboxrecomp), the static recompiler and Xbox runtime this whole port is built on (MIT). |
| [**sBananz**](https://github.com/sBananz) | [**SSX3NX**](https://github.com/sBananz/SSX3NX), where the stock-clock races, Switch prompts, A/B menus, rumble and the Pro Controller pictures come from, and the installer. |
| [**xemu**](https://xemu.app) | The Xbox GPU and audio emulation that parts of the renderer and audio are adapted from (LGPL-2.1-or-later), and the accuracy reference. |
| [**devkitPro**](https://devkitpro.org/) | devkitA64, libnx and the Switch portlibs. |
| [**Mesa**](https://mesa3d.org/) | The NVK Vulkan driver, and its Switch build. |
| **Jorge Jimenez et al.** | [SMAA](https://www.iryoku.com/smaa/) (MIT). |
| [RmlUi](https://github.com/mikke89/RmlUi), [SDL](https://www.libsdl.org/), [FreeType](https://freetype.org/) | The PC launcher's interface, window and input, and text (MIT, zlib, FreeType License). |
| [Capstone](https://www.capstone-engine.org/), [Ghidra](https://ghidra-sre.org/) | Disassembly and reverse engineering. |
| **EA Canada** | For making *SSX Tricky*. |

See also [CONTRIBUTORS.md](CONTRIBUTORS.md).

🤖 The SSXTNX changes were made with AI assistance from **Claude** (Anthropic).

## Legal

- SSXTNX is an unofficial fan project. It is not affiliated with or endorsed by Electronic Arts, EA Canada, Microsoft or Nintendo.
  *SSX* and *SSX Tricky* are trademarks of Electronic Arts, Xbox is a trademark of Microsoft, and Nintendo Switch is a trademark of
  Nintendo.
- **No disc image, game data, music or video is distributed**, and neither is the original game executable. You need your own
  legally obtained copy of the game. The installer reads it only inside your browser and never uploads it. The package it makes
  holds your own game files, so it is for your own use and must not be shared.
- Licences: the code is under the **GNU General Public License v3.0 only** (`GPL-3.0-only`, see [LICENSE](LICENSE)), unless a file
  says otherwise. `xboxrecomp/` keeps its MIT licence (`xboxrecomp/LICENSE`). Files adapted from xemu stay under LGPL-2.1-or-later,
  as their headers say. SMAA is MIT. The PC launcher uses RmlUi (MIT), SDL 3 (zlib), FreeType (FreeType License) and fonts under the
  SIL Open Font License; their licences are in `port/third_party/` and `port/launcher/app/ui/fonts/`.
  Portions of this software are copyright © 2026 The FreeType Project (https://freetype.org). All rights reserved.
- Contributions are welcome. Please read [CONTRIBUTING.md](CONTRIBUTING.md) first.
