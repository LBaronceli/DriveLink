# DriveLink

**A touchscreen music remote for Android and the ESP32-S3.** See what's playing, skip tracks and adjust volume on a small dashboard display. Your phone keeps playing through the car stereo, headphones or whichever output you already use.

[Installation](docs/INSTALL.md) · [Board and pinout](docs/BOARD.md) · [BLE protocol](protocol/PROTOCOL.md) · [Test results](docs/TEST_PLAN.md) · [Changelog](docs/CHANGELOG.md)

```mermaid
flowchart LR
    Screen["2.8″ touchscreen<br/>ESP32-S3"] <-->|"BLE · controls, track info and artwork"| Phone["Android phone<br/>DriveLink + music player"]
    Phone -->|"Audio"| Stereo["Car stereo"]
    RTC["Optional DS3231 clock"] <-->|"I²C"| Screen
```

## What you can do

| Screen | Features |
| --- | --- |
| Music | Album artwork, scrolling track details, play/pause, skip, tap to seek and a draggable volume slider |
| Dashboard | Date, time, phone battery and connection status. An optional battery-backed clock keeps time offline. |
| Navigation | Opt-in text directions from Google Maps notifications. No live map. |
| Settings | Brightness, night mode, 12/24-hour time, startup page and a saved 180° display flip |
| Devices | Pair up to five phones and select one active phone at a time |

Swipe horizontally to change pages. When disconnected, swipe from the clock to **Devices** and tap the gear for settings.

**Development build** · Firmware 0.5.7 · Android 0.5.5

The display has been tested with a real phone, including reconnecting and receiving artwork. Switching between phones and re-pairing after removal still need more [hardware testing](docs/TEST_PLAN.md). Playback controls and artwork depend on what the Android media player shares.

## Hardware

- A 2.8-inch LCDWiki ES3C28P-compatible ESP32-S3 capacitive touchscreen with a 240 × 320 ILI9341V panel, FT6336G touch, 16 MB flash and 8 MB PSRAM. DriveLink uses it in landscape.
- An Android 8.0 or newer phone with Bluetooth Low Energy and a compatible media player.
- A USB-C data cable for programming the screen.
- Optional DS3231 RTC on GPIO 16 (SDA) and GPIO 15 (SCL). See the [pinout and board checks](docs/BOARD.md) before connecting hardware.

## Build on macOS

This repository contains source code. The build generates the debug APK and firmware locally. Install Python 3.11, Xcode Command Line Tools and Android Studio with SDK platform 37 and build tools 36.0.0. The scripts use Android Studio's bundled JDK and the default macOS SDK path. Set `JAVA_HOME` and `ANDROID_HOME` if yours differ.

```sh
git clone https://github.com/LBaronceli/DriveLink.git
cd DriveLink
python3.11 -m venv .pioenv
.pioenv/bin/python -m pip install platformio==6.1.18
scripts/build.sh
```

The first build downloads dependencies. The script runs Android unit tests, lint, C++ tests and all three PlatformIO builds. It verifies the APK signature and writes checksums to `dist/SHA256SUMS`.

| Output | Purpose |
| --- | --- |
| `dist/DriveLink-0.5.5-debug.apk` | Android companion app for local testing |
| `dist/diagnostic/` | Display, brightness and touch checks |
| `dist/demo/` | Standalone player with simulated playback |
| `dist/remote/` | Full Bluetooth remote |

Keep the Android signing key private. An in-place update requires the same signing key. If you removed `dist/` but kept the PlatformIO cache, run `.pioenv/bin/pio run -d firmware -t clean` before rebuilding.

## First connection

1. Follow the [installation guide](docs/INSTALL.md) to install the APK and verify the board before flashing. Flashing replaces the existing firmware. Set up and test while parked.
2. Open DriveLink on the phone. Grant Bluetooth and notification access, then start playback in your music app.
3. On the screen, open **Devices → Pair new phone**. In the Android app, tap **Scan for DriveLink**, select the display and enter the six-digit code within 60 seconds.
4. If playback details are missing, try **Choose player** in the app. **Demo player** lets you test the display without a music service.

For a shared car, give each phone a distinct nickname. See [switching and removing phones](docs/INSTALL.md#sharing-one-screen) and [pairing recovery](docs/INSTALL.md#missing-pairing-code-prompt).

## Privacy

DriveLink has no Internet permission and needs no account or Wi-Fi. The phone and display communicate over authenticated Bluetooth LE. The phone sends media details, local time and battery level. Artwork and Google Maps directions can be switched off.

Android notification access is a broad permission. DriveLink uses it to find media sessions and optionally read matching media artwork and Google Maps navigation text. General notifications are not mirrored. Anyone with physical access to the display can see saved phone names and manage pairings.

## Source guide

- [Android](android/app/src/main/java/local/drivelink) contains the Kotlin UI, media session integration and Bluetooth service.
- [Firmware](firmware) uses Arduino, LVGL, TFT_eSPI and NimBLE. [PlatformIO configuration](firmware/platformio.ini) pins the dependencies. [The build patch](firmware/secure.py) prevents automatic replacement of saved bonds.
- [Protocol](protocol/PROTOCOL.md) documents packet framing, media commands, image transfer and compatibility. Android and firmware tests share [wire-format fixtures](protocol/vectors.txt).

When reporting a pairing issue, include both software versions and the step that failed. Remove passkeys, device addresses, phone names and personal navigation details from logs or screenshots.
