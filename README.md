# Aurora

Aurora is a single-player graphics and interface mod for **Command & Conquer: Red Alert 2 – Yuri’s Revenge**. It adds a real-time 3D camera, new vehicle and building meshes, animated units, terrain, water, shadows and a redesigned interface. It uses the local game simulation through [redalert2-recomp](https://github.com/sp00nznet/redalert2-recomp/tree/3cdf92810482f19aa6475bc98ee2233cf91e3005) and [pcrecomp](https://github.com/sp00nznet/pcrecomp/tree/e3c9e025a9093242487c96b47eec321792dc0928).

## Linux AppImage · Preview 2

**[Download Aurora for Linux x86-64](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.2/Aurora-Preview-x86_64.AppImage)** (181.3 MiB) · [First-launch guide](packaging/appimage/README.md) · [SHA-256](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.2/Aurora-Preview-x86_64.AppImage.sha256) · [Release notes](https://github.com/faisal0788/aurora/releases/tag/v0.1.0-preview.2)

In desktop mode, allow execution in the file’s permissions, double-click the AppImage, check your **Yuri’s Revenge 1.001** folder and choose **Prepare and play**. The first build runs offline and takes several minutes. Reopen the same file to play again. Tested on Ubuntu 24.04. Bazzite and handheld controls are unverified.

Preview 2 adds building health bars, visible cargo for both miners, camera-relative edge scrolling and faster panning with Shift + middle drag. The Windows and Ubuntu installers below remain at Preview 1.

## Current source

The current source adds **Breakwater Bay**, a two-player coastal skirmish, and updates faction models, infantry movement, factory animations and the in-game interface. Open **Skirmish → Customize battle → Battle → Coastal battlefields** and select **Breakwater Bay** in a build from this branch.

Refinery ore and parachutes stay attached as the camera turns. Flying units and parachutes cast shadows using their height and the direction of sunlight. The [camera regression test](tests/air-shadows.sh) checks the rendered shadows at three heights and four camera angles.

These changes are newer than the preview downloads below. The existing Linux AppImage includes the earlier faction art, aircraft parking, terrain and storm updates.

[Open the updated buildings in Blender](studio/blender/README.md#current-source-models) or browse the [current model index](studio/blender/models.csv).

## Download Aurora Preview 1

| Download | Platform or contents | Size |
| --- | --- | ---: |
| [Windows installer](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.1/Aurora-Preview-Windows-x64-Setup.exe) | Windows 10 or 11 x64 | 66.3 MiB |
| [Linux installer](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.1/Aurora-Preview-Linux-x86_64.run) | Ubuntu 24.04 x86-64 | 51.7 MiB |
| [Editable Blender scenes](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.1/Aurora-Preview-Blender-Scenes.zip) | 532 models, index and guide | 191.4 MiB |

Choose your [Windows](#windows) or [Linux](#linux) installer. Both build Aurora on your PC using your own copy of **Yuri’s Revenge 1.001**. The [release notes](https://github.com/faisal0788/aurora/releases/tag/v0.1.0-preview.1) and [SHA-256 checksums](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.1/SHA256SUMS.txt) are available on GitHub Releases.

**Artists** can [edit and submit models](#contribute-a-model) without installing the game.

## Requirements

- A compatible local **Yuri’s Revenge 1.001** installation. The host uses the Steam build of gamemd.exe with PE timestamp 0x3BDF544E, the original data archives and Blowfish.dll. The Windows build also uses Binkw32.dll from the game. Use a trusted, unmodified installation.
- A PC with an x86-64 processor and 32-bit application support. Both builds run as native x86 applications. The installer on Windows uses 64-bit Python to prepare the game.
- A graphics driver with OpenGL 3.3 compatibility support with 32-bit graphics libraries. Allow about 6 GB for the offline AppImage setup or about 10 GB and internet access for the Preview 1 installers. A dedicated GPU is recommended.

The [host’s setup notes](https://github.com/sp00nznet/redalert2-recomp/tree/3cdf92810482f19aa6475bc98ee2233cf91e3005#getting-started) describe the local-game requirement. Recompilation translates executable code. The runtime also reads data and resources from gamemd.exe, maps and artwork from MIX files and tables from the local game. Setup creates an independent copy of the required files, leaving the original folder and saves alone. Keep the private copy in place after installation.

<a id="install-a-locally-built-package"></a>

## Installation

The first build takes several minutes. The game executable, archives, generated game code and saved games stay on your computer.

### Linux

#### AppImage · Preview 2

[Download the AppImage](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.2/Aurora-Preview-x86_64.AppImage) and follow the [graphical setup guide](packaging/appimage/README.md). Use a recent x86-64 Linux desktop with glibc 2.39 or newer, X11 or XWayland and 32-bit OpenGL support. The build tools and fonts are bundled. Your private game copy and logs live in `~/.local/share/AuroraAppImage` by default.

#### Ubuntu installer · Preview 1

[Download the Linux installer](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.1/Aurora-Preview-Linux-x86_64.run). Open a terminal in the download folder and run the command below. Setup checks for i386 development libraries and offers to install missing Ubuntu prerequisites using apt.

~~~sh
bash Aurora-Preview-Linux-x86_64.run
~~~

If automatic detection misses the game, use the folder picker or pass an explicit directory.

~~~sh
bash Aurora-Preview-Linux-x86_64.run --game "/path/to/Red Alert 2"
~~~

Launch **Aurora Preview** from Applications or run **Play Aurora** in ~/.local/share/AuroraPreview. The **Uninstall Aurora** script in that folder keeps the local game copy and saves. Use --verify to check the package without installing.

### Windows

[Download the Windows installer](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.1/Aurora-Preview-Windows-x64-Setup.exe) and run **Aurora-Preview-Windows-x64-Setup.exe**. Confirm the existing folder containing gamemd.exe and the MIX files. Setup downloads a 271 MiB WinLibs compiler and checks its SHA-256 before extraction.

This preview is unsigned. Windows testing so far has used Wine on Linux. The native application runs on Windows without WSL or Wine.

Launch **Aurora Preview** from Start or the desktop. The installation lives under %LOCALAPPDATA%\AuroraPreview. Windows Apps settings can remove the program while preserving the local game copy and saves.

Both Preview 1 installers keep build and startup logs under the installation's logs folder. The working game copy lives under runtime/host/game and the Aurora profile lives under work/mods/yr/Aurora. Reinstalling uses the private game copy already there. Back up both directories before removing the entire installation.

## First skirmish

Choose **Single player** and **Skirmish**. Use the mouse wheel to zoom and hold Ctrl while dragging the middle mouse button to orbit and tilt.

| Control | Action |
| --- | --- |
| Shift + middle drag | Pan locally at 2.5× speed in Preview 2 |
| Pointer at a screen edge | Scroll in the direction of the current camera, even when zoomed |
| Ctrl + Left / Right | Rotate by 15 degrees |
| Ctrl + Up / Down | Tilt the camera |
| Ctrl + P | Switch perspective and orthographic projection |
| Ctrl + 0 | Reset the camera |
| Ctrl + H | Hide or restore the interface |
| Ctrl + F5 | Switch between 3D and hybrid rendering |
| Ctrl + F6 | Switch between High and Economy graphics |
| Ctrl + F7 | Compare the original framebuffer with Aurora |
| F11 | Toggle fullscreen |

In the **current source build**, press **Ctrl + F6** during a match to switch to **Economy**. The preset name appears on screen. Economy reduces shadows and caps the 3D battlefield at 1280 pixels wide (720p on a 16:9 screen). The interface and display keep their usual size. Press the shortcut again to return to **High**.

Aurora starts in High each time. Set `AURORA_QUALITY=economy` before launching to start in Economy. For a lower resolution on slower GPUs, set `AURORA_FIELD_WIDTH=960` as well. Economy accepts widths from 640 to 3840 and never enlarges the battlefield beyond the display size.

The host reports objects from the original visible area. At low angles or extreme rotation, the camera can expose ground beyond that area and some objects can disappear. The Windows port is for offline play. Multiplayer, full campaign coverage and gameplay parity are unverified.

## Contribute a model

1. [Download the editable Blender ZIP](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.1/Aurora-Preview-Blender-Scenes.zip) and extract it. Search the included Preview 1 index for an ID.
2. Open its scene in Blender 4.5 LTS. Follow the [artist guide](studio/blender/README.md) to preserve the model’s colors, scale and moving parts.
3. [Submit your design](https://github.com/faisal0788/aurora/issues/new?template=model-design.yml) with a preview image and a ZIP of the changed scenes. You can also use the form to propose a new design.

## Build the installers from source

Use a Linux build machine with Git, Python 3.12, pip, patch, Bash, curl, make, tar and xz. The Windows package also needs NSIS, a POSIX-thread i686 MinGW-w64 GCC toolchain and its binutils. No original game files are needed to build the installers.

~~~sh
python3 packaging/package.py outputs --platform linux
bash packaging/sdk.sh
python3 packaging/package.py outputs --platform windows
~~~

#### AppImage builder

On Ubuntu 24.04 x86-64, start with the Linux build dependencies in `packaging/linux.run.in`, GCC 13, the i386 development packages, `python3-tk`, `squashfs-tools` and `binutils`. Build from the repository root using a fresh `work/appimage` folder.

~~~sh
python3.12 -m venv work/packages/env
work/packages/env/bin/python -m pip install -r packaging/requirements.txt
python3.12 packaging/appimage/build_image.py outputs
outputs/Aurora-Preview-x86_64.AppImage --verify
~~~

This produces the AppImage and its checksum. The builder checks the pinned [uruntime](https://github.com/VHSgunzo/uruntime/releases/tag/v0.8.5) download and includes the third-party notices in the image. The launcher prepares the game inside the user's data folder. Game binaries, archives, profiles, saves and translated game code stay out of the package.

The builder fetches specific upstream commits and applies the patches in packaging. To use existing Git checkouts, set YR_NATIVE and PCRECOMP to their repository paths. Remove the cached host.tar.xz and pcrecomp.tar.xz in work/packages/cache after modifying those patches.

The five archives under packaging/geometry contain 532 Aurora mesh inputs. Setup extracts them to work/mesh-edits and compiles the GPU buffers. The procedural sources and editing tools live in studio. The compact voxel fallback models are authored by Aurora. See [the art notes](Art.md) and [Blender tooling](studio/blender/README.md).

## Attribution

The host and recompilation toolkit retain their upstream licenses and notices in the installers. See [Host-LICENSE](Host-LICENSE) and the [host notice](https://github.com/sp00nznet/redalert2-recomp/blob/3cdf92810482f19aa6475bc98ee2233cf91e3005/NOTICE.md). The game and its trademarks belong to their respective owners. Aurora is an independent fan project.
