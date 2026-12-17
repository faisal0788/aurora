# Aurora

Aurora is a single-player graphics and interface mod for **Command & Conquer: Red Alert 2 – Yuri’s Revenge**. It adds a real-time 3D camera, new vehicle and building meshes, animated units, terrain, water, shadows and a redesigned interface. It uses the local game simulation through [redalert2-recomp](https://github.com/sp00nznet/redalert2-recomp/tree/3cdf92810482f19aa6475bc98ee2233cf91e3005) and [pcrecomp](https://github.com/sp00nznet/pcrecomp/tree/e3c9e025a9093242487c96b47eec321792dc0928).

**[Watch the Preview 7 showcase in HD](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.7/Aurora-Preview-7-Showcase-HD.mp4)** · [Download in 4K](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.7/Aurora-Preview-7-Showcase-4K.mp4) · [Preview 8 changes and test results](PHASE-6-8.md)

## Download Aurora Meridian · Preview 12

**This preview is for single-player skirmishes.** You need your own compatible copy of **Yuri’s Revenge 1.001**. Back up saves and settings before updating. Some older Allied campaign saves stalled or crashed in testing, even with Aurora disabled. If this happens, start the mission from a fresh profile and keep your backups.

| Download | Platform or contents | Size |
| --- | --- | ---: |
| [Windows installer](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/Aurora-Preview-Windows-x64-Setup.exe) | Windows 10 or 11 x64 | 72.2 MiB |
| [Linux AppImage](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/Aurora-Preview-x86_64.AppImage) | x86-64, offline setup | 190.2 MiB |
| [Ubuntu installer](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/Aurora-Preview-Linux-x86_64.run) | Ubuntu 24.04 x86-64 | 57.7 MiB |
| [Editable Blender scenes](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/Aurora-Preview-Blender-Scenes.zip) | 532 models, five animation scenes and artist guides | 225.4 MiB |
| [Before and after gallery](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/Aurora-Unit-Gallery.html) | 514 model comparisons, viewable offline | 53.6 MiB |

[Installation and upgrade guide](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/Aurora-Install-Guide.md) · [SHA-256 checksums](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/SHA256SUMS.txt) · [AppImage checksum](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/Aurora-Preview-x86_64.AppImage.sha256) · [Release notes](https://github.com/faisal0788/aurora/releases/tag/v0.1.0-preview.12)

For setup, follow the [Windows](#windows) or [Linux](#linux) instructions. Artists can [edit and submit a model](#contribute-a-model) with Blender alone.

### What changed in Preview 12

- **Camera and selection.** Zoom out to 0.75×, rotate, and hover over a distant target. The underlying game view can move to make the target selectable while the 3D view stays steady.
- **Models and motion.** This release includes 532 revised base models, updated materials, more natural infantry movement and clearer faction colors. The Blender archive includes a change list for each model.
- **Large battles.** Press **Ctrl + Shift + F6** to try Balanced. At 4K the battlefield renders at 1440p and the interface stays at 4K. Drawing group orders takes less work at the default camera angle.
- **Battlefield feedback.** Health bars move clear of one another in groups, the placement label stays clear of the building footprint, and shadows and fog transitions follow the terrain.

A brief hitch can still occur when the last building falls and the player is defeated. At extreme angles some distant units can remain outside the command area. If a click is rejected, pause over the target and try again.

## Requirements

- A compatible local **Yuri’s Revenge 1.001** installation. The host uses the Steam build of gamemd.exe with PE timestamp 0x3BDF544E, the original data archives and Blowfish.dll. The Windows build also uses Binkw32.dll from the game. Use a trusted, unmodified installation.
- A PC with an x86-64 processor and 32-bit application support. Both builds run as native x86 applications. The installer on Windows uses 64-bit Python to prepare the game.
- A graphics driver with OpenGL 3.3 compatibility support with 32-bit graphics libraries. Allow about 6 GB for the offline AppImage setup or about 10 GB and internet access for the Windows or Ubuntu installer. A dedicated GPU is recommended.

The [host’s setup notes](https://github.com/sp00nznet/redalert2-recomp/tree/3cdf92810482f19aa6475bc98ee2233cf91e3005#getting-started) describe the local-game requirement. Recompilation translates executable code. The runtime also reads data and resources from gamemd.exe, maps and artwork from MIX files and tables from the local game. Setup creates an independent copy of the required files, leaving the original folder and saves alone. Keep the private copy in place after installation.

<a id="install-a-locally-built-package"></a>

## Installation

To upgrade, close Aurora, back up your profile and use the same package type. Run the new Windows or Ubuntu installer in place, or open the new AppImage. Each package reuses its own private game copy.

The first build takes several minutes. The game executable, archives, generated game code and saved games stay on your computer.

### Linux

#### AppImage

[Download the AppImage](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/Aurora-Preview-x86_64.AppImage) and follow the [graphical setup guide](packaging/appimage/README.md). Use a recent x86-64 Linux desktop with glibc 2.39 or newer, X11 or XWayland and 32-bit OpenGL support. The build tools and fonts are bundled. Your private game copy and logs live in `~/.local/share/AuroraAppImage` by default.

#### Ubuntu installer

[Download the Linux installer](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/Aurora-Preview-Linux-x86_64.run). Open a terminal in the download folder and run the command below. Setup checks for i386 development libraries and offers to install missing Ubuntu prerequisites using apt.

~~~sh
bash Aurora-Preview-Linux-x86_64.run
~~~

If automatic detection misses the game, use the folder picker or pass an explicit directory.

~~~sh
bash Aurora-Preview-Linux-x86_64.run --game "/path/to/Red Alert 2"
~~~

Launch **Aurora Preview** from Applications or run **Play Aurora** in ~/.local/share/AuroraPreview. The **Uninstall Aurora** script in that folder keeps the local game copy and saves. Use --verify to check the package without installing.

### Windows

[Download the Windows installer](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/Aurora-Preview-Windows-x64-Setup.exe) and run **Aurora-Preview-Windows-x64-Setup.exe**. Confirm the existing folder containing gamemd.exe and the MIX files. Setup downloads a 271 MiB WinLibs compiler and checks its SHA-256 before extraction.

This preview is unsigned. Gameplay testing used Wine on Linux. A full match on a Windows PC is still unverified. The native application runs on Windows without WSL or Wine.

Launch **Aurora Preview** from Start or the desktop. The installation lives under %LOCALAPPDATA%\AuroraPreview. Windows Apps settings can remove the program while preserving the local game copy and saves.

The Windows and Ubuntu installers keep build and startup logs under the installation's logs folder. The working game copy lives under runtime/host/game and the Aurora profile lives under work/mods/yr/Aurora. Reinstalling uses the private game copy already there. Back up both directories before removing the entire installation.

## First skirmish

Choose **Single player** and **Skirmish**. Use the mouse wheel to zoom from 0.75× to 6× in 3D. Hold Ctrl while dragging the middle mouse button to orbit and tilt.

| Control | Action |
| --- | --- |
| Shift + middle drag | Pan locally at 2.5× speed |
| Pointer at a screen edge | Scroll in the direction of the current camera, even when zoomed |
| Ctrl + Left / Right | Rotate by 15 degrees |
| Ctrl + Up / Down | Tilt the camera |
| Ctrl + P | Switch perspective and orthographic projection |
| Ctrl + 0 | Reset the camera |
| Ctrl + M | Toggle the added stereo ambience |
| Ctrl + H | Hide or restore the interface |
| Ctrl + F5 | Switch between 3D and hybrid rendering |
| Ctrl + F6 | Switch to Economy or return to the previous detail setting |
| Ctrl + Shift + F6 | Switch between High and Balanced during a match |
| Ctrl + F7 | Compare the original framebuffer with Aurora |
| F11 | Toggle fullscreen |

Press **Ctrl + F6** during a match to switch to **Economy**. The preset name appears on screen. Economy reduces shadows and caps the 3D battlefield at 1280 pixels wide (720p on a 16:9 screen). The interface and display keep their usual size. Press the shortcut again to restore the previous detail setting.

For a large match, press **Ctrl + Shift + F6** to try **Balanced**. This keeps the lighting, shadows and animation from High. On a 1080p screen the world renders at native size. On a 4K screen the world renders at 2560 × 1440 with a 4K interface. Press the shortcut again for **High**.

Aurora starts in High by default. Set `AURORA_QUALITY=balanced` to start in Balanced. Set `AURORA_QUALITY=economy` before launching to start in Economy. For a lower resolution on slower GPUs, set `AURORA_FIELD_WIDTH=960` as well. Economy accepts widths from 640 to 3840 and never enlarges the battlefield beyond the display size.

At wide zoom or a low angle, hover briefly over a distant target so the game can bring it into reach. Aurora holds the 3D view steady as the original camera moves. If you see the out-of-range warning, wait for the cursor to change and click again. Other players’ objects outside the original view may be missing if the game has not shown them recently.

The Windows port is for offline play. Two Linux clients on the same PC matched at 41 checkpoints through tick 1,200. Tests covered all 14 mission openings. Separate PCs and complete campaign playthroughs remain unverified.

## Contribute a model

1. [Download the editable Blender ZIP](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.12/Aurora-Preview-Blender-Scenes.zip) and extract it. Search the included models.csv index for an ID.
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
