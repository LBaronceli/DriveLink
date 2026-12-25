# Test matrix · firmware 0.5.7 and Android 0.5.5

| Check | Result | Evidence or next procedure |
|---|---|---|
| Android debug build, lint and signing | Pass | assembleDebug, lintDebug with warnings, apksigner verified v2. Merged manifest has no INTERNET permission |
| JVM framing | Pass | JUnit tests including complete 18,432-byte cover reconstruction, shared MTU 23/185/247/517 vectors, malformed lengths, timeout and changed ID |
| C++ framing | Pass | Same 520-byte payload and wire bytes, round trips, expiry, bounds, CRC32 reference check |
| PlatformIO remote, diagnostic and demo | Pass, compile only | espressif32 6.10.0, Arduino 2.0.17, custom N16R8. TFT_eSPI warns that its SPI touch driver is disabled. Touch uses Wire |
| Emulator API 37, earlier 0.1 build | Pass | Installed, launched, checked onboarding and idle state via UI hierarchy. Updated APK, selected demo, observed PAUSED → PLAYING → PAUSED |
| DS3231 | Pass for read and date conversion | Valid clock status on connected board. Host test of every date from 2000 through 2099 and 12-hour decoding. USB verified offline RTC time after restart. Long-term battery retention still needs testing |
| Swipe UI and Maps | Untested | Check slider drags, five connected pages, scrolling, centered transport symbols, both directions, disabled controls, time in every header, night and start preferences, live route updates, opt-out and removal |
| Remote boot, memory and touch communication | Pass | Flash verified. USB status checks showed increasing uptime, 16 MB flash, about 8 MB PSRAM and touch status ok after FSPI correction |
| Display and touch alignment | Untested | Complete diagnostic procedure in INSTALL.md. Check NVS brightness retention and demo buttons |
| Real phone and restricted settings | Untested | Record OS, install and upgrade, grant and revoke permissions, lock/unlock, kill service, reboot, verify manual reconnect |
| Five-phone policy | Host pass | Tests cover preferred reconnect, one active phone, new pairing, manual selection, capacity, expiry, rollover, unrelated bonds and individual removal. Android label normalization also passed. |
| Multi-phone hardware | Partial | Firmware 0.5.7 removed one leftover bond and preserved the working phone. Pair two distinct phones, check both retries, switch while playing, confirm no stale commands, power cycle, remove the inactive phone and check active playback. Fill all five slots, reboot, reject a sixth without losing the others. |
| BLE privacy | Untested | Confirm physical passkey, 60 s expiry, authenticated SC, no legacy pairing, second phone denied, saved identity enforced, both sides forget, no titles in logs or ads |
| BLE recovery | Untested | Interrupt discovery, writes, indications and artwork. Exercise default and larger MTUs. Cycle Bluetooth, power and foreground stop. Confirm no stale data or duplicate commands |
| Media | Untested | Try YouTube Music, regular YouTube, Spotify, another player. Exercise simultaneous players, manual selection, paused/stopped, buffering, seek, live, ads, offline, missing fields, long and multilingual titles, unsupported controls and track changes |
| Artwork sizing | Host pass | All 16,128 permitted sizes checked for screen bounds and control spacing. Android tests cover square, landscape, portrait, black margins, odd-width packing and complete transfers at four MTUs. Real adaptive image appearance with Android 0.5 pending. |
| Artwork | Partial | The screen validated a 112 × 112 cover (25,088 bytes) after reconnecting. Check image appearance and the origin of the cover. Test bitmap and absent art, incorrect CRC, invalid lengths and cancellation. Require placeholder on failure and correct colors on success |
| Car integration | Untested | Parked, verify stereo stays selected and mobile data remains usable. No auto-play on connect. Test volume limits, mute and unsupported output types |
| Endurance | Untested | At least 20 power cycles and one hour playing. Record failures, heap, reconnect time and latency. Targets are p95 state ≤2 s, p95 dispatch ≤500 ms and reconnect ≤10 s in normal conditions |

## Landscape orientation

Open Settings offline via the Devices gear. Tap Flip 180° and check that the screen turns upside down. Rotate the unit to match. Test brightness, horizontal swipes and music controls. Power cycle and confirm the flipped clock and controls remain aligned. Flip again and power cycle to confirm the original orientation returns. USB status should report rot=180 and then rot=0.

## Repeat pairing

Leave another phone saved, then forget the test phone on the screen and unpair in Android. Check USB status with `.pioenv/bin/python scripts/rtc.py "$PORT"`. Both saved and bonds should decrease by one and stay down after a reboot. Open Pair new phone and verify pairing=1 and advertising while idle. Select the screen on the test phone, enter the fresh passkey and verify stage=authenticated, link=1 and a phone version. Repeat three times. Check that the other phone can still reconnect without a new passkey.

### Bluetooth identity after pairing

With one trusted phone, confirm saved=1, bonds=1 and trusted=1. Pair another phone and check all three counts reach 2. Restart and confirm both can reconnect without another code. Forget the second phone, confirm all counts return to 1, then repeat. Check cleaned after a boot with a previously orphaned record. Only a record absent from a successfully read DriveLink list is eligible for cleanup.
