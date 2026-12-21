# Aurora updates

> **Archived.** Aurora Meridian ended with Preview 15. See the [current Tideline guide](https://github.com/faisal0788/aurora/blob/main/engine2/README.md#play-the-alpha) for the supported game.

The launcher checks [Aurora's GitHub releases](https://github.com/faisal0788/aurora/releases) before play. It follows published stable and numbered preview releases for your package type. Local source commits, draft releases and dedicated room servers are excluded. First-time setup and the AppImage's verification and dependency checks can run without contacting GitHub.

## Use the updater with Preview 13

Existing installers cannot add a new launcher by themselves. Close Aurora, finish the original setup if needed, then [download updater.py](https://raw.githubusercontent.com/faisal0788/aurora/main/packaging/updater.py) and save it in Downloads. Use Python 3.10 or newer. On Windows, use a separate Python installation so Aurora can replace its bundled runtime.

Run the command for your installation instead of your usual shortcut. Replace the tag if your installed version differs. For an AppImage, the tag always describes the **original file** you point to. You can keep using the same command after updates. Append `--online` to start a private room session.

### Linux AppImage

~~~sh
python3 ~/Downloads/updater.py --appimage ~/Downloads/Aurora-Preview-x86_64.AppImage --from-tag v0.1.0-preview.13
~~~

### Ubuntu installer

~~~sh
python3 ~/Downloads/updater.py --installed ~/.local/share/AuroraPreview --from-tag v0.1.0-preview.13
~~~

If you used `--prefix`, substitute that installation directory.

### Windows installer

In PowerShell, run

~~~powershell
py -3 "$HOME\Downloads\updater.py" --installed "$env:LOCALAPPDATA\AuroraPreview" --from-tag v0.1.0-preview.13
~~~

## What happens at launch

- Append `--check-updates` to check without installing or `--update-only` to install without playing. Set the environment variable `AURORA_OFFLINE=1` to skip the automatic check. This does not change the networking requirements of online rooms.
- For a new release, the launcher checks the size and SHA-256 reported by GitHub or the release checksum file. This checks integrity against the published release. The packages are unsigned.
- Allow room for a temporary copy of your installation, the download and the build. The launcher backs up your private game profile and runs the matching installer. Preparation can take several minutes. Keep Aurora closed until it finishes.
- On installation failure, the launcher restores the snapshot. If interrupted, run the same launcher again to complete recovery. Keep your own backups of important saves.
- If GitHub is unreachable, Aurora uses the installed version. For AppImages, keep the original file and the update cache. The newest installed image runs from that cache, even when offline.

The update cache is beside the installation or AppImage data directory. By default it is `~/.local/share/.AuroraAppImage-updates` for AppImage, `~/.local/share/.AuroraPreview-updates` for Ubuntu and `%LOCALAPPDATA%\.AuroraPreview-updates` for Windows. See `launcher.log` and `setup.log` there if an update fails.

## Release packaging and tests

Build each package with the same release identifier. The following example assumes you have [prepared the build dependencies](https://github.com/faisal0788/aurora/blob/v0.1.0-preview.15/README.md#build-the-installers-from-source) and set `TAG` to the release tag, such as `v0.1.0-preview.15` or `v0.1.0`.

~~~sh
python3 tests/test_updater.py
python3 packaging/package.py outputs --platform both --release-tag "${TAG:?Set TAG to the GitHub release tag}"
python3.12 packaging/appimage/build_image.py outputs --release-tag "$TAG"
~~~

Publish the standard filenames with a SHA-256 digest for each package. The launcher reads GitHub's asset digest first and supports `<filename>.sha256` or `SHA256SUMS.txt` when that digest is absent. A release without a matching package and checksum cannot install automatically.
