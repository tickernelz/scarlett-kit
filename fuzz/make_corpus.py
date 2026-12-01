"""Build the seed corpus for the two parser fuzz targets."""
import os
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
KIT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(KIT, "graphics", "tools"))
import pso_stream

SUB = pso_stream.SUB
EXPECTED = pso_stream.EXPECTED_SEQUENCE


def pso_seed():
    out = bytearray()
    for type_ in EXPECTED:
        _, payload, align = SUB[type_]
        head = 8 if align == 8 else 4
        out += struct.pack("<I", type_)
        if head == 8:
            out += struct.pack("<I", 0)
        body = bytearray(payload)
        if type_ in (1, 2, 3, 4, 5, 6, 23, 24):
            struct.pack_into("<Q", body, 8, 4)
        out += bytes(body)
        while len(out) % 8:
            out += b"\x00"
    return bytes(out)


def rpf9_seed():
    with open(os.path.join(KIT, "dstorage", "test", "data", "zlib_record0_xbch.bin"), "rb") as f:
        dxbc = f.read()
    compressor = zlib.compressobj(9, zlib.DEFLATED, -15)
    code = compressor.compress(dxbc) + compressor.flush()
    name = b"shader_ps_record_Wrapped"
    head = b"\x00" + bytes([len(name) + 1]) + name + b"\x00"
    payload = code + b"\x00" * 12
    header = struct.pack("<BIIII", 0, len(payload), 0x000DDCE7, len(payload), len(dxbc))
    body = head + header + payload
    blob = bytearray(16 + 160 + len(body))
    struct.pack_into("<4sIII", blob, 0, b"9FPR", 16 + 160, 16, 160)
    blob[16:16 + len(body)] = body
    return bytes(blob)


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


if __name__ == "__main__":
    write(os.path.join(HERE, "corpus", "pso", "minimal_stream.bin"), pso_seed())
    write(os.path.join(HERE, "corpus", "rpf9", "one_record.bin"), rpf9_seed())
    print("wrote fuzz corpus seeds")
