"""Check graphics, menus and simulation parity in disposable user profiles."""

import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile


def run(*args):
    result = subprocess.run(
        args, stdout=subprocess.PIPE, text=True, timeout=180, check=True
    )
    print(result.stdout, end="")
    return result.stdout


def outcome(text):
    match = re.search(r"(\d+) survivors, hash (\d+)", text)
    if not match:
        raise RuntimeError("Battle did not finish")
    return match.groups()


def main():
    client, headless = sys.argv[1:3]
    reference = outcome(run(headless))
    scale = Path(headless).resolve().with_name("tide-scale-tests" + Path(headless).suffix)
    mass = outcome(run(scale)) if scale.is_file() else None
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        for size in sys.argv[3:] or ["1920x1080", "3840x2160"]:
            profile = root / size
            command = [client, "--profile", profile, "--size", size]
            run(*command, "--smoke")
            run(client, "--profile", root / (size + "-maps"), "--size", size, "--map-scenes")
            run(client, "--profile", root / (size + "-teams"), "--size", size, "--smoke-teams")
            run(client, "--profile", root / (size + "-harbor"), "--size", size, "--smoke-harbor")
            run(client, "--profile", root / (size + "-campaign"), "--size", size, "--smoke-campaign")
            result = outcome(run(*command, "--battle-benchmark"))
            if result != reference:
                raise RuntimeError(
                    f"{size} diverged. Expected {reference}, got {result}"
                )
            if mass and outcome(run(*command, "--mass-benchmark")) != mass:
                raise RuntimeError(f"{size} large battle diverged from {mass}")
            print(f"Verified {size} against the simulation-only run")

    server = Path(client).resolve().with_name("tideline-server")
    subprocess.run([sys.executable, Path(__file__).with_name("observer.py"), server, client], check=True, timeout=75)
    for mode in ("four", "eight", "mixed", "weather", "beta", "beginner"):
        subprocess.run(
            [sys.executable, Path(__file__).with_name("multiplayer.py"), server, client],
            check=True, timeout=90, env={**os.environ, "TIDE_MATCH": mode, "TIDE_GRAPHICS": "1"}
        )


if __name__ == "__main__":
    main()
