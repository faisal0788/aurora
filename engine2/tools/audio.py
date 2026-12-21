"""Prepare Tideline's existing Aurora WAV stems for SDL, with no run-time decoder dependency."""
import argparse
from pathlib import Path
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument("pack", type=Path, help="Extracted Aurora-Tideline-Audio.zip Audio directory")
parser.add_argument("--out", type=Path, default=Path(__file__).resolve().parents[1] / "assets" / "audio")
args = parser.parse_args()
files = ["Score/Build-120bpm-8bars", "Score/Battle-120bpm-16bars",
         "Effects/Main-gun", "Effects/Foundry-door", "Effects/Ashfall"]
for role, names in {
    "Bastion": "select ready move flank target fire damaged clear",
    "Rifle-team": "select alert move cross cover contact attack secure",
    "Kestrel": "select takeoff move coast target attack break return",
}.items():
    files.extend(f"Voices/{role}/{name}" for name in names.split())
sources = [args.pack / (name + ".wav") for name in files]
for wav in sources:
    if not wav.is_file():
        parser.error(f"Missing source {wav}")
for wav in sources:
    dest = args.out / wav.relative_to(args.pack)
    dest.parent.mkdir(exist_ok=True, parents=True)
    subprocess.run(["ffmpeg", "-nostdin", "-v", "error", "-y", "-i", str(wav), "-ar", "32000",
                    "-ac", "1" if "Voices" in wav.relative_to(args.pack).parts else "2", "-map_metadata", "-1",
                    "-c:a", "pcm_s16le", str(dest)], check=True)
