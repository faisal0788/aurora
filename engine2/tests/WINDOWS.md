# Tideline native Windows acceptance run

Use an x64 Windows PC with a Direct3D 12 GPU and a current graphics driver, speakers or headphones, and a keyboard and mouse. Run the installed build as a standard user. Record the date, installer digest, Windows edition and build, CPU, GPU, driver, display, DPI scale, audio device, and any accommodations. Keep one results folder for each build and machine.

**Evidence status** — The script can validate the audio files and drive a portable client under PowerShell on Linux. Native Windows acceptance is pending. Linux offscreen rendering, a dummy audio backend, and Wine cannot verify Windows desktop integration, native drivers, real speaker output, monitor scaling, or first-time player results.

## Installed build

1. Use a test account with no existing Tideline installation. Compare `Get-FileHash .\Tideline-Windows-x64-Setup.exe` with the digest supplied for the build. Record any OS warnings. Install the matching package and check the Start menu and desktop shortcuts. Keep personal game profiles separate.
2. Copy `windows.ps1` from this build's tests folder. In Windows PowerShell 5.1 or PowerShell 7, run the following from the script directory. The command uses the default installation in `%LOCALAPPDATA%\AuroraTideline`. For a custom install add `-InstallDir 'D:\Games\Aurora Tideline'`. Use `-ResultsRoot` to select a local disk with space for uncompressed screenshots. Allow several GB for 4K.

   ```powershell
   .\windows.ps1 -ResultsRoot "$HOME\TidelineTests"
   ```

3. For the full display matrix, run the following on a 4K-capable system. Run the benchmark on an idle machine, connected to power. Avoid overlapping builds and capture tools.

   ```powershell
   .\windows.ps1 -Sizes '1920x1080,3840x2160' -AuditModels -Benchmark -ResultsRoot "$HOME\TidelineTests"
   ```

Each invocation creates a unique evidence folder and prints its path. Each mode and resolution uses a separate fresh profile. The script never loads a regular save. It starts no server. It does not install, uninstall, upload, or delete files. The Harbor check intentionally damages one disposable test save to exercise recovery. The default timeout stops only the child started by the script after 300 seconds per check. Use `-TimeoutSeconds 600` for a slow diagnostic run.

| Evidence | Acceptance check |
| --- | --- |
| `results.txt` | Confirm the client digest, OS, resolutions and results. An exception or nonzero process exit requires investigation. Keep the failed run alongside a retry. |
| `audio.csv` | All 152 expected WAV files must be present, complete, and 32 kHz 16-bit PCM. The four score loops must match their expected lengths. Compare SHA-256 values by cue across installs of the same build. Run `-PayloadOnly` for a standalone check of the audio directory. |
| `smoke-*.log` and corresponding profiles | Inspect the renderer, actual pixel size, SDL audio driver, exit status, and saved BMPs. Windows runs require an active output device and all 152 clips loaded by the client. The four modes cover the core game, teams, Harbor Watch, and the linked campaign. Review small text, overlays, alerts, placement, silhouettes, camera framing and result panels for clipping or missing art. |
| `audit-models-1440x810.log` | Both views of all models render. Representative rigs change pose. |
| `battle-benchmark-*.log` | Each report should show 300 ticks and 900 measured frames. Survivor counts and simulation hashes must agree across sizes. Record average FPS and p95. Flag any p95 of 16.7 ms or more separately from functional failures. The default fresh profile tests one graphics configuration. |

## Native graphics and packaging

The default build renders the battlefield and tactical map with SDL3 GPU on Direct3D 12. The regular Windows test requires `Battlefield | SDL3 GPU | direct3d12` in the client log. The main smoke test also checks the GPU map driver, contact position, color and fog visibility. Verify the adapter name and actual pixel size in the log before reporting performance.

Use `-PackageOnly` on a clean installation or extracted Windows installer to validate the three x64 executables, `SDL3.dll`, `SDL3_ttf.dll`, both license files and the complete audio bank without launching the game. This also runs on PowerShell 7 on Linux when given an explicit Windows payload directory.

```powershell
.\windows.ps1 -PackageOnly -InstallDir 'D:\Games\Aurora Tideline'
```

For an upgrade test, install over an older copy in the same test account. Check that Setup removes the obsolete SDL2 DLLs and `tide-chart.dll`. Repeat the package and smoke checks, then confirm that a saved game and any user-added files survived.

For a large-battle comparison, run `tideline.exe --no-updates --mass-benchmark --size 1920x1080 --profile beta-mass-1080` with a fresh profile. Repeat at `3840x2160` with a different profile. Record average FPS, p95 frame time, survivor count and simulation hash for each run.

### Optional OpenGL comparison

For a separately compiled `-DTIDELINE_NATIVE_GPU=OFF` client, add `-LegacyGL` to the test command. This checks SDL2 and SDL2_ttf, plus SDL3 if the optional tactical map module is present. Use a compatibility OpenGL driver. To test just the simpler map on the native build, set `TIDELINE_LEGACY_MAP=1` and clear `TIDELINE_REQUIRE_GPU_MAP` before a smoke run. Remove both overrides before the full acceptance run.

## Hands-on checks

Launch the game normally from the test account. Use real output devices. Record pass, fail or untested beside each item with the observed behavior and a screenshot or reproduction steps for each failure.

- **Desktop and input.** Launch via both shortcuts. Resize to 960 × 640, then maximize. Toggle F11, Alt+Tab away and back, and move between displays with different scaling where available. At 100% and 150% Windows scaling, check pointer alignment on menu buttons, minimap corners, unit selection, box selection and building placement. Confirm keyboard input after focus returns.
- **Readability and motion.** At minimum size and 4K, test the smallest and largest UI settings. Enable high contrast, large captions, reduced motion and reduced flashes. Check all controls are reachable. Switch through all production groups, start two queues, change selection and check the progress panel, Next, pause and cancellation. Switch subtitles off, mute audio, save and restart. Check that dialogue stays hidden and objectives and alerts remain visible, then enable subtitles again. Verify the intro uses static views with reduced motion, Space skips it, and captions and alerts remain legible during combat. Remap the last-alert key, restart, mute sound and jump to an off-camera threat using the new key.
- **Audio.** Listen to the menu, coast, construction and combat. Adjust music, voices, battle and alerts independently. Select armor, infantry, aircraft and vessels across all three fleets. Check intelligibility under fire, stereo position, dialogue against captions, and full mute. A complete CSV or a working dummy device cannot establish audible playback. If safe on the test rig, start once without an output device and confirm the game remains playable with captions. Reconnect and restart for the next check.
- **Campaign and recovery.** Finish First Landing. Save during Harbor Watch, quit, resume, win and verify Cinder Pass unlocks after a restart. Retry a defeat and check objectives and timer. In Borrowed Voice, verify that destruction of the relay lab fails the mission and capture allows a win. Complete Daybreak, restart, check best times and replay a chapter. In the replay browser inspect a completed run, pause, seek both ways, change speed and verify the end state.
- **Private match.** With two matching builds on a trusted test network, verify teams, ready states, orders, reconnect after a client restart, and a rematch. Compare the final tick and hash from the same match. Exclude live seat files and private connection details from reports.
- **Removal.** After preserving the evidence, use Installed apps to remove the test installation. Confirm the shortcuts and packaged files are gone. Confirm the separate results folder and player saves survive. On reinstall, verify the same build can load a retained save.

## Human evaluation

Follow the [first-play protocol](../playtest/README.md) independently. Use ten different first-time players, with no coaching. The same eight or more must deploy, bank income and order a counterattack within 300 seconds. Observe them **before** showing tutorial routes or any scripted run. Keep unobserved fields empty. Record measured failures and incomplete sessions separately.
