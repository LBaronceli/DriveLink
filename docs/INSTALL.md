# Installation and recovery

Start with the [macOS build](../README.md#build-on-macos). For a first installation, follow [Phone first](#phone-first) and [Screen](#screen), then pair the devices.

## Updating from previous builds

Install DriveLink-0.5.5-debug.apk over the prior app. Keep the existing pairing. Confirm the heading says DriveLink 0.5.5, then tap Reconnect. If pairing for the first time, swipe left from the offline clock and tap Pair new phone. The new APK is required for BLE time, phone battery, navigation and the revised artwork transfer.

* Enable **Show Google Maps directions** and start turn-by-turn guidance in Google Maps. Only navigation-category title and text from the Google Maps package are eligible. Directions may contain street names. If Maps supplies no usable notification, the screen has no directions. This is a text view without a map.
* Keep **Send embedded and local artwork** enabled. For additional coverage, enable **Try matching media notification artwork**. Only icons matching the active package, session token and title qualify. Network image URLs are ignored.
* Check the Cover line and thumbnail in the phone app. Tap Reload cover after enabling the optional media artwork setting. A thumbnail shows the actual pixels prepared for the display. Received by screen means the ESP32 accepted and verified the bytes. No readable image means the source supplied no usable cover. Transfer failed means the screen did not confirm the transfer after one retry. With Demo player enabled, a synthetic disc image tests transport independently of a music provider. Turn Demo off afterwards.

## Missing pairing code prompt

If both sides remember the phone, use Reconnect. For a new code, unpair DriveLink in Android Bluetooth settings and remove only that phone on the display using Devices → Forget → Confirm. Tap Pair new phone on the display, then scan and tap Pair DriveLink within 60 seconds. Automatic retries and Reconnect never initiate pairing.

If the screen was running older firmware when you forgot the second phone, restart once with firmware 0.5.7 to clean up any leftover bond. Leave the working phone paired. If it keeps trying to connect, temporarily switch off its Bluetooth while pairing the second phone. Re-enable Bluetooth after pairing.

## Adaptive artwork

Use 0.5 on both devices. The phone preview reports the transferred dimensions. Try square album art (112 × 112), landscape video thumbnails (144 × 81 at 16:9) and portrait covers (63 × 112 at 9:16). The app keeps the original proportions and trims only matching near-black or transparent bands with a distinct boundary. Some images have intentional or irregular borders that may remain. A phone running 0.4 or earlier still sends a cropped square. The updated display enlarges those older 96 × 96 covers. A new phone connected to older firmware fits the image inside the old 96 × 96 canvas.

## Sharing one screen

1. Give each driver just the signed APK. After installation, set **Phone name** in DriveLink to a unique nickname. Its model is used by default. The screen saves up to 24 printable ASCII characters at the next connection. Other people using the screen can see this label. Older apps show a numbered phone label until upgraded.
2. Swipe left from the offline clock, or open **Settings → Devices**. Tap **Pair new phone**. This disconnects the active remote and reserves 60 seconds for a new driver. Scan in DriveLink on the new phone and enter the code shown on the screen. A full list requires an explicit removal first.
3. The check mark identifies the active phone. Tap a different saved phone to switch. Keep **Stay available for phone switching** on in both apps and start each service once using Reconnect. Android alternates background connection requests with direct attempts while waiting. If it is stopped, tap **Reconnect** on that phone. The screen waits up to 90 seconds. Cancel or leave Devices to end the reservation. Switching changes the remote target only. Audio routing and playback on the previous phone are unchanged.
4. Tap **Next** to see the fourth and fifth saved phones. To remove one, tap its **Forget** button and **Confirm** within six seconds. Also forget DriveLink in that phone's Bluetooth settings before pairing it again. A red **Re-pair phone** row indicates a Bluetooth bond without a trusted DriveLink session. On the affected phone tap Forget in DriveLink, then unpair DriveLink in Android if listed. Tap the red row then Confirm on the display and scan from the phone within 60 seconds. This clears only the selected stale entry and requests a fresh passkey.
5. On startup the last successfully connected phone has 12 seconds of priority. After that any saved phone may connect. A saved entry does not indicate that the phone is nearby.

## Phone first

The APK works without a screen for media diagnostics. With USB debugging enabled and the intended phone authorized, run from the repository root

```sh
ADB="$HOME/Library/Android/sdk/platform-tools/adb"
"$ADB" devices
"$ADB" -s PHONE_SERIAL install -r dist/DriveLink-0.5.5-debug.apk
```

Replace PHONE_SERIAL with the correct listed serial. Alternatively transfer the APK to the phone and open it with a trusted file manager. Verify the package with the supplied checksums before installation. Android 8 or newer is required.

1. Open DriveLink. Allow Bluetooth and service notifications. On Android 11 or earlier allow location for BLE discovery and turn location on.
2. Open notification access and enable DriveLink. This OS privilege is broad. DriveLink uses it for active media sessions and the two optional features above. It does not mirror general notifications. On Android 13+ follow [Android restricted settings guidance](https://support.google.com/android/answer/12623953) only if you trust the build.
3. Start YouTube Music or YouTube yourself. Check the label, title, playback and actions. Test supported buttons while parked. Use Choose player to pin a package or return to Automatic. A pinned app that closes leaves controls unavailable. Demo player uses simulated playback. Switch demo off before testing real media.
4. Use the screen steps below, then tap Pair new phone on the display. Within 60 seconds scan from DriveLink, select the intended screen and enter its six digits on Android. Cancel if the passkey flow is missing or unexpected. Reconnect after a failed connection if already paired. The app saves the address after a successful handshake.
5. The foreground notification has Stop. Reconnect manually after stopping, rebooting or vendor background restrictions. Forget in DriveLink removes its saved address. Also unpair in Android Bluetooth settings and use Devices → Forget → Confirm on the screen. Repeat this on both sides for stale bonds.

The Android design follows [background BLE guidance](https://developer.android.com/develop/connectivity/bluetooth/ble/background) and uses a [connected device service](https://developer.android.com/develop/background-work/services/fgs/service-types). No unattended start is assumed.

## Screen

**Before flashing, confirm the exact PCB marking or photo, revision, USB port and permission to overwrite.** See [board checks](BOARD.md). Use a data USB-C cable. Compare the port list before and after connecting. Use the local Python environment prepared by the README build.

```sh
.pioenv/bin/pio device list
PORT=/dev/cu.usbmodem_REPLACE
ESP="$HOME/.platformio/packages/tool-esptoolpy/esptool.py"
.pioenv/bin/python "$ESP" --chip esp32s3 --port "$PORT" flash_id
```

Stop unless the physical board and 16 MB flash match. Check for secure boot and flash encryption with esptool get_security_info. Stop if protections or ownership are unclear. Where permitted, keep a private backup with a unique filename before the first write.

```sh
backup="factory-$(date +%Y%m%d-%H%M%S).backup.bin"
.pioenv/bin/python "$ESP" --chip esp32s3 --port "$PORT" read_flash 0 0x1000000 "$backup"
wc -c "$backup"
shasum -a 256 "$backup"
```

Expect 16777216 bytes. Store the backup securely outside the project. If reading fails, resolve that before continuing. Each command below is a separate overwrite. Run one at a time and recheck the port after each reset.

```sh
scripts/flash.sh diagnostic "$PORT"
```

Verify the portrait greeting, landscape red/green/blue/white bars, brightness ramp, flash and PSRAM indications. Tap each corner. Coordinates should run from approximately (0,0) at top left to (319,239) at bottom right. Stop if mirrored, colors are wrong or memory is missing. The optional standalone demo exercises simulated playback, volume, seek and brightness without pairing.

```sh
scripts/flash.sh demo "$PORT"
```

For the full BLE remote use

```sh
scripts/flash.sh remote "$PORT"
```

Each dist subdirectory has its own generated flash_args file. The helper reads all four images and checks checksums. Never mix environments or flash firmware.bin alone at zero. For recovery hold BOOT, tap RESET, then release BOOT and recheck the port. Retry with a direct cable and a lower baud rate if needed. After confirming the same unprotected board and port, an intact full backup can be restored with esptool write_flash at address 0. Avoid erasing flash as a troubleshooting shortcut.

If scanning fails, check Bluetooth, location on older phones, the pairing countdown and old bonds. If media is blank, check notification access, Automatic selection and the player itself. [YouTube background playback](https://support.google.com/youtube/answer/7437614) remains subject to the app’s own rules. Missing covers and unknown stream durations are expected on some sessions.

## Clock recovery

If the screen reports RTC stopped, the chip recorded an interruption. Connect the phone to restore local time. If the warning recurs after power loss, check the DS3231 backup battery and holder. For a missing RTC check SDA 16 and SCL 15.

With the confirmed USB serial port in PORT, read the clock using `.pioenv/bin/python scripts/rtc.py "$PORT"`. To initialize an unset or stopped clock with the computer’s local time, confirm the computer time zone and append `--set-if-unset`. The firmware refuses USB initialization when it already has valid time.
