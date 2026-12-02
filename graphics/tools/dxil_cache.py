import argparse, hashlib, os, re, struct, subprocess, sys, tempfile

FNV_OFFSET = 0xcbf29ce484222325
FNV_PRIME = 0x100000001b3
MASK = (1 << 64) - 1
PROFILES = {"VS": "vs_6_0", "PS": "ps_6_0", "CS": "cs_6_0", "GS": "gs_6_0", "MS": "vs_6_0"}

HERE = os.path.dirname(os.path.abspath(__file__))
HEADER_PATH = os.path.join(HERE, "..", "pc_side", "sk_dxil.h")
MEASURED = ("magic_bytes", "version", "header_bytes", "lifter_chars", "off_magic", "off_version", "off_lifter",
            "off_sha256", "off_payload_bytes")


def fnv1a64(data):
    h = FNV_OFFSET
    for b in data:
        h = ((h ^ b) * FNV_PRIME) & MASK
    return h


def key_of(data):
    return "%016x%08x" % (fnv1a64(data), len(data))


def _define(text, name):
    m = re.search(r"^#define\s+%s\s+(.+?)\s*$" % name, text, re.M)
    if not m:
        raise KeyError("sk_dxil.h has no %s" % name)
    return m.group(1)


def layout(path=HEADER_PATH):
    with open(path, encoding="ascii") as src:
        text = src.read()
    out = {}
    for name in MEASURED:
        out[name] = int(_define(text, "SK_DXIL_" + name.upper()).rstrip("u"), 0)
    out["magic"] = _define(text, "SK_DXIL_MAGIC").strip('"').encode("ascii")
    out["lifter"] = _define(text, "SK_DXIL_LIFTER_VERSION").strip('"').encode("ascii")
    if len(out["magic"]) != out["magic_bytes"]:
        raise ValueError("SK_DXIL_MAGIC is not SK_DXIL_MAGIC_BYTES long")
    if len(out["lifter"]) >= out["lifter_chars"]:
        raise ValueError("SK_DXIL_LIFTER_VERSION does not fit SK_DXIL_LIFTER_CHARS")
    if out["off_payload_bytes"] + 4 > out["header_bytes"]:
        raise ValueError("the payload length field runs past SK_DXIL_HEADER_BYTES")
    return out


def build_header(source, payload_bytes, lifter=None):
    lay = layout()
    header = bytearray(lay["header_bytes"])
    header[lay["off_magic"]:lay["off_magic"] + lay["magic_bytes"]] = lay["magic"]
    header[lay["off_version"]:lay["off_version"] + 4] = struct.pack("<I", lay["version"])
    name = lay["lifter"] if lifter is None else lifter
    header[lay["off_lifter"]:lay["off_lifter"] + len(name)] = name
    header[lay["off_sha256"]:lay["off_sha256"] + 32] = hashlib.sha256(source).digest()
    header[lay["off_payload_bytes"]:lay["off_payload_bytes"] + 4] = struct.pack("<I", payload_bytes)
    return bytes(header)


def write_cache_file(path, source, payload, lifter=None):
    with open(path, "wb") as f:
        f.write(build_header(source, len(payload), lifter))
        f.write(payload)
    return hashlib.sha256(source).hexdigest()


def cache_path(cache_dir, source):
    return os.path.join(cache_dir, key_of(source) + ".dxil")


def main(argv):
    ap = argparse.ArgumentParser(prog="dxil_cache")
    ap.add_argument("blobs")
    ap.add_argument("cache")
    ap.add_argument("--dxc", default=os.path.join(os.path.dirname(__file__), "..", "..", "..", "tools", "dxc", "bin", "dxc"))
    ap.add_argument("--stage", default="", help="force a DXC profile instead of the one for the record's stage")
    args = ap.parse_args(argv)
    sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "shaders"))
    import lift
    import rpf9_shaders
    os.makedirs(args.cache, exist_ok=True)
    done = 0
    skipped = 0
    dxc_failures = 0
    for name in sorted(os.listdir(args.blobs)):
        if not name.endswith(".dxbc"):
            continue
        path = os.path.join(args.blobs, name)
        data = open(path, "rb").read()
        k = key_of(data)
        out = os.path.join(args.cache, k + ".dxil")
        try:
            stage = args.stage or PROFILES[rpf9_shaders.STAGE_ID.get(rpf9_shaders.dxil_stages(data)[0])]
            hlsl = lift.render_record(data, None)
        except Exception as exc:
            print("skip %-16s %s: %s" % (name, k, type(exc).__name__))
            skipped += 1
            continue
        with tempfile.NamedTemporaryFile("w", suffix=".hlsl", delete=False) as f:
            f.write(hlsl)
            src = f.name
        try:
            res = subprocess.run([args.dxc, "-T", stage, "-E", "main", "-Fo", out, src], capture_output=True)
            if res.returncode != 0:
                print("dxc  %-16s %s: %s" % (name, k, res.stderr.decode("latin1").strip().splitlines()[:1]))
                if os.path.exists(out):
                    os.unlink(out)
                skipped += 1
                dxc_failures += 1
                continue
            payload = open(out, "rb").read()
            sha = write_cache_file(out, data, payload)
            print("ok   %-16s %s sha=%s %d bytes" % (name, k, sha[:16], len(payload)))
            done += 1
        finally:
            os.unlink(src)
    print("written=%d skipped=%d cache=%s" % (done, skipped, args.cache))
    return 1 if dxc_failures or done == 0 else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
