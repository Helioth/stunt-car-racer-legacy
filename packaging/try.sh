#!/bin/sh
# Does the package start?  It must load everything, open its window and draw:  packaging/try.sh PACKAGE
set -e
APPIMAGE_EXTRACT_AND_RUN=1 SDL_AUDIODRIVER=dummy timeout 60 "$1" --check
