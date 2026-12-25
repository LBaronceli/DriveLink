from struct import pack
from pathlib import Path
with (Path(__file__).resolve().parents[1]/'protocol/vectors.txt').open('w') as out:
    for mtu in (23,185,247,517):
        body = bytes(i%256 for i in range(520))
        step = min(mtu-3,512)-10
        for offset in range(0,len(body),step):
            frame = pack('<BBHHI',1,6,4660,offset,len(body))+body[offset:offset+step]
            print(mtu,offset,frame.hex(),file=out)
