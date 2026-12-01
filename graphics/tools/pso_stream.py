import argparse, json, os, struct, sys

ALIGN8 = 8
ALIGN4 = 4

SUB = {
    0:  ("root_signature", 8, ALIGN8),
    1:  ("vs", 16, ALIGN8),
    2:  ("ps", 16, ALIGN8),
    3:  ("ds", 16, ALIGN8),
    4:  ("hs", 16, ALIGN8),
    5:  ("gs", 16, ALIGN8),
    6:  ("cs", 16, ALIGN8),
    7:  ("stream_output", 32, ALIGN8),
    8:  ("blend", 328, ALIGN4),
    9:  ("sample_mask", 4, ALIGN4),
    10: ("rasterizer", 44, ALIGN4),
    11: ("depth_stencil", 52, ALIGN4),
    12: ("input_layout", 16, ALIGN8),
    13: ("index_strip_cut", 4, ALIGN4),
    14: ("primitive_topology", 4, ALIGN4),
    15: ("render_target_formats", 36, ALIGN4),
    16: ("depth_stencil_format", 4, ALIGN4),
    17: ("sample_desc", 8, ALIGN4),
    18: ("node_mask", 4, ALIGN4),
    19: ("cached_pso", 16, ALIGN8),
    20: ("flags", 4, ALIGN4),
    21: ("depth_stencil1", 56, ALIGN4),
    22: ("view_instancing", 24, ALIGN8),
    23: ("as", 16, ALIGN8),
    24: ("ms", 16, ALIGN8),
    25: ("xbox_pixel_shader_options", 32, ALIGN4),
    26: ("xbox_depth_stencil_options", 24, ALIGN4),
    27: ("xbox_graphics_shader_limits", 60, ALIGN4),
    28: ("xbox_tessellation_parameters", 12, ALIGN4),
    29: ("xbox_compute_shader_limits", 24, ALIGN4),
    100: ("depth_stencil2", 64, ALIGN4),
    101: ("rasterizer1", 48, ALIGN4),
    102: ("rasterizer2", 44, ALIGN4),
}

GAME_WRITES = {
    0x10: 1, 0x28: 2, 0x40: 3, 0x58: 4, 0x70: 5, 0x88: 8,
    0x1D8: 9, 0x1E0: 10, 0x210: 0x15, 0x250: 0x11, 0x260: 0x0C,
    0x278: 0x0E, 0x280: 0x0F, 0x2A8: 0x10,
}

EXPECTED_SEQUENCE = [0, 1, 2, 3, 4, 5, 8, 9, 10, 21, 17, 12, 14, 15, 16]


class ParseError(Exception):
    pass


def align8(x):
    return (x + 7) & ~7


def u32(buf, off):
    return struct.unpack_from("<I", buf, off)[0]


def u64(buf, off):
    return struct.unpack_from("<Q", buf, off)[0]


def total_size(type_, payload_off):
    name, payload, align = SUB[type_]
    return align8(payload_off + payload)


def parse(buf):
    out = []
    off = 0
    while off + 4 <= len(buf):
        t = u32(buf, off)
        if t == 0 and off != 0:
            raise ParseError("root signature tag at 0x%x, only offset 0 is legal" % off)
        if t not in SUB:
            raise ParseError("unknown subobject type %u at 0x%x" % (t, off))
        name, payload, align = SUB[t]
        payload_off = ALIGN8 if align == ALIGN8 else ALIGN4
        start = off + payload_off
        if start + payload > len(buf):
            raise ParseError("type %u payload 0x%x at 0x%x runs past the stream" % (t, payload, off))
        out.append({
            "offset": off,
            "type": t,
            "name": name,
            "payload_offset": start,
            "payload_bytes": payload,
            "extent": total_size(t, payload_off),
            "payload": buf[start:start + payload],
        })
        off = align8(start + payload)
    if off != len(buf):
        raise ParseError("walk ended at 0x%x of 0x%x" % (off, len(buf)))
    return out


def describe(entry):
    t = entry["type"]
    p = entry["payload"]
    if t in (1, 2, 3, 4, 5, 6, 23, 24):
        return "bytecode ptr=0x%x len=0x%x magic=%s" % (u64(p, 0), u64(p, 8), p and "DXBC/other" or "")
    if t == 0:
        return "root signature object ptr=0x%x" % u64(p, 0)
    if t == 9:
        return "sample_mask=0x%x" % u32(p, 0)
    if t == 10:
        return "fill=%u cull=%u front_ccw=%u depth_bias=%d clip=%u msaa=%u fsaa_count=%u" % (
            u32(p, 0), u32(p, 4), u32(p, 8), struct.unpack_from("<i", p, 12)[0], u32(p, 24), u32(p, 28), u32(p, 32))
    if t == 21:
        return "depth_enable=%u write_mask=%u func=%u stencil=%u ref=(%u,%u) bounds_test=%u" % (
            u32(p, 0), u32(p, 4), u32(p, 8), u32(p, 12), u32(p, 16) & 0xFF, (u32(p, 16) >> 8) & 0xFF, u32(p, 52))
    if t == 8:
        return "alpha_to_coverage=%u independent=%u rt0=(blend=%u logic_op=%u src=%u dst=%u op=%u alpha_src=%u alpha_dst=%u alpha_op=%u logic=%u mask=0x%x)" % (
            u32(p, 0), u32(p, 4), u32(p, 8), u32(p, 12), u32(p, 16), u32(p, 20), u32(p, 24),
            u32(p, 28), u32(p, 32), u32(p, 36), u32(p, 40), p[44])
    if t == 17:
        return "count=%u quality=%u" % (u32(p, 0), u32(p, 4))
    if t == 12:
        return "elements ptr=0x%x count=%u" % (u64(p, 0), u32(p, 8))
    if t == 14:
        return "topology=%u" % u32(p, 0)
    if t == 15:
        return "rt=%s num=0x%x" % ([u32(p, i * 4) for i in range(8)], u32(p, 32))
    if t == 16:
        return "ds_format=0x%x" % u32(p, 0)
    return "payload 0x%x" % len(p)


def load_streams(directory):
    return sorted(f for f in os.listdir(directory) if f.endswith(".bin"))


def cmd_map(args):
    buf = open(args.stream, "rb").read()
    for e in parse(buf):
        print("0x%04x type=%-3u %-24s payload=0x%04x+0x%03x extent=0x%03x  %s" % (
            e["offset"], e["type"], e["name"], e["payload_offset"], e["payload_bytes"], e["extent"], describe(e)))
    print("total 0x%x of 0x%x" % (len(buf), len(buf)))


def cmd_selftest(args):
    files = load_streams(args.streams)
    if not files:
        print("no streams in %s" % args.streams)
        return 2
    failures = 0
    reference = None
    for f in files:
        path = os.path.join(args.streams, f)
        buf = open(path, "rb").read()
        try:
            entries = parse(buf)
        except ParseError as e:
            print("%s FAIL %s" % (f, e))
            failures += 1
            continue
        sequence = [e["type"] for e in entries]
        offsets = {e["offset"]: e["type"] for e in entries}
        problems = []
        if sequence != EXPECTED_SEQUENCE:
            problems.append("sequence %s" % sequence)
        for at, t in GAME_WRITES.items():
            if offsets.get(at) != t:
                problems.append("game write 0x%x type %u not at that offset" % (at, t))
        for e in entries:
            if e["type"] in (1, 2):
                if u64(e["payload"], 8) == 0:
                    problems.append("%s len is zero" % e["name"])
        if reference is None:
            reference = sequence
        elif sequence != reference:
            problems.append("differs from the first stream structure")
        if problems:
            failures += 1
            print("%s FAIL %s" % (f, "; ".join(problems)))
        else:
            print("%s ok size=0x%x subobjects=%d sequence=%s" % (f, len(buf), len(entries), sequence))
    print("streams=%d failed=%d" % (len(files), failures))
    return 1 if failures else 0


def cmd_walkcheck(args):
    import re
    pat = re.compile(r"CreatePipelineState: subobject\[0x([0-9a-f]+)\] type=(\d+) bytes=0x([0-9a-f]+)")
    recorded = []
    for line in open(args.log, errors="replace"):
        m = pat.search(line)
        if m:
            recorded.append((int(m.group(1), 16), int(m.group(2)), int(m.group(3), 16)))
        if len(recorded) > 400:
            break
    buf = open(args.stream, "rb").read()
    truth = parse(buf)
    truth_by_offset = {e["offset"]: e["type"] for e in truth}
    print("recorded walk entries: %d" % len(recorded))
    print("true walk: %s" % [(hex(e["offset"]), e["type"]) for e in truth])
    agree = 0
    for off, t, step in recorded:
        if truth_by_offset.get(off) == t:
            agree += 1
        else:
            print("diverges at recorded 0x%x type=%u step=0x%x; true type there: %s" % (
                off, t, step, truth_by_offset.get(off)))
    print("recorded offsets that agree with the true offset: %d of %d" % (agree, len(recorded)))
    return 0


def main(argv):
    ap = argparse.ArgumentParser(prog="pso_stream")
    sub = ap.add_subparsers(dest="cmd", required=True)
    m = sub.add_parser("map")
    m.add_argument("stream")
    m.set_defaults(fn=cmd_map)
    s = sub.add_parser("selftest")
    s.add_argument("streams")
    s.set_defaults(fn=cmd_selftest)
    w = sub.add_parser("walkcheck")
    w.add_argument("log")
    w.add_argument("stream")
    w.set_defaults(fn=cmd_walkcheck)
    args = ap.parse_args(argv)
    return args.fn(args)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
