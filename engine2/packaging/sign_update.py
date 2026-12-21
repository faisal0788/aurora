"""Create the signed Tideline channel after packaging all four release files."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
header = (root / "src/updates.hpp").read_text()
version = re.search(r'version\[\] = "([^"]+)"', header)[1]
public = re.search(r'publicKey\[\] = "([0-9a-f]{64})"', header)[1]
names = re.findall(r'"(Tideline-[A-Za-z0-9._-]+)"', header)
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("packages", type=Path)
parser.add_argument("--key", required=True, type=Path, help="Local Ed25519 private PEM, outside the repository")
parser.add_argument("--note", required=True, action="append", help="Three short in-game release notes")
args = parser.parse_args()
if root.parent in args.key.resolve().parents:
    parser.error("Keep the signing key outside the checkout")
if len(args.note) != 3 or any(not re.fullmatch("[ -~]{1,72}", text) for text in args.note):
    parser.error("Supply three printable ASCII --note lines of up to 72 characters each")
if len(names) != 4 or len(set(names)) != 4:
    parser.error("Expected four platform filenames in updates.hpp")
key = subprocess.check_output(["openssl", "pkey", "-in", args.key, "-pubout", "-outform", "DER"])
if key.hex() != "302a300506032b6570032100" + public:
    parser.error("Key does not match this client's Ed25519 public key")
lines = ["tideline-v1", version, *args.note]
sums = []
for name in names:
    package = args.packages / name
    if package.is_symlink() or not 0 < package.stat().st_size <= 2**31:
        parser.error(f"Invalid package {name}")
    sha, digest = hashlib.sha256(), hashlib.sha512()
    with package.open("rb") as f:
        for block in iter(lambda: f.read(1048576), b""):
            sha.update(block)
            digest.update(block)
    sums.append(f"{sha.hexdigest()}  {name}\n")
    lines.append(f"{name} {package.stat().st_size} {digest.hexdigest()}")
body = ("\n".join(lines) + "\n").encode("ascii")
with tempfile.TemporaryDirectory() as folder:
    payload = Path(folder) / "message"
    payload.write_bytes(body)
    sig = subprocess.check_output(["openssl", "pkeyutl", "-sign", "-rawin", "-inkey", args.key, "-in", payload])
if len(sig) != 64:
    parser.error("Failed to sign release")
channel = root / "updates/channel-v1.txt"
channel.parent.mkdir(exist_ok=True)
channel.write_bytes(sig.hex().encode("ascii") + b"\n" + body)
(args.packages / "SHA256SUMS.txt").write_bytes("".join(sums).encode("ascii"))
print(f"Signed Tideline {version} for {len(names)} packages")
