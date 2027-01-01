#!/bin/sh
# Builds both programs and refreshes release/. Needs PSPDEV set (https://github.com/pspdev/pspdev).
set -e
cd "$(dirname "$0")"
make -C plugin clean; make -C plugin
make -C app clean; make -C app
cp plugin/pocketclock.prx release/seplugins/
cp app/EBOOT.PBP release/PSP/GAME/PocketClockSettings/
