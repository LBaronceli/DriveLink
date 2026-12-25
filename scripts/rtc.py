"""Read DriveLink clock status or initialize a stopped RTC using local computer time."""
import argparse
import calendar
import time
import serial

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("port")
parser.add_argument("--set-if-unset", action="store_true")
args = parser.parse_args()

def status(port):
    for _ in range(2):
        port.write(b"?")
        info = port.readline().decode().strip()
        clock = port.readline().decode()
        if clock.endswith("\n") and clock.startswith("Clock "):
            clock=clock.strip()
            break
        port.reset_input_buffer()
    else:
        raise SystemExit("Incomplete status response. Check the USB port and firmware version.")
    print(info, clock, sep="\n")
    if not info.startswith("DriveLink remote ") or not clock.startswith("Clock "):
        raise SystemExit("Expected DriveLink firmware 0.5.2 or later")
    return dict(field.split("=", 1) for field in (info+" "+clock).split() if "=" in field)

with serial.Serial(args.port, 115200, timeout=2) as port:
    time.sleep(.7)
    port.reset_input_buffer()
    state = status(port)
    if args.set_if_unset and state["rtc"] in ("unset", "stopped") and state["local"]=="0":
        local = calendar.timegm(time.localtime())
        port.write(f"T{local:010d}\n".encode())
        time.sleep(.8)
        state = status(port)
        if state["rtc"] != "valid" or abs(int(state["local"])-local)>2:
            raise SystemExit("RTC sync could not be verified")
    if state["local"]!="0":
        print(time.strftime("%Y-%m-%d %H:%M:%S",time.gmtime(int(state["local"]))))
