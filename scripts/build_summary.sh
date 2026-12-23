#!/bin/sh
# Keep full PlatformIO output locally and print a short result for review.
set -u
# Disable optional PlatformIO telemetry for local builds.
export PLATFORMIO_SETTING_ENABLE_TELEMETRY=no
cd "$(dirname "$0")/.." || exit 1
mkdir -p .pio || exit 1
log=.pio/build-summary.log
if pio run -e leotro-c3 >"$log" 2>&1; then
    printf 'LEOTRO C3: Build erfolgreich\n'
    grep -E '^RAM:|^Flash:|^=+ \[SUCCESS\]' "$log" | tail -n 3
    printf 'Firmware: .pio/build/leotro-c3/firmware.bin\n'
else
    status=$?
    printf 'LEOTRO C3: Build fehlgeschlagen (Exit %s)\n' "$status"
    grep -Ei 'error:|fatal error|undefined reference|\*\*\*|failed' "$log" | tail -n 25
    tail -n 15 "$log"
    printf 'Vollständiges Log: %s\n' "$log"
    exit "$status"
fi
