"""Check graphics, menus and simulation parity in disposable user profiles."""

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
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        for size in sys.argv[3:] or ["1920x1080", "3840x2160"]:
            profile = root / size
            command = [client, "--profile", profile, "--size", size]
            run(*command, "--smoke")
            result = outcome(run(*command, "--battle-benchmark"))
            if result != reference:
                raise RuntimeError(
                    f"{size} diverged. Expected {reference}, got {result}"
                )
            print(f"Verified {size} against the simulation-only run")


if __name__ == "__main__":
    main()
