Import("env")
from pathlib import Path
import shutil
def package(source, target, env):
    folder = Path(env.subst("$PROJECT_DIR")).parent/"dist"/env["PIOENV"]
    folder.mkdir(parents=True, exist_ok=True)
    files = list(env["FLASH_EXTRA_IMAGES"]) + [(env["ESP32_APP_OFFSET"], str(target[0]))]
    lines = []
    for address, path in files:
        src = Path(env.subst(str(path)))
        shutil.copyfile(src, folder/src.name)
        lines.append(f"{address} {src.name}")
    (folder/"flash_args").write_text("\n".join(lines)+"\n")
env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", package)
