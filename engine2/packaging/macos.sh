#!/bin/bash
# Universal 2 playtest. Run from a macOS user account with Xcode,
# Python 3, Pillow, CMake, glslangValidator and spirv-cross. No software is installed system-wide.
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
detach_image() {
    # Finder and the app can briefly hold references after the smoke test exits.
    for delay in 1 2 3 4; do
        if hdiutil detach -quiet "$mount"; then
            mounted=0
            return 0
        fi
        sleep "$delay"
    done
    hdiutil detach "$mount" || return 1
    mounted=0
}
cleanup() {
    if (( mounted )); then detach_image || return 1; fi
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
    ditto "$mount/$lib.xcframework/macos-arm64_x86_64/$lib.framework" "$frameworks/$lib.framework"
    hdiutil detach -quiet "$mount"
    mounted=0
    codesign --verify --strict "$frameworks/$lib.framework"
    lipo "$frameworks/$lib.framework/$lib" -verify_arch arm64 x86_64
}
fetch SDL SDL3 3.4.22 9f5e89a9280b25ed82fc74f647d56fc75e5aac10da3e79851db43c9725365231
fetch SDL_ttf SDL3_ttf 3.2.2 2c7035eba9e63df137dbe95d2672f4c52e68d76bf6dd7c47a325f29bb6ba3cf7

# Keep the framework path stable for incremental builds and subsequent CTest runs.
deps="$work/Frameworks"
mkdir -p "$deps"
ditto "$frameworks" "$deps"
# Set both headers together to cross-compile shaders on another build host.
network="${TIDELINE_NETWORK_BINARY:-}"
if [ -z "$network" ]; then
    for arch in arm64 amd64; do
        (cd "$root/online" && CGO_ENABLED=0 GOOS=darwin GOARCH=$arch go build -trimpath -ldflags="-s -w" -o "$stage/net-$arch" ./cmd/network)
    done
    network="$work/tideline-network"
    lipo -create "$stage/net-arm64" "$stage/net-amd64" -output "$network"
fi
cmake -S "$root" -B "$work/build" -DTIDELINE_NETWORK_BINARY="$network" -DCMAKE_BUILD_TYPE=Release \
    -DTIDELINE_NATIVE_GPU=ON -DTIDELINE_FRAMEWORKS="$deps" \
    -DTIDELINE_GPU_TESTS=ON -DTIDELINE_SCENE_HEADER="${TIDELINE_SCENE_HEADER:-}" \
    -DTIDELINE_CHART_HEADER="${TIDELINE_CHART_HEADER:-}" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
    -DPython3_EXECUTABLE="$python" -DCMAKE_BUILD_RPATH="$deps" \
    -DCMAKE_INSTALL_RPATH="@executable_path/../Frameworks" -DBUILD_TESTING=ON -DBUILD_CLIENT=ON
cmake --build "$work/build" --config Release --parallel "${JOBS:-4}"
SDL_AUDIO_DRIVER=dummy TIDELINE_CI=1 ctest --test-dir "$work/build" -C Release -j 3 --output-on-failure

app="$stage/volume/Aurora Tideline.app"
bin="$app/Contents/MacOS"
res="$app/Contents/Resources"
mkdir -p "$bin" "$res"
cmake --install "$work/build" --config Release --prefix "$res" > "$work/install.log"
mv "$frameworks" "$app/Contents/Frameworks"
for exe in tideline tideline-server tide-balance tideline-network; do
    mv "$res/$exe" "$bin/$exe"
    lipo "$bin/$exe" -verify_arch arm64 x86_64
    if otool -L "$bin/$exe" | grep -E '^[[:space:]]+/' | grep -Ev '^[[:space:]]+/(System/Library|usr/lib)/'; then
        echo "Unexpected non-system library in $exe" >&2
        exit 1
    fi
    if [[ "$exe" != tideline ]]; then codesign --force --sign - "$bin/$exe"; fi
done
cp "$root"/{README,FIELD-CONTROLS,ADVANCED-WARFARE,MULTIPLAYER,ALPHA13-BALANCE,BETA4-BALANCE}.md "$root/Fleet-roster.csv" "$root/../Host-LICENSE" "$res/"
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
SDL_AUDIO_DRIVER=dummy TIDELINE_CI=1 TIDELINE_REQUIRE_GPU_MAP=1 "$installed/Contents/MacOS/tideline" --no-updates --size 960x640 --profile "$stage/test" --smoke
detach_image
mv "$stage/$file" "$out/$file"
(cd "$out" && shasum -a 256 "$file" > "$file.sha256")
echo "Ad-hoc playtest build ready at $out/$file"
