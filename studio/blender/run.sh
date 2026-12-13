#!/bin/bash
# All package, user data and temporary files belong to this directory only.
set -euo pipefail
code="$(cd "$(dirname "$0")" && pwd)"
cd "$code/../.."
mkdir -p work/blender-art
cd work/blender-art
export HOME="$PWD/home" TMPDIR="$PWD/tmp" XDG_CACHE_HOME="$PWD/cache" XDG_CONFIG_HOME="$PWD/home/config" XDG_DATA_HOME="$PWD/home/data"
export UV_PYTHON_INSTALL_DIR="$PWD/python" UV_TOOL_BIN_DIR="$PWD/bin" UV_CACHE_DIR="$PWD/cache/uv" UV_PYTHON_BIN_DIR="$PWD/bin" UV_NO_CACHE=1 UV_NO_PROGRESS=1
export PIP_NO_CACHE_DIR=1 PIP_DISABLE_PIP_VERSION_CHECK=1 PYTHONDONTWRITEBYTECODE=1 OMP_NUM_THREADS=2 OPENBLAS_NUM_THREADS=1 NUMEXPR_NUM_THREADS=1
export CUDA_VISIBLE_DEVICES='' HIP_VISIBLE_DEVICES='' ROCR_VISIBLE_DEVICES='' ONEAPI_DEVICE_SELECTOR='*:cpu'
export BLENDER_USER_CONFIG="$PWD/home/config" BLENDER_USER_SCRIPTS="$PWD/home/scripts" BLENDER_USER_DATAFILES="$PWD/home/data"
mkdir -p "$HOME"/{config,scripts,data} tmp cache assets qa
unset DISPLAY WAYLAND_DISPLAY
if [[ $1 = bootstrap ]];then
    if [[ ! -x venv311/bin/python ]]; then uv --no-cache venv --python 3.11 venv311; fi
    uv --no-cache pip install --python venv311/bin/python 'bpy==4.5.17'
    exec venv311/bin/python -c 'import bpy;print(bpy.app.version_string)'
fi
if [[ $1 = compile ]];then
    exec g++ -O2 -std=c++17 -Wall -Wextra "$code/austudio.cpp" -o austudio
fi
name="${1:?Give a studio script}"
shift
exec nice -n 12 venv311/bin/python "$code/$name" "$@"
