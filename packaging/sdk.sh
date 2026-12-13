#!/usr/bin/env bash
# Assemble the Windows SDK used by package.py on a Linux build machine.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$root/work/packages/tools"
cd "$root/work/packages/tools"
get() {
    local file=$1 hash=$2 url=$3
    [[ -s "$file" ]] || curl --fail --location --retry 2 -o "$file" "$url"
    echo "$hash  $file" | sha256sum -c -
}
get SDL2-devel-2.32.10-mingw.tar.gz 83a5d74012311edc3c0d40ea6faecbe57ad692aa033fa5dc273cc937e3938ff2 https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-mingw.tar.gz
get SDL2_ttf-devel-2.24.0-mingw.tar.gz 3a09e0a967ad53eca3ff2701de4d0df3369c0368739a1088a78d9d74908ef2c3 https://github.com/libsdl-org/SDL_ttf/releases/download/release-2.24.0/SDL2_ttf-devel-2.24.0-mingw.tar.gz
get zlib-1.3.1.tar.gz 9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23 https://www.zlib.net/fossils/zlib-1.3.1.tar.gz
get v1.6.54.tar.gz ba7efce137409079989df4667706c339bebfbb10e9f413474718012a13c8cd4c https://github.com/pnggroup/libpng/archive/refs/tags/v1.6.54.tar.gz
get python.zip 4acbed6dd1c744b0376e3b1cf57ce906f9dc9e95e68824584c8099a63025a3c3 https://www.python.org/ftp/python/3.12.10/python-3.12.10-embed-amd64.zip
for archive in SDL2-devel-2.32.10-mingw.tar.gz SDL2_ttf-devel-2.24.0-mingw.tar.gz zlib-1.3.1.tar.gz v1.6.54.tar.gz; do tar xzf "$archive"; done
python3 -m pip download --only-binary=:all: --no-deps --platform win_amd64 -d wheels -r "$root/packaging/requirements.txt"
sha256sum -c "$root/packaging/windows.sha256"
sdk="$PWD/win"
mkdir -p "$sdk"
for folder in SDL2-2.32.10 SDL2_ttf-2.24.0; do cp -r "$folder/i686-w64-mingw32/." "$sdk/"; done
export CC=i686-w64-mingw32-gcc-posix
(
    cd zlib-1.3.1
    make -j4 -f win32/Makefile.gcc PREFIX=i686-w64-mingw32- CC="$CC" libz.a
    cp libz.a "$sdk/lib/"
    cp zlib.h zconf.h "$sdk/include/"
)
(
    cd libpng-1.6.54
    CPPFLAGS="-I$sdk/include" LDFLAGS="-L$sdk/lib" ./configure --host=i686-w64-mingw32 --prefix="$sdk" --disable-shared --disable-tools --disable-tests
    make -j4 install CPPFLAGS="-I$sdk/include"
)
