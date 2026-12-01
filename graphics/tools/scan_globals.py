import re, json, os, sys, struct, bisect, collections

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
ASM = os.path.join(ROOT, "evidence", "text.asm")
EXE = os.path.join(ROOT, "artifacts", "game_scarlett_master.exe")
SLOTS = os.path.join(HERE, "slots.json")

GLOBALS = {
    "0x148759d00": "device",
    "0x1475df008": "device", "0x1475df010": "device", "0x1475df018": "device", "0x1475df020": "device",
    "0x1475df028": "device", "0x1475df030": "device", "0x1475df038": "device", "0x1475df040": "device",
    "0x1475deff8": "device", "0x1475df000": "device",
    "0x148759ff8": "queue", "0x1475e7020": "queue", "0x1475e7028": "queue",
    "0x1475e7038": "queue", "0x1475e7040": "queue", "0x1475e7048": "queue", "0x1475e7050": "queue",
}

def function_begins():
    pe = open(EXE, "rb").read(4096)
    e = struct.unpack_from("<I", pe, 0x3c)[0]
    nsec = struct.unpack_from("<H", pe, e + 6)[0]
    opt = struct.unpack_from("<H", pe, e + 20)[0]
    secs = []
    for i in range(nsec):
        o = e + 24 + opt + i * 40
        vs, va, rs, ra = struct.unpack_from("<IIII", pe, o + 8)
        secs.append((pe[o:o + 8].rstrip(b"\0").decode(), va, vs, ra, rs))
    pd = [s for s in secs if s[0] == ".pdata"][0]
    with open(EXE, "rb") as f:
        f.seek(pd[3])
        data = f.read(pd[2] - pd[2] % 12)
    rvas = sorted(set(struct.unpack_from("<I", data, i)[0] for i in range(0, len(data) - 11, 12)))
    return [0x140000000 + r for r in rvas]

def scan(begins):
    line_re = re.compile(r"^\s*([0-9a-f]+):\s+(\S+)\s*(.*?)\s*(?:#\s+0x([0-9a-f]+))?\s*$")
    call_re = re.compile(r"^\*0x([0-9a-f]+)\(%(r[a-z0-9]+)\)$")
    call0_re = re.compile(r"^\*\(%(r[a-z0-9]+)\)$")
    dst_re = re.compile(r"^(.*),%((?:r|e)[a-z0-9]+)$")
    regs = {}
    fn_of_reg = {}
    obj = {}
    sites = []
    with open(ASM, "r", errors="replace") as fh:
        for line in fh:
            m = line_re.match(line)
            if not m:
                continue
            addr, mn, ops, note = int(m.group(1), 16), m.group(2), m.group(3), m.group(4)
            if mn == "call" and ops.startswith("*"):
                off = None
                cm = call_re.match(ops)
                if cm:
                    off, base = int(cm.group(1), 16), cm.group(2)
                else:
                    cm0 = call0_re.match(ops)
                    if cm0:
                        off, base = 0, cm0.group(1)
                if off is not None and fn_of_reg.get(base) and obj.get(base):
                    i = bisect.bisect_right(begins, addr) - 1
                    sites.append((addr, off, begins[i] if i >= 0 else 0, obj[base]))
                fn_of_reg.clear()
                obj.clear()
                continue
            if mn[0] == "j" or mn == "ret" or mn == "call":
                regs.clear(); fn_of_reg.clear(); obj.clear()
                continue
            if mn == "mov" and ops.startswith("0x") and note and ("0x" + note) in GLOBALS and ops.endswith(",%rcx"):
                regs = {"rcx": GLOBALS["0x" + note]}
                continue
            if mn == "mov" and re.match(r"^\(%r[a-z0-9]+\),%(r[a-z0-9]+)$", ops):
                sm = re.match(r"^\(%(r[a-z0-9]+)\),%(r[a-z0-9]+)$", ops)
                src, dst = sm.group(1), sm.group(2)
                if src in regs:
                    fn_of_reg[dst] = True
                    obj[dst] = regs[src]
                else:
                    fn_of_reg.pop(dst, None); obj.pop(dst, None)
                continue
            dm = dst_re.match(ops)
            if dm and dm.group(2) in regs:
                regs.pop(dm.group(2), None)
    return sites

def main():
    begins = function_begins()
    sites = scan(begins)
    counts = collections.Counter((o, k) for _, o, _, k in sites)
    where = collections.defaultdict(list)
    for addr, off, fn, kind in sites:
        if len(where[(off, kind)]) < 8:
            where[(off, kind)].append("%x" % addr)
    slots = json.load(open(SLOTS))
    names = {}
    for key, label in (("device11_flat", "device"), ("list8_flat", "list")):
        for e in slots[key]:
            names.setdefault(e["flat_index"] * 8, {})[label] = e["member"]
    tables = {t["name"]: t for t in slots["tables"]}

    def flat_rows(name):
        t = tables[name]
        rows = flat_rows(t["parent"]) if t["parent"] else []
        return rows + [{"own_index": i, "member": m, "flat_index": len(rows) + i} for i, m in enumerate(t["members"])]

    for e in flat_rows("D3D12CommandQueue_Function_Table"):
        names.setdefault(e["flat_index"] * 8, {})["queue"] = e["member"]
    print("sites through named globals: device %d, queue %d" % (sum(n for (o, k), n in counts.items() if k == "device"), sum(n for (o, k), n in counts.items() if k == "queue")))
    for kind in ("device", "queue"):
        print("== " + kind)
        for (off, k), n in sorted(counts.items(), key=lambda kv: (-kv[1], kv[0])):
            if k != kind:
                continue
            print("  0x%03x slot %3d  %4d  %-40s %s" % (off, off // 8, n, names.get(off, {}).get(kind, "?"), " ".join(where[(off, k)])))
    out = sys.argv[1]
    with open(out, "w") as fh:
        fh.write("[")
        fh.write(",".join('["0x%x","0x%x","0x%x","%s"]' % s for s in sites))
        fh.write("]")

main()
