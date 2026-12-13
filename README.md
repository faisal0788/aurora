# Aurora

Aurora is a single-player graphics and interface mod for **Command & Conquer: Red Alert 2 – Yuri’s Revenge**. It adds a real-time 3D camera, new vehicle and building meshes, animated units, terrain, water, shadows and a redesigned interface. It uses the local game simulation through [redalert2-recomp](https://github.com/sp00nznet/redalert2-recomp/tree/3cdf92810482f19aa6475bc98ee2233cf91e3005) and [pcrecomp](https://github.com/sp00nznet/pcrecomp/tree/e3c9e025a9093242487c96b47eec321792dc0928).

**Preview.** The target is visual modernization with the original rules. Gameplay equivalence is still under test. This repository contains the mod and installer sources. The game executable, game archives, lifted game code, saved games and prebuilt installers are excluded.

## Requirements

- A compatible local **Yuri’s Revenge 1.001** installation. The host uses the Steam build of gamemd.exe with PE timestamp 0x3BDF544E, the original data archives and Blowfish.dll. The Windows build also uses Binkw32.dll from the game. Use a trusted, unmodified installation.
- A PC with an x86-64 processor and 32-bit application support. Both builds run as native x86 applications. The installer on Windows uses 64-bit Python to prepare the game.
- A graphics driver with OpenGL 3.3 compatibility support, internet access during installation and about 10 GB of free space for the game copy, compiler, models and build files. A dedicated GPU is recommended.

The [host’s setup notes](https://github.com/sp00nznet/redalert2-recomp/tree/3cdf92810482f19aa6475bc98ee2233cf91e3005#getting-started) describe the local-game requirement. Recompilation translates executable code. The runtime also reads data and resources from gamemd.exe, maps and artwork from MIX files and tables from the local game. Setup creates an independent copy of the required files, leaving the original folder and saves alone. Keep the private copy in place after installation.

## Install a locally built package

### Linux

Ubuntu 24.04 x86-64 is the tested configuration. Run the installer in a terminal. It checks for i386 development libraries, offers to install missing Ubuntu prerequisites using apt, then builds under your home directory.

~~~sh
bash Aurora-Preview-Linux-x86_64.run
~~~

If automatic detection misses the game, use the folder picker or pass an explicit directory.

~~~sh
bash Aurora-Preview-Linux-x86_64.run --game "/path/to/Red Alert 2"
~~~

Launch **Aurora Preview** from Applications or run **Play Aurora** in ~/.local/share/AuroraPreview. The **Uninstall Aurora** script in that folder keeps the local game copy and saves. Use --verify to check the package without installing.

### Windows

Run **Aurora-Preview-Windows-x64-Setup.exe** on Windows 10 or 11 x64. Confirm the existing folder containing gamemd.exe and the MIX files. Setup downloads a pinned WinLibs compiler and checks its SHA-256 before extraction. The native SDL and OpenGL application runs without WSL or Wine. The package is unsigned. Windows testing so far has used Wine on Linux.

Launch **Aurora Preview** from Start or the desktop. The installation lives under %LOCALAPPDATA%\AuroraPreview. Windows Apps settings can remove the program while preserving the local game copy and saves.

Both platforms keep build and startup logs under the installation's logs folder. The working game copy lives under runtime/host/game and the Aurora profile lives under work/mods/yr/Aurora. Reinstalling uses the private game copy already there. Back up both directories before removing the entire installation.

## First skirmish

Choose **Single player** and **Skirmish**. Use the mouse wheel to zoom and hold Ctrl while dragging the middle mouse button to orbit and tilt.

| Control | Action |
| --- | --- |
| Ctrl + Left / Right | Rotate by 15 degrees |
| Ctrl + Up / Down | Tilt the camera |
| Ctrl + P | Switch perspective and orthographic projection |
| Ctrl + 0 | Reset the camera |
| Ctrl + H | Hide or restore the interface |
| Ctrl + F5 | Switch between 3D and hybrid rendering |
| Ctrl + F7 | Compare the original framebuffer with Aurora |
| F11 | Toggle fullscreen |

The host reports objects from the original visible area. At low angles or extreme rotation, the camera can expose ground beyond that area and some objects can disappear. The Windows port is for offline play. Multiplayer, full campaign coverage and gameplay parity are unverified.

## Build the installers from source

Use a Linux build machine with Git, Python 3.12, pip, patch, Bash, curl, make, tar and xz. The Windows package also needs NSIS, a POSIX-thread i686 MinGW-w64 GCC toolchain and its binutils. No original game files are needed to build the installers.

~~~sh
python3 packaging/package.py outputs --platform linux
bash packaging/sdk.sh
python3 packaging/package.py outputs --platform windows
~~~

The builder fetches specific upstream commits and applies the patches in packaging. To use existing Git checkouts, set YR_NATIVE and PCRECOMP to their repository paths. Remove the cached host.tar.xz and pcrecomp.tar.xz in work/packages/cache after modifying those patches.

The five archives under packaging/geometry contain 532 Aurora mesh inputs. Setup extracts them to work/mesh-edits and compiles the GPU buffers. The procedural sources and editing tools live in studio. The compact voxel fallback models are authored by Aurora. See [the art notes](Art.md) and [Blender tooling](studio/blender/README.md).

## Attribution

The host and recompilation toolkit retain their upstream licenses and notices in the installers. See [Host-LICENSE](Host-LICENSE) and the [host notice](https://github.com/sp00nznet/redalert2-recomp/blob/3cdf92810482f19aa6475bc98ee2233cf91e3005/NOTICE.md). The game and its trademarks belong to their respective owners. Aurora is an independent fan project.
