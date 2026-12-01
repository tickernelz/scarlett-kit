import re, json, os, sys, struct, bisect, collections

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
ASM = os.path.join(ROOT, "evidence", "text.asm")
EXE = os.path.join(ROOT, "artifacts", "game_scarlett_master.exe")
SLOTS = os.path.join(HERE, "slots.json")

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
    load_re = re.compile(r"^\(%(r[a-z0-9]+)\),%(r[a-z0-9]+)$")
    call_re = re.compile(r"^\*0x([0-9a-f]+)\(%(r[a-z0-9]+)\)$")
    call0_re = re.compile(r"^\*\(%(r[a-z0-9]+)\)$")
    dst_re = re.compile(r"^(.*),%((?:r|e)[a-z0-9]+)$")
    regs = {}
    sites = []
    with open(ASM, "r", errors="replace") as fh:
        for line in fh:
            m = line_re.match(line)
            if not m:
                continue
            addr, mn, ops, note = int(m.group(1), 16), m.group(2), m.group(3), m.group(4)
            if mn == "call":
                off = None
                cm = call_re.match(ops)
                if cm:
                    off, base = int(cm.group(1), 16), cm.group(2)
                else:
                    cm0 = call0_re.match(ops)
                    if cm0:
                        off, base = 0, cm0.group(1)
                if off is not None and regs.get(base) == "fn" and note is None:
                    i = bisect.bisect_right(begins, addr) - 1
                    sites.append((addr, off, begins[i] if i >= 0 else 0))
                regs.clear()
                continue
            if mn[0] == "j" or mn == "ret":
                regs.clear()
                continue
            if mn == "mov":
                lm = load_re.match(ops)
                if lm:
                    src, dst = lm.group(1), lm.group(2)
                    if src in ("rcx", "rdx", "r8", "r9") or src in regs:
                        regs[dst] = "fn"
                    else:
                        regs.pop(dst, None)
                    continue
            dm = dst_re.match(ops)
            if dm:
                regs.pop(dm.group(2), None)
    return sites

def slot_names():
    slots = json.load(open(SLOTS))
    names = {}
    for key, label in (("device11_flat", "device"), ("list8_flat", "list")):
        for e in slots[key]:
            names.setdefault(e["flat_index"] * 8, {})[label] = e["member"]
    for t in slots["tables"]:
        label = t["name"].replace("_Function_Table", "")
        if label in ("D3D12CommandQueue", "D3D12CommandAllocator", "D3D12DescriptorHeap", "D3D12Resource", "D3D12Heap", "D3D12Fence", "D3D12RootSignature"):
            for i, member in enumerate(t["members"]):
                names.setdefault(i * 8, {})[label] = member
    return names

def main():
    begins = function_begins()
    sites = scan(begins)
    names = slot_names()
    counts = collections.Counter(off for _, off, _ in sites)
    first = {}
    for addr, off, _ in sites:
        first.setdefault(off, []).append(addr)
    out = sys.argv[1]
    with open(out, "w") as fh:
        fh.write("{\"sites\": [")
        fh.write(",".join('["0x%x","0x%x","0x%x"]' % s for s in sites))
        fh.write("],\"names\":{")
        fh.write(",".join('"0x%x":%s' % (off, json.dumps(n)) for off, n in sorted(names.items())))
        fh.write("}}")
    print("sites", len(sites), "offsets", len(counts))
    for off, n in counts.most_common(60):
        nm = names.get(off, {})
        tag = " ".join("%s:%s" % (k, v) for k, v in nm.items())
        print("0x%03x slot %3d  %5d  %s" % (off, off // 8, n, tag))

main()
