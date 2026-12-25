#!/bin/sh
# Run from a terminal only after identifying the PCB, port and backup.
set -eu
cd "$(dirname "$0")/.."
case "${1:-}" in diagnostic|demo|remote) mode=$1;; *) echo 'Use diagnostic, demo or remote followed by the confirmed port'; exit 2;; esac
port=${2:?Supply the confirmed serial port}
test -c "$port" || { echo "Serial device unavailable"; exit 2; }
(cd dist && shasum -a 256 -c SHA256SUMS)
printf 'Confirm the ES3C28P N16R8, backup and port by typing "ES3C28P %s %s" to overwrite flash: ' "$mode" "$port"
read -r answer
test "$answer" = "ES3C28P $mode $port" || exit 2
cd "dist/$mode"
set --
while read -r offset file; do
    test -s "$file"
    set -- "$@" "$offset" "$file"
done < flash_args
test "$#" -eq 8
exec ../../.pioenv/bin/python "$HOME/.platformio/packages/tool-esptoolpy/esptool.py" --chip esp32s3 --port "$port" --baud 460800 write_flash "$@"
