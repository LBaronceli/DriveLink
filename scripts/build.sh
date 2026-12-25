#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export JAVA_HOME="${JAVA_HOME:-/Applications/Android Studio.app/Contents/jbr/Contents/Home}"
export ANDROID_HOME="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
scripts/android.sh assembleDebug testDebugUnitTest lintDebug
mkdir -p dist firmware/.pio
c++ -std=c++17 -Ifirmware/include firmware/test/wire.cpp -o firmware/.pio/wire-test
firmware/.pio/wire-test < protocol/vectors.txt
c++ -std=c++17 -Ifirmware/include firmware/test/calendar.cpp -o firmware/.pio/calendar-test
firmware/.pio/calendar-test
c++ -std=c++17 -Ifirmware/include firmware/test/phones.cpp -o firmware/.pio/phones-test
firmware/.pio/phones-test
c++ -std=c++17 -Ifirmware/include firmware/test/artwork.cpp -o firmware/.pio/artwork-test
firmware/.pio/artwork-test
c++ -std=c++17 -Ifirmware/include firmware/test/orientation.cpp -o firmware/.pio/orientation-test
firmware/.pio/orientation-test
c++ -std=c++17 -Ifirmware/test/fakes -Ifirmware/include firmware/test/clock.cpp -o firmware/.pio/clock-test
firmware/.pio/clock-test
.pioenv/bin/pio run -d firmware -e remote -e diagnostic -e demo
cp android/app/build/outputs/apk/debug/app-debug.apk dist/DriveLink-0.5.5-debug.apk
"$ANDROID_HOME/build-tools/36.0.0/apksigner" verify --verbose dist/DriveLink-0.5.5-debug.apk
for mode in remote diagnostic demo; do
    test -s "dist/$mode/flash_args"
    test -s "dist/$mode/boot_app0.bin"
    for part in bootloader partitions firmware; do
        cmp "dist/$mode/$part.bin" "firmware/.pio/build/$mode/$part.bin" || exit 1
    done
done
cd dist
shasum -a 256 DriveLink-0.5.5-debug.apk */*.bin */flash_args > SHA256SUMS
