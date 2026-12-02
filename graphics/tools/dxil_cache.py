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


def not_lifted_suffix(path=HEADER_PATH):
    with open(path, encoding="ascii") as src:
        return _define(src.read(), "SK_DXIL_NOT_LIFTED_SUFFIX").strip('"')


def directory_records(path):
    for name in sorted(os.listdir(path)):
        if name.endswith(".dxbc"):
            with open(os.path.join(path, name), "rb") as f:
                yield name, f.read()


def archive_records(path):
    import mmap
    import rpf9_shaders
    with open(path, "rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as mm:
        for _, name, _, code_off, dsize, usize in rpf9_shaders.scan(mm):
            yield name.decode("ascii", "replace"), rpf9_shaders.inflate_record(mm, code_off, dsize, usize)


def record_profile(data, forced):
    import rpf9_shaders
    return forced or PROFILES[rpf9_shaders.STAGE_ID.get(rpf9_shaders.dxil_stages(data)[0])]


LINKED_SIDE = {"VS": b"OSG1", "PS": b"ISG1"}


def signature_mismatch(source, payload):
    """First VS-output/PS-input element whose register, mask or type differs from the source record, else None."""
    import rpf9_shaders
    side = LINKED_SIDE.get(rpf9_shaders.STAGE_ID.get(rpf9_shaders.dxil_stages(source)[0]))
    if side is None:
        return None
    fields = ("type", "register", "mask", "min_precision")
    got = {(e["semantic"].upper(), e["index"]): e for e in rpf9_shaders.dxbc_signature(payload, side) or []}
    for e in rpf9_shaders.dxbc_signature(source, side) or []:
        mine = got.pop((e["semantic"].upper(), e["index"]), None)
        if mine is None or any(mine[f] != e[f] for f in fields):
            return "%s %s%d" % (side.decode(), e["semantic"], e["index"])
    extra = [k for k in got if k[0] != "SV_ISFRONTFACE"]
    return "%s extra %s%d" % (side.decode(), extra[0][0], extra[0][1]) if extra else None


def dxc_command(dxc, profile, out, src, hlsl):
    if "16_t" in hlsl:
        return [dxc, "-T", profile[:-1] + "2", "-enable-16bit-types", "-E", "main", "-Fo", out, src]
    return [dxc, "-T", profile, "-E", "main", "-Fo", out, src]


def mark(cache, key, suffix, lifted):
    dxil = os.path.join(cache, key + ".dxil")
    marker = os.path.join(cache, key + suffix)
    stale = marker if lifted else dxil
    if os.path.exists(stale):
        os.unlink(stale)
    if not lifted:
        open(marker, "wb").close()


def main(argv):
    ap = argparse.ArgumentParser(prog="dxil_cache")
    ap.add_argument("blobs", help="a directory of .dxbc files, or an RPF9 shader archive (shaders.rpf)")
    ap.add_argument("cache")
    ap.add_argument("--dxc", default=os.path.join(os.path.dirname(__file__), "..", "..", "..", "tools", "dxc", "bin", "dxc"))
    ap.add_argument("--stage", default="", help="force a DXC profile instead of the one for the record's stage")
    ap.add_argument("--keep-going", action="store_true",
                    help="exit 0 when dxc rejects some shaders or their signature, as long as at least one file was written")
    args = ap.parse_args(argv)
    sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "shaders"))
    import lift
    suffix = not_lifted_suffix()
    records = directory_records(args.blobs) if os.path.isdir(args.blobs) else archive_records(args.blobs)
    os.makedirs(args.cache, exist_ok=True)
    seen = set()
    done = 0
    skipped = 0
    duplicates = 0
    refused = 0
    for name, data in records:
        k = key_of(data)
        if k in seen:
            duplicates += 1
            continue
        seen.add(k)
        out = os.path.join(args.cache, k + ".dxil")
        try:
            profile = record_profile(data, args.stage)
            hlsl = lift.render_record(data, None, linked=True)
        except Exception as exc:
            print("skip %-16s %s: %s" % (name, k, type(exc).__name__))
            mark(args.cache, k, suffix, False)
            skipped += 1
            continue
        with tempfile.NamedTemporaryFile("w", suffix=".hlsl", delete=False) as f:
            f.write(hlsl)
            src = f.name
        try:
            res = subprocess.run(dxc_command(args.dxc, profile, out, src, hlsl), capture_output=True)
            if res.returncode != 0:
                print("dxc  %-16s %s: %s" % (name, k, res.stderr.decode("latin1").strip().splitlines()[:1]))
                mark(args.cache, k, suffix, False)
                skipped += 1
                refused += 1
                continue
            payload = open(out, "rb").read()
            mismatch = signature_mismatch(data, payload)
            if mismatch:
                print("sig  %-16s %s: %s" % (name, k, mismatch))
                mark(args.cache, k, suffix, False)
                skipped += 1
                refused += 1
                continue
            sha = write_cache_file(out, data, payload)
            mark(args.cache, k, suffix, True)
            print("ok   %-16s %s sha=%s %d bytes" % (name, k, sha[:16], len(payload)))
            done += 1
        finally:
            os.unlink(src)
    if done:
        import rect_gs
        rect_gs.build(args.cache, args.dxc)
    print("written=%d skipped=%d duplicates=%d cache=%s" % (done, skipped, duplicates, args.cache))
    if done == 0:
        return 1
    return 1 if refused and not args.keep_going else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
