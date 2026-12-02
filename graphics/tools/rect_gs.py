import argparse, os, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "..", "shaders"))
import dxil_cache
import rpf9_shaders
from lift.linkage import FLOATS, declarations

TAG = b"SKRECTGS"
STAMP = ".rect-gs"
DXIL_VERTEX_KIND = 1
FIELDS = ("system", "type", "register", "mask", "min_precision")


class Refused(Exception):
    pass


def osg1_chunk(payload):
    for fourcc, off, size in rpf9_shaders.dxbc_chunks(payload):
        if fourcc == b"OSG1":
            return payload[off + 8:off + 8 + size]
    return None


def source_of(payload):
    """Cache source of the rect GS for one compiled VS: the tag, then its raw OSG1 chunk (sk_rect_gs_source)."""
    chunk = osg1_chunk(payload)
    return TAG + chunk if chunk else None


def is_vertex_shader(payload):
    try:
        part = rpf9_shaders.dxil_part(payload)
    except rpf9_shaders.Rpf9Error:
        return False
    return len(part) >= 4 and struct.unpack_from("<I", part, 0)[0] >> 16 == DXIL_VERTEX_KIND


def flat(d):
    return d["scalar"] not in FLOATS or d["interp"].startswith("nointerpolation")


def pc_signature(payload):
    """OSG1 and PSV0 of a compiled DXIL container; the console stage signature is not what a cache payload holds."""
    return {"out": rpf9_shaders.dxbc_signature(payload, b"OSG1"),
            "psv": rpf9_shaders.psv_signature(payload)}


def render(payload):
    """GS that turns each rect-list triangle into the rectangle: v0 v1 v2, then the corner opposite the longest edge mirrored."""
    decls = declarations(pc_signature(payload), "out")
    pos = [d for d in decls if d["sem"].upper() == "SV_POSITION"]
    if not pos or pos[0]["cols"] < 2 or pos[0]["rows"] != 1:
        raise Refused("no two-component SV_Position output")
    p = pos[0]["var"]
    struct_line = "struct VSSig { %s };" % " ".join(
        "%s%s %s%s : %s;" % (d["interp"], d["scalar"] + (str(d["cols"]) if d["cols"] > 1 else ""), d["var"],
                             "[%d]" % d["rows"] if d["rows"] > 1 else "", d["sem"]) for d in decls)
    keep, fourth = [], []
    for d in decls:
        refs = [d["var"] + ("[%d]" % r if d["rows"] > 1 else "") for r in range(d["rows"])]
        for ref in refs:
            if flat(d):
                keep.append("    v.%s = first.%s;" % (ref, ref))
                fourth.append("    d.%s = first.%s;" % (ref, ref))
            else:
                fourth.append("    d.%s = b.%s + c.%s - a.%s;" % (ref, ref, ref, ref))
    lines = [struct_line,
             "VSSig sk_flat(VSSig v, VSSig first)", "{"] + keep + ["    return v;", "}",
             "VSSig sk_fourth(VSSig a, VSSig b, VSSig c, VSSig first)", "{", "    VSSig d = (VSSig)0;"] + fourth + [
             "    return d;", "}",
             "[maxvertexcount(6)]",
             "void main(triangle VSSig v[3], inout TriangleStream<VSSig> s)",
             "{",
             "    float2 e12 = v[2].%s.xy - v[1].%s.xy;" % (p, p),
             "    float2 e20 = v[0].%s.xy - v[2].%s.xy;" % (p, p),
             "    float2 e01 = v[1].%s.xy - v[0].%s.xy;" % (p, p),
             "    float l12 = dot(e12, e12);",
             "    float l20 = dot(e20, e20);",
             "    float l01 = dot(e01, e01);",
             "    uint corner = (l12 >= l20 && l12 >= l01) ? 0u : (l20 >= l01 ? 1u : 2u);",
             "    VSSig a = v[corner];",
             "    VSSig b = v[corner == 2u ? 0u : corner + 1u];",
             "    VSSig c = v[corner == 0u ? 2u : corner - 1u];",
             "    s.Append(v[0]);",
             "    s.Append(v[1]);",
             "    s.Append(v[2]);",
             "    s.RestartStrip();",
             "    s.Append(sk_flat(b, v[0]));",
             "    s.Append(sk_fourth(a, b, c, v[0]));",
             "    s.Append(sk_flat(c, v[0]));",
             "}"]
    return "\n".join(lines) + "\n"


def signature_mismatch(vs_payload, gs_payload):
    """First element where the GS input or output differs from the VS output signature, else None."""
    want = rpf9_shaders.dxbc_signature(vs_payload, b"OSG1") or []
    for side in (b"ISG1", b"OSG1"):
        got = {(e["semantic"].upper(), e["index"]): e for e in rpf9_shaders.dxbc_signature(gs_payload, side) or []}
        for e in want:
            mine = got.pop((e["semantic"].upper(), e["index"]), None)
            if mine is None or any(mine[f] != e[f] for f in FIELDS):
                return "%s %s%d" % (side.decode(), e["semantic"], e["index"])
        if got:
            extra = sorted(got)[0]
            return "%s extra %s%d" % (side.decode(), extra[0], extra[1])
    return None


def compile_gs(dxc, payload):
    hlsl = render(payload)
    with tempfile.TemporaryDirectory(prefix="sk_rect_gs_") as tmp:
        src = os.path.join(tmp, "rect_gs.hlsl")
        out = os.path.join(tmp, "rect_gs.dxil")
        with open(src, "w") as f:
            f.write(hlsl)
        res = subprocess.run(dxil_cache.dxc_command(dxc, "gs_6_0", out, src, hlsl), capture_output=True)
        if res.returncode != 0:
            raise Refused("dxc: %s" % (res.stderr.decode("latin1").strip().splitlines() or ["no message"])[0])
        with open(out, "rb") as f:
            gs = f.read()
    mismatch = signature_mismatch(payload, gs)
    if mismatch:
        raise Refused("signature %s" % mismatch)
    return gs


def cached_payloads(cache):
    header = dxil_cache.layout()["header_bytes"]
    for name in sorted(os.listdir(cache)):
        if name.endswith(".dxil"):
            with open(os.path.join(cache, name), "rb") as f:
                yield name, f.read()[header:]


def build(cache, dxc, out=sys.stdout):
    """Write one rect GS per distinct VS output signature in the cache; returns (written, existing, refused)."""
    seen = set()
    written = existing = refused = 0
    for name, payload in list(cached_payloads(cache)):
        if not is_vertex_shader(payload):
            continue
        source = source_of(payload)
        if source is None or source in seen:
            continue
        seen.add(source)
        path = dxil_cache.cache_path(cache, source)
        if os.path.exists(path):
            existing += 1
            continue
        try:
            gs = compile_gs(dxc, payload)
        except (Refused, rpf9_shaders.Rpf9Error) as exc:
            print("rect-gs refused %s (from %s): %s" % (os.path.basename(path), name, exc), file=out)
            refused += 1
            continue
        dxil_cache.write_cache_file(path, source, gs)
        print("rect-gs ok      %s (from %s) %d bytes" % (os.path.basename(path), name, len(gs)), file=out)
        written += 1
    summary = "rect_gs signatures=%d written=%d existing=%d refused=%d" % (len(seen), written, existing, refused)
    with open(os.path.join(cache, STAMP), "w") as f:
        f.write(summary + "\n")
    print(summary, file=out)
    return written, existing, refused


def main(argv):
    ap = argparse.ArgumentParser(prog="rect_gs")
    ap.add_argument("cache", help="a DXIL cache directory written by dxil_cache.py")
    ap.add_argument("--dxc", default=os.path.join(HERE, "..", "..", "..", "tools", "dxc", "bin", "dxc"))
    args = ap.parse_args(argv)
    if not os.path.isdir(args.cache):
        print("rect_gs: no cache directory %s" % args.cache, file=sys.stderr)
        return 2
    build(args.cache, args.dxc)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
