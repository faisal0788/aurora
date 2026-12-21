# Aurora for Linux

> **Archived.** Aurora Meridian ended with Preview 15. See the [current Tideline guide](https://github.com/faisal0788/aurora/blob/main/engine2/README.md#play-the-alpha) for the supported game.

[Download the Linux AppImage](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.15/Aurora-Preview-x86_64.AppImage) · [SHA-256 checksum](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.15/Aurora-Preview-x86_64.AppImage.sha256) · [Preview 15 release notes](https://github.com/faisal0788/aurora/releases/tag/v0.1.0-preview.15)

## First launch

1. In desktop mode, save **Aurora-Preview-x86_64.AppImage** in a folder you can write to, such as Downloads.
2. Right-click it, open **Properties → Permissions** and enable **Allow executing file as program** or **Is executable**.
3. Double-click the AppImage. Check the detected game folder or use **Browse** to select the folder containing `gamemd.exe` and the MIX archives from your own compatible Yuri’s Revenge 1.001 installation.
4. Choose **Prepare and play**. Leave the window open for several minutes. Use the same AppImage on future launches. Choose **Single player → Skirmish** to play.

Aurora checks Steam libraries, including Flatpak Steam and custom library locations. On a system meeting the requirements below, setup runs offline without an administrator password or system package installation. The [AppImage runtime](https://github.com/VHSgunzo/uruntime/tree/v0.8.5) extracts temporarily on launch, so it works without FUSE. Both the temporary folder and the data folder must permit running programs.

Use a recent x86-64 Linux desktop with glibc 2.39 or newer, X11 or XWayland, support for 32-bit programs and working 32-bit OpenGL 3.3 compatibility drivers. Allow about 6 GB free and use AC power for the first build. The AppImage uses CPU and memory during this step. For online skirmishes, run `./Aurora-Preview-x86_64.AppImage --online` and follow the [private room guide](../../online/README.md). Bazzite and handheld controls have not been tested on native hardware.

## Terminal and troubleshooting

New tagged builds check GitHub before play after initial setup. Keep opening the same AppImage, which will launch a newer verified copy from the local update cache. Use `--check-updates` to check without installing, `--update-only` to update without starting a game, or `AURORA_OFFLINE=1` to skip the automatic check. For Preview 13 and earlier, see the [standalone launcher](../UPDATES.md).

From the folder where you saved the AppImage, the terminal equivalents are

```sh
chmod +x Aurora-Preview-x86_64.AppImage
./Aurora-Preview-x86_64.AppImage
```

To select a folder explicitly on first launch, replace the path in the following command.

```sh
./Aurora-Preview-x86_64.AppImage --game "/path/to/Red Alert 2"
```

Use `--verify` to check the embedded files, `--check` to check application dependencies and game detection, or `--no-gui --setup-only` for terminal setup. A successful dependency check does not test rendering. If an AppImage download has a matching checksum file, use `sha256sum -c Aurora-Preview-x86_64.AppImage.sha256` from the download folder.

Aurora stores the private game copy, build and settings under `~/.local/share/AuroraAppImage` (or `$XDG_DATA_HOME/AuroraAppImage`). Logs are under `logs/`. A failed setup can be retried by opening the AppImage again. Updates reuse the existing private game folder. Removing the AppImage leaves personal data in place. Back up `runtime/host/game` and `work/mods/yr/Aurora` before deleting any local data.
