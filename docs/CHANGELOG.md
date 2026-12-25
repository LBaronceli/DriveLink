# Firmware 0.5.7

Wait for the Bluetooth stack to store a new phone's permanent identity before saving its DriveLink entry. On boot, remove leftover bonds absent from a successfully loaded DriveLink list. Keep listed phones and the existing passkey requirement. Android remains at 0.5.5.

# Firmware 0.5.6 and Android 0.5.5

An untrusted Bluetooth record now has an explicit re-pair action with confirmation. Device switching keeps the selection through the first valid player state. Standby alternates background and direct Bluetooth requests with retry delays capped at eight seconds. The phone keeps the 0.5.0 wire profile. All builds and simulated handoff tests passed. Physical re-pair and two-way switching are pending.

# Firmware 0.5.4

Forget pauses advertising while removing the selected Bluetooth bond and verifies removal before dropping the saved entry. USB status includes bond count, pairing window, advertising, connection attempts and latest authentication stage. Android stays at 0.5.3.

# Android 0.5.3

An explicit scan selection can pair again after Android loses its bond even when the app remembers the address. Existing Android bonds show reconnect and unpair options. Three pairing policy tests passed. Physical pairing prompt verification is pending. Firmware stays at 0.5.2.

# 0.5.2 firmware

Read the DS3231 at startup and on phone disconnect, ensure battery mode is enabled, verify calendar writes and retry failed syncs. Offline status now distinguishes stopped, absent and unset clocks. Android remains at 0.5.0.

# 0.5.1 firmware

Settings now includes Flip 180°. Display and touch rotate together. The board saves the orientation locally and restores it on startup. Android stays at 0.5.0.

# 0.5.0

Artwork fits its original proportions up to 144 × 112. The phone detects symmetric blank bands, sends tightly packed RGB565 rows, and previews the transfer size. The player moves track text and transport controls as the cover width changes. Legacy 96 × 96 transfers remain compatible.

# 0.4.0

Five remembered phones, a single active remote, a paged Devices list, time-limited switching and pairing, individual removal and editable nicknames. A matching authorized legacy bond is imported at first boot. The app's HELLO remains compatible with previous screens.

# 0.3.0

Music now has a draggable volume slider and step buttons. The separate volume page was removed. Song, artist and album scroll on overflow. Bluetooth and battery align to the clock. Transport symbols are drawn at the circle centre. The phone previews cover bytes, matches current queue artwork, retries late images, and allows manual reload. The sender schedules artwork between state updates. USB status includes protocol build family and redacted transfer diagnostics.

# 0.2.0 · 2026-12-24

Swipe pages, clock header, phone time and battery, DS3231 fallback, saved interface settings and optional Google Maps guidance. Replaced the bitmap generation ID transfer key with track-based lifetime and byte comparison. Added local artwork, optional media notification icon, cover diagnostics and one bounded retry.

# 0.1.0 · 2026-12-24

Initial personal-test build with Kotlin media diagnostics, BLE protocol v1, foreground reconnect, embedded artwork, and three ESP32-S3 builds. Hardware acceptance is pending.
