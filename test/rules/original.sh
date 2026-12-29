#!/bin/sh
# original.sh LOG: one run of the original in MAME's 48K Spectrum. run.py sets the
# variables of original.lua. PINESY is the emulator, SCOOBY_ROMS the folder with
# MAME's ROM set "spectrum".
: "${PINESY:?the emulator: MAME, or Pinesy}"
: "${SCOOBY_ROMS:?the folder that has the spectrum ROM set of MAME}"
here=$(cd "$(dirname "$0")" && pwd)
w=$1.dir; mkdir -p "$w"
case $(basename "$PINESY") in [Pp]inesy*) dash=-- ;; *) dash= ;; esac
SD_LOG=$1 SDL_VIDEODRIVER=dummy timeout -k 5 "${SD_TIME:-60}" "$PINESY" $dash spectrum -rompath "$SCOOBY_ROMS" \
 -video none -sound none -nothrottle -skip_gameinfo -noplugins -autoboot_script "$here/original.lua" -autoboot_delay 0 \
 -cfg_directory "$w" -nvram_directory "$w" -snapshot_directory "$w" > "$1.out" 2>&1
rm -r "$w"
