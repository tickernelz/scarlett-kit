import argparse, hashlib, json, mmap, os, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "shaders"))
import dxil_cache
import exe_dxbc
import lift
import rpf9_shaders


def psv_numthreads(body, chunks):
    for fourcc, off, size in chunks:
        if fourcc == b"PSV0":
            data = body[off + 8:off + 8 + size]
            info = struct.unpack_from("<I", data, 0)[0]
            if info >= 48:
                return list(struct.unpack_from("<3I", data, 4 + 36))
            return None
    return None


def main(argv):
    ap = argparse.ArgumentParser(prog="compute_cache")
    ap.add_argument("dump")
    ap.add_argument("rpf")
    ap.add_argument("cache")
    ap.add_argument("--dxc", default=os.environ.get("DXC", "dxc"))
    args = ap.parse_args(argv)
    os.makedirs(args.cache, exist_ok=True)
    calls = []
    with open(os.path.join(args.dump, "calls.tsv")) as f:
        for line in f:
            calls.append(line.rstrip("\n").split("\t"))
    done = skipped = failed = 0
    for row in calls:
        sha = row[2]
        path = os.path.join(args.dump, "cs-%s.bin" % sha)
        if not os.path.exists(path):
            print("skip %s: blob missing" % sha[:16])
            skipped += 1
            continue
        raw = open(path, "rb").read()
        body, chunks = exe_dxbc.container_at(raw, 0)
        stages = rpf9_shaders.dxil_stages(body)[1]
        fssm = stages[0]["fssm"]
        rsrc2 = struct.unpack_from("<I", fssm, 0x138)[0]
        numthreads = tuple(psv_numthreads(body, chunks) or struct.unpack_from("<3I", fssm, 0x13C))
        sig = {"in": rpf9_shaders.dxbc_signature(body, b"ISG1"), "out": rpf9_shaders.dxbc_signature(body, b"OSG1"),
               "numthreads": numthreads, "rsrc2": rsrc2}
        try:
            lifter, _ = lift.lift_function(stages[0]["code"], "cs", sig)
            hlsl = lifter.render()
        except lift.Unsupported as exc:
            print("skip %s: unsupported %s" % (sha[:16], exc.op))
            skipped += 1
            continue
        with tempfile.NamedTemporaryFile("w", suffix=".hlsl", delete=False) as f:
            f.write(hlsl)
            src = f.name
        out = src + ".dxil"
        try:
            res = subprocess.run([args.dxc, "-T", "cs_6_0", "-E", "main", "-Gis", "-Fo", out, src], capture_output=True)
            if res.returncode != 0:
                print("dxc  %s: %s" % (sha[:16], res.stderr.decode("latin1").strip().splitlines()[:1]))
                failed += 1
                continue
            payload = open(out, "rb").read()
            digest = dxil_cache.write_cache_file(dxil_cache.cache_path(args.cache, raw), raw, payload)
            print("ok   %s numthreads=%d,%d,%d dxil=%d sha=%s" % (sha[:16], numthreads[0], numthreads[1], numthreads[2],
                  len(payload), digest[:16]))
            done += 1
        finally:
            os.unlink(src)
            if os.path.exists(out):
                os.unlink(out)
    print("written=%d skipped=%d dxc_failed=%d cache=%s" % (done, skipped, failed, args.cache))
    return 1 if failed or done == 0 else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
