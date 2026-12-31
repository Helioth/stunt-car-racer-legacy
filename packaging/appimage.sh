#!/bin/sh
# Makes the AppImage of what has been built:  packaging/appimage.sh BUILD_FOLDER
# It needs the tools which .github/workflows/build.yml installs
set -e
cd "$(dirname "$0")/.."
BUILD=$1
VERSION=$(sed -n 's/^project(.*VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
SDL=SDL2-2.32.10		# the same as in the package for Windows
TOOLS=$BUILD/tools
FOLDER=$BUILD/AppDir
mkdir -p "$TOOLS"

fetch()
{
	[ -f "$TOOLS/$2" ] || curl -sSfL -o "$TOOLS/$2" "$1/$2"
	echo "$3  $TOOLS/$2" | sha256sum -c -
	chmod +x "$TOOLS/$2"
}
fetch https://github.com/libsdl-org/SDL/releases/download/release-${SDL#SDL2-} $SDL.tar.gz 5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165
fetch https://github.com/linuxdeploy/linuxdeploy/releases/download/1-alpha-20251107-1 linuxdeploy-x86_64.AppImage c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d
fetch https://github.com/AppImage/appimagetool/releases/download/1.9.1 appimagetool-x86_64.AppImage ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0
# what starts the package; without it, appimagetool would fetch the version of the day
fetch https://github.com/AppImage/type2-runtime/releases/download/20251108 runtime-x86_64 2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d

# The SDL of a distribution wants all its libraries for windows and for sound to be there.
# This one looks for them when the game starts, and does with those it finds
tar -xzf "$TOOLS/$SDL.tar.gz" -C "$TOOLS"
cmake -S "$TOOLS/$SDL" -B "$TOOLS/sdl" -DCMAKE_BUILD_TYPE=Release -DSDL_STATIC=OFF -DSDL_TEST=OFF > "$TOOLS/sdl.log"
for part in VIDEO_DRIVER_X11 VIDEO_DRIVER_WAYLAND AUDIO_DRIVER_PULSEAUDIO AUDIO_DRIVER_PIPEWIRE AUDIO_DRIVER_ALSA; do
	grep -rq "define SDL_${part}_DYNAMIC" "$TOOLS/sdl" --include=SDL_config.h || { echo "SDL is built without $part"; exit 1; }
done
cmake --build "$TOOLS/sdl" -j"$(nproc)" >> "$TOOLS/sdl.log"
LD_LIBRARY_PATH=$(readlink -f "$TOOLS/sdl")
export LD_LIBRARY_PATH

export APPIMAGE_EXTRACT_AND_RUN=1 ARCH=x86_64 NO_STRIP=1
rm -rf "$FOLDER"
mkdir -p "$FOLDER/usr/bin" "$FOLDER/usr/share/doc/stuntcarracer"
cp "$BUILD/stuntcarracer" "$FOLDER/usr/bin/"
cp -r data "$FOLDER/usr/bin/"
cp README.md LICENSE "$FOLDER/usr/share/doc/stuntcarracer/"
cp "$TOOLS/$SDL/LICENSE.txt" "$FOLDER/usr/share/doc/stuntcarracer/LICENSE-SDL.txt"
"$TOOLS/linuxdeploy-x86_64.AppImage" --appdir "$FOLDER" --executable "$FOLDER/usr/bin/stuntcarracer" \
	--desktop-file stuntcarracer.desktop --icon-file data/stuntcarracer.svg
"$TOOLS/appimagetool-x86_64.AppImage" --no-appstream --runtime-file "$TOOLS/runtime-x86_64" "$FOLDER" "StuntCarRacerLegacy-$VERSION-linux-x86_64.AppImage"
