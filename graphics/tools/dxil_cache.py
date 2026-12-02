import argparse, os, subprocess, sys, tempfile

FNV_OFFSET = 0xcbf29ce484222325
FNV_PRIME = 0x100000001b3
MASK = (1 << 64) - 1


def fnv1a64(data):
    h = FNV_OFFSET
    for b in data:
        h = ((h ^ b) * FNV_PRIME) & MASK
    return h


def key_of(data):
    return "%016x%08x" % (fnv1a64(data), len(data))


def main(argv):
    ap = argparse.ArgumentParser(prog="dxil_cache")
    ap.add_argument("blobs")
    ap.add_argument("cache")
    ap.add_argument("--dxc", default=os.path.join(os.path.dirname(__file__), "..", "..", "..", "tools", "dxc", "bin", "dxc"))
    ap.add_argument("--stage", default="", help="force vs_6_0/ps_6_0 instead of detecting it")
    args = ap.parse_args(argv)
    sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "shaders"))
    import lift
    os.makedirs(args.cache, exist_ok=True)
    done = 0
    skipped = 0
    for name in sorted(os.listdir(args.blobs)):
        if not name.endswith(".dxbc"):
            continue
        path = os.path.join(args.blobs, name)
        data = open(path, "rb").read()
        k = key_of(data)
        out = os.path.join(args.cache, k + ".dxil")
        stage = args.stage or ("vs_6_0" if "vs" in name else "ps_6_0")
        try:
            hlsl = lift.render_record(data)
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
                continue
            print("ok   %-16s %s %d bytes" % (name, k, os.path.getsize(out)))
            done += 1
        finally:
            os.unlink(src)
    print("written=%d skipped=%d cache=%s" % (done, skipped, args.cache))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
