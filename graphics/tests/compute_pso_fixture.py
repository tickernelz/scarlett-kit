import argparse
import os
import struct
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))
import dxil_cache


def source_bytes():
    psv = bytearray(52)
    struct.pack_into("<I", psv, 0, 48)
    struct.pack_into("<3I", psv, 40, 8, 8, 1)
    chunk = b"PSV0" + struct.pack("<I", len(psv)) + bytes(psv)
    total = 36 + len(chunk)
    header = b"DXBC" + bytes(16) + struct.pack("<III", 1, total, 1) + struct.pack("<I", 36)
    return header + chunk


def main():
    ap = argparse.ArgumentParser(prog="compute_pso_fixture")
    ap.add_argument("source")
    ap.add_argument("cache")
    ap.add_argument("--dxc", default=os.environ.get("DXC", "dxc"))
    args = ap.parse_args()
    source = source_bytes()
    os.makedirs(os.path.dirname(os.path.abspath(args.source)), exist_ok=True)
    os.makedirs(args.cache, exist_ok=True)
    with open(args.source, "wb") as f:
        f.write(source)
    hlsl = os.path.join(os.path.dirname(os.path.abspath(__file__)), "compute_pso_cs.hlsl")
    payload_path = os.path.join(args.cache, "compute_pso_payload.dxil")
    subprocess.run([args.dxc, "-T", "cs_6_0", "-E", "main", "-Fo", payload_path, hlsl], check=True)
    with open(payload_path, "rb") as f:
        payload = f.read()
    os.unlink(payload_path)
    path = dxil_cache.cache_path(args.cache, source)
    sha = dxil_cache.write_cache_file(path, source, payload)
    print("compute fixture source=%s cache=%s sha256=%s payload=%d" % (args.source, path, sha, len(payload)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
