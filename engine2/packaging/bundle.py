"""Package only Tideline, its resources and SDL. Requires a Linux builder."""

import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import tarfile
import tempfile

here = Path(__file__).resolve().parent
root = here.parent
parser = argparse.ArgumentParser()
parser.add_argument("out", type=Path)
parser.add_argument("--linux", type=Path)
parser.add_argument("--windows", type=Path)
parser.add_argument(
    "--appimage-sdk",
    type=Path,
    help="Directory with uruntime 0.8.5 lite and uruntime.LICENSE",
)
args = parser.parse_args()
out = args.out.resolve()
out.mkdir(parents=True, exist_ok=True)
copy = shutil.copy2


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def runtime(build, windows=False):
    # Use the client's imports, not leftover DLLs or chart modules after
    # switching renderers in the same CMake build directory.
    client = build / ("tideline.exe" if windows else "tideline")
    headers = subprocess.check_output(
        ["objdump", "-p", client], env={**os.environ, "LC_ALL": "C"}, text=True
    )
    imports = set(re.findall(r"^\s*(?:NEEDED|DLL Name:)\s+(\S+)", headers, re.M))
    if windows:
        old = {"SDL2.dll", "SDL2_ttf.dll"}
        new = {"SDL3.dll", "SDL3_ttf.dll"}
        if imports & (old | new) not in (old, new):
            raise ValueError(f"Expected a matching SDL and SDL_ttf DLL pair in {client}")
        native = new <= imports
        libraries = new if native else old
    else:
        # Release builds link both SDL3 libraries statically. System FreeType
        # is resolved like libcurl. Don't ship a broken shared SDL3 build.
        if any(lib.startswith("libSDL3") for lib in imports):
            raise ValueError("Linux packages require static SDL3 and SDL3_ttf")
        old = {"libSDL2-2.0.so.0", "libSDL2_ttf-2.0.so.0"}
        libraries = old & imports
        native = not libraries
    if not imports:
        raise ValueError(f"Cannot identify runtime libraries for {client}")
    chart = build / ("tide-chart.dll" if windows else "tide-chart.so")
    if not native and chart.is_file():
        libraries.add(chart.name)
        if windows:
            libraries.add("SDL3.dll")
    return native, sorted(libraries)


def files(stage, build, native, libraries):
    for doc in ("README.md", "FIELD-CONTROLS.md", "ADVANCED-WARFARE.md", "MULTIPLAYER.md", "ALPHA13-BALANCE.md", "BETA4-BALANCE.md"):
        copy(root / doc, stage)
    copy(root / "Fleet-roster.csv", stage)
    copy(root / "tools" / "report.py", stage)
    (stage / "assets").mkdir()
    for f in (
        "SilentChannel.mpg",
        "SilentChannel.srt",
        "PL_MPEG-LICENSE.txt",
        "Display.ttf",
        "Hangar.bmp",
        "Interface.ttf",
        "Heading.ttf",
        "Body.ttf",
        "Barlow-LICENSE.txt",
        "Font-LICENSE.txt",
    ):
        copy(root / "assets" / f, stage / "assets")
    if native or "SDL3.dll" in libraries or "tide-chart.so" in libraries:
        copy(root / "third_party" / "SDL3-LICENSE.txt", stage)
    if native:
        copy(root / "third_party" / "SDL3_ttf-LICENSE.txt", stage)
    else:
        for name in ("SDL-LICENSE.txt", "SDL_ttf-LICENSE.txt"):
            copy(root / "assets" / name, stage / "assets")
    shutil.copytree(root / "assets" / "audio", stage / "assets" / "audio")
    art = stage / "assets" / "aurora"
    art.mkdir()
    for name in ("fleet.dat", "surface.vert", "surface.frag", "works.bmp", "earth.bmp"):
        copy(build / "assets" / "aurora" / name, art)
    for lib, name in [("libfreetype6", "Freetype"), ("libharfbuzz0b", "Harfbuzz")]:
        copy(
            Path("/usr/share/doc") / lib / "copyright",
            stage / "assets" / (name + "-NOTICE.txt"),
        )


def appimage(stage, sdk):
    runtime = sdk / "uruntime"
    license = sdk / "uruntime.LICENSE"
    if (
        digest(runtime)
        != "95fcae18298788ee08e8fc29c4e33ac85dcd2b01fb631dda33d60b8ab8e5b4a5"
    ):
        raise ValueError("Wrong uruntime")
    if (
        digest(license)
        != "c4b670b0607ef626e670733093c9e4304b3bacc5076742de826d45f83e12e9d3"
    ):
        raise ValueError("Wrong runtime license")
    copy(license, stage)
    stub = runtime.read_bytes().replace(b"URUNTIME_EXTRACT=3", b"URUNTIME_EXTRACT=1")
    finish = out / "Tideline-x86_64.AppImage"
    squash = stage.parent / "image.sq"
    subprocess.run(
        [
            "mksquashfs",
            stage,
            squash,
            "-noappend",
            "-all-root",
            "-no-progress",
            "-quiet",
            "-comp",
            "zstd",
            "-b",
            "1M",
        ],
        check=True,
    )
    finish.write_bytes(stub + squash.read_bytes())
    finish.chmod(0o755)
    subprocess.run([finish, "--help"], check=True)


def linux(folder):
    stage = folder / "AppDir"
    stage.mkdir()
    native, libraries = runtime(args.linux)
    files(stage, args.linux, native, libraries)
    if native:
        copy(root / "online" / "NOTICE.txt", stage / "NETWORK-LICENSE.txt")
    for name in ("tideline", "tideline-server", "tide-balance", *(["tideline-network"] if native else [])):
        exe = args.linux / name
        if exe.read_bytes()[:5] != b"\x7fELF\x02":
            raise ValueError("Expected 64-bit ELF")
        copy(exe, stage)
    copy(here / "AppRun", stage)
    copy(here / "tideline.svg", stage)
    (stage / "AppRun").chmod(0o755)
    (stage / "tideline.desktop").write_text(
        "[Desktop Entry]\nType=Application\nName=Aurora Tideline\nExec=AppRun\nIcon=tideline\nCategories=Game;StrategyGame;\n"
    )
    (stage / "lib").mkdir()
    for name in libraries:
        if name == "tide-chart.so":
            copy(args.linux / name, stage)
        else:
            copy(Path("/usr/lib/x86_64-linux-gnu") / name, stage / "lib" / name)
    archive = folder / "linux.tar.gz"
    with tarfile.open(archive, "w:gz", compresslevel=5) as stream:
        for f in sorted(stage.iterdir()):
            stream.add(f, arcname=f.name)
    run = out / "Tideline-Linux-x86_64.run"
    header = (
        (here / "install.sh").read_bytes().replace(b"@SHA@", digest(archive).encode())
    )
    run.write_bytes(header + archive.read_bytes())
    run.chmod(0o755)
    subprocess.run(["sh", run, "--verify"], check=True)
    if args.appimage_sdk:
        appimage(stage, args.appimage_sdk)


def windows(folder):
    stage = folder / "Win"
    stage.mkdir()
    native, libraries = runtime(args.windows, windows=True)
    files(stage, args.windows, native, libraries)
    # Leave user additions in place during uninstall.
    audio = stage / "assets" / "audio"
    files_to_remove = sorted(audio.rglob("*"), key=lambda f: (-len(f.parts), f))
    commands = []
    for f in files_to_remove + [audio]:
        relative = str(f.relative_to(stage)).replace("/", "\\").replace("$", "$$")
        if '"' in relative or "\n" in relative or "\r" in relative:
            raise ValueError("Unsupported package filename")
        commands.append(('RMDir' if f.is_dir() else 'Delete') + ' "$INSTDIR\\' + relative + '"')
    (stage / "audio-remove.nsh").write_text("\n".join(commands) + "\n")
    if native:
        copy(root / "online" / "NOTICE.txt", stage / "NETWORK-LICENSE.txt")
    for name in ("tideline.exe", "tideline-server.exe", "tide-balance.exe", *libraries,
                 *(["tideline-network.exe"] if native else [])):
        src = args.windows / name
        data = src.read_bytes()
        pe = int.from_bytes(data[60:64], "little")
        if data[pe : pe + 6] != b"PE\0\0\x64\x86":
            raise ValueError("Expected a Windows x64 file for " + name)
        copy(src, stage)
    subprocess.run(
        [
            "makensis",
            "-V2",
            "-DOUTPUT=" + str(out / "Tideline-Windows-x64-Setup.exe"),
            "-DPAYLOAD=" + str(stage),
            here / "windows.nsi",
        ],
        check=True,
    )


with tempfile.TemporaryDirectory() as tmp:
    if args.linux:
        linux(Path(tmp))
    if args.windows:
        windows(Path(tmp))
    if not (args.linux or args.windows):
        parser.error("Supply at least one build")
    (out / "SHA256SUMS.txt").write_text(
        "".join(
            digest(f) + "  " + f.name + "\n"
            for f in sorted(out.glob("Tideline-*"))
            if f.is_file()
        )
    )
