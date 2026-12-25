# DriveLink 1
UUID suffix -7e4b-4c3d-a909-24f275bb1100 with 6f0a0001 service, 6f0a0002 central writes (response required), 6f0a0003 peripheral indications (subscribe first). Authenticated SC bond required. Phone sends HELLO first. No media before both HELLOs. Abort incompatible connections.

Every ATT value starts with little endian u8 version=1, u8 type, u16 message id, u16 offset, u32 total body length. Follow with 1..min(MTU-3,512)-10 bytes. One contiguous message per direction. Drop malformed sequences, reset on disconnect or 10s idle. IDs wrap modulo 65536. UTF-8 JSON objects except 6. Ignore extra keys. Required fields below, ? means nullable. Strings <=512 UTF-8 bytes. Integer identifiers positive through 2147483647, restart connection before exhaustion. Session and track identifiers are opaque strings. State sequence is informational, reliable delivery order wins.

|Type|Max bytes|Fields|
|---|---:|---|
|1 HELLO|1024|version 1, build string, capabilities string array, max_image 0, 18432 or 32256, optional device_name on Android|
|2 STATE|4096|session_id, track_id, source, label, title?, artist?, album?, playback PLAYING/PAUSED/BUFFERING/STOPPED, position_ms?, duration_ms?, speed number, actions string array, is_live boolean?, volume?, max_volume?, art_id?, state_seq integer|
|3 COMMAND|1024|command_id increasing integer, session_id, track_id, operation PLAY/PAUSE/NEXT/PREVIOUS/SEEK_MS/SEEK_REL_MS/VOL_UP/VOL_DOWN/SET_VOLUME, value integer required for seeks and SET_VOLUME|
|4 RESULT|1024|command_id, status accepted/unsupported/no_session/rejected/error|
|5 ART_BEGIN|1024|transfer_id, art_id string, track_id, format RGB565LE, width 1..144, height 1..112, size width × height × 2, crc32 unsigned IEEE|
|6 ART_CHUNK|1024|u32 transfer_id, u32 offset, 1..1016 raw bytes|
|7 ART_END|1024|transfer_id|
|8 ART_RESULT|1024|transfer_id, success boolean, reason string|
|9 SYNC_REQUEST|1024|empty object|

Phone sends 2,4,5,6,7. Screen sends 3,8,9. Empty session and track strings mean idle. Times are nonnegative milliseconds with positive known durations. Absolute seek within duration, relative ±10000 clamped, volume 0..max. Accepted means dispatched only. Never replay commands. Resync after timeout. State changing track or art cancels transfer. New BEGIN supersedes incomplete transfer. Commit only on matching END and CRC. The phone may retry a failed cover once using a fresh transfer ID.

## Optional STATE additions in 0.2

local_epoch_s is Unix seconds plus the phone’s current UTC offset in seconds. Interpret as wall time without applying another timezone conversion. battery_pct is 0 through 100 or null. nav_enabled is boolean. nav_title and nav_detail are nullable UTF-8 strings limited to 128 bytes each. Absence clears the previous navigation data. Directions are opt-in and limited to Google Maps navigation notifications. Track, session and artwork IDs are limited to 64 bytes.

## Phone selection in 0.4

The optional device_name is 1–24 printable ASCII characters sent only in the authenticated HELLO. It is a display label. Saved Bluetooth identities and their bonds determine eligibility. Only one client is active. A disconnect clears session data, pending commands and fragments before the next client can start a fresh handshake.

## Adaptive art in 0.5

Only send variable sizes when the display HELLO advertises art_fit and max_image at least 32256. Otherwise send a 96 × 96 canvas when supported. Pixels are row-major RGB565LE without padding. Validate the declared dimensions and exact byte count before accepting chunks. Keep the previous image geometry until the new transfer completes and its CRC passes.
