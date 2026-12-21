#!/bin/bash
# Universal 2 playtest. Run from a macOS user account with Xcode,
# Python 3, Pillow and CMake. No software is installed system-wide.
set -euo pipefail
[[ $(uname -s) == Darwin ]] || { echo "Run this builder on macOS." >&2; exit 1; }
root=$(cd "$(dirname "$0")/.." && pwd -P)
mkdir -p "${1:-$root/build-mac}" "${2:-$root/dist}"
work=$(cd "${1:-$root/build-mac}" && pwd -P)
out=$(cd "${2:-$root/dist}" && pwd -P)
file=Tideline-macOS-Universal.dmg
python=$(command -v python3)
"$python" -c 'import PIL'
unset SDKROOT
SDKROOT=$(xcrun --sdk macosx --show-sdk-path)
export SDKROOT
stage=$(mktemp -d "$work/package.XXXXXXXX")
mount="$stage/mount"
mounted=0
cleanup() {
    if (( mounted )); then hdiutil detach -quiet "$mount" || return 1; fi
    rm -rf "$stage"
}
trap cleanup EXIT
mkdir -p "$mount" "$work/downloads"
frameworks="$stage/frameworks"
mkdir "$frameworks"
fetch() {
    local repo=$1 lib=$2 version=$3 sha=$4
    local name="$lib-$version.dmg"
    local dmg="$work/downloads/$name"
    if [[ ! -f "$dmg" ]]; then
        curl -fsSL --retry 3 -o "$stage/$name" \
            "https://github.com/libsdl-org/$repo/releases/download/release-$version/$name"
        mv "$stage/$name" "$dmg"
    fi
    printf '%s  %s\n' "$sha" "$dmg" | shasum -a 256 --check
    hdiutil attach -quiet -readonly -nobrowse -mountpoint "$mount" "$dmg"
    mounted=1
    ditto "$mount/$lib.framework" "$frameworks/$lib.framework"
    hdiutil detach -quiet "$mount"
    mounted=0
    codesign --verify --strict "$frameworks/$lib.framework"
    lipo "$frameworks/$lib.framework/$lib" -verify_arch arm64 x86_64
}
fetch SDL SDL2 2.32.10 4a7ac31640d70214e848f994be8a12849c0f97918a7e6c2e27a40036166d1a7f
fetch SDL_ttf SDL2_ttf 2.24.0 677404e23a1a5f6efcbe64697471c5161283e4af5a6403dcb92235d7d83805cd

# Keep the framework path stable for incremental builds and subsequent CTest runs.
deps="$work/Frameworks"
mkdir -p "$deps"
ditto "$frameworks" "$deps"
opts=()
if [[ -n "${TIDELINE_SDL3_ROOT:-}" ]]; then
    opts+=("-DTIDELINE_SDL3_GPU=ON" "-DCMAKE_PREFIX_PATH=$TIDELINE_SDL3_ROOT")
    opts+=("-DTIDELINE_CHART_HEADER=${TIDELINE_CHART_HEADER:-}")
else
    opts+=("-DTIDELINE_SDL3_GPU=OFF")
fi
cmake -S "$root" -B "$work/build" "${opts[@]}" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
    -DPython3_EXECUTABLE="$python" -DSDL_INCLUDE="$deps/SDL2.framework/Headers" \
    -DTTF_INCLUDE="$deps/SDL2_ttf.framework/Headers" -DSDL_LIBRARY="$deps/SDL2.framework" \
    -DTTF_LIBRARY="$deps/SDL2_ttf.framework" -DCMAKE_BUILD_RPATH="$deps" \
    -DCMAKE_INSTALL_RPATH="@executable_path/../Frameworks" -DBUILD_TESTING=ON -DBUILD_CLIENT=ON
cmake --build "$work/build" --config Release --parallel "${JOBS:-4}"
SDL_AUDIODRIVER=dummy ctest --test-dir "$work/build" -C Release -j 3 --output-on-failure

app="$stage/volume/Aurora Tideline.app"
bin="$app/Contents/MacOS"
res="$app/Contents/Resources"
mkdir -p "$bin" "$res"
cmake --install "$work/build" --config Release --prefix "$res" > "$work/install.log"
mv "$frameworks" "$app/Contents/Frameworks"
if [[ -f "$res/tide-chart.so" ]]; then
    module="$app/Contents/Frameworks/tide-chart.so"
    mv "$res/tide-chart.so" "$module"
    lipo "$module" -verify_arch arm64 x86_64
    codesign --force --sign - "$module"
fi
for exe in tideline tideline-server tide-balance; do
    mv "$res/$exe" "$bin/$exe"
    lipo "$bin/$exe" -verify_arch arm64 x86_64
    if otool -L "$bin/$exe" | grep -E '^[[:space:]]+/' | grep -Ev '^[[:space:]]+/(System/Library|usr/lib)/'; then
        echo "Unexpected non-system library in $exe" >&2
        exit 1
    fi
    if [[ "$exe" != tideline ]]; then codesign --force --sign - "$bin/$exe"; fi
done
cp "$root"/{README,FIELD-CONTROLS,ADVANCED-WARFARE,MULTIPLAYER,ALPHA13-BALANCE}.md "$root/Fleet-roster.csv" "$root/../Host-LICENSE" "$res/"
cp "$root/packaging/Info.plist" "$app/Contents/"
plutil -lint "$app/Contents/Info.plist"
icons="$stage/Tideline.iconset"
mkdir "$icons"
for n in 16 32 128 256 512; do
    for scale in 1 2; do
        suffix=''
        if (( scale == 2 )); then suffix='@2x'; fi
        pixels=$((n * scale))
        sips -s format png -z "$pixels" "$pixels" "$root/packaging/tideline.svg" \
            --out "$icons/icon_${n}x${n}$suffix.png" >/dev/null
    done
done
iconutil -c icns "$icons" -o "$res/Tideline.icns"
codesign --force --sign - "$app"
codesign --verify --deep --strict --all-architectures --verbose=2 "$app"
ln -s /Applications "$stage/volume/Applications"
hdiutil create -quiet -volname "Aurora Tideline" -srcfolder "$stage/volume" -fs HFS+ -format UDZO "$stage/$file"
hdiutil verify -quiet "$stage/$file"
hdiutil attach -quiet -readonly -nobrowse -mountpoint "$mount" "$stage/$file"
mounted=1
installed="$mount/Aurora Tideline.app"
codesign --verify --deep --strict --all-architectures "$installed"
# Check the actual read-only disk image, using the app's own resource lookup.
SDL_AUDIODRIVER=dummy "$installed/Contents/MacOS/tideline" --size 960x640 --profile "$stage/test" --smoke
hdiutil detach -quiet "$mount"
mounted=0
mv "$stage/$file" "$out/$file"
(cd "$out" && shasum -a 256 "$file" > "$file.sha256")
echo "Ad-hoc playtest build ready at $out/$file"
