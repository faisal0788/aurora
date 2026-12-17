#!/usr/bin/env bash
set -euo pipefail
root=$(dirname "$(readlink -f "$0")")
exec python3 -I "$root/app/packaging/updater.py" --installed "$root" "$@"
