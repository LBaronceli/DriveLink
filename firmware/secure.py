Import("env")
from pathlib import Path
# Pinned NimBLE 1.4.3 normally deletes the old bond on a repeat pairing request.
# Refuse that request until the user clears the bond locally.
path = Path(env.subst("$PROJECT_LIBDEPS_DIR/$PIOENV/NimBLE-Arduino/src/NimBLEServer.cpp"))
source = path.read_text()
old = "ble_store_util_delete_peer(&desc.peer_id_addr);"
new = "return BLE_GAP_REPEAT_PAIRING_IGNORE; /* DriveLink */"
if old in source:
    source = source.replace(old, new)
    path.write_text(source)
if new not in source:
    raise RuntimeError("Review NimBLE repeat pairing configuration")
