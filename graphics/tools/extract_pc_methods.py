import re, sys, json

HEADER = sys.argv[1]
OUT = sys.argv[2]
with open(HEADER, encoding="utf-8", errors="replace") as f:
    lines = f.read().split("\n")

def interface_range(name):
    start = None
    for i, l in enumerate(lines):
        if re.match(r"^\s*" + re.escape(name) + r"\s*:\s*public\s+", l):
            start = i
            break
    if start is None:
        raise SystemExit("interface not found: " + name)
    depth = 0
    for j in range(start, len(lines)):
        depth += lines[j].count("{") - lines[j].count("}")
        if depth == 0 and j > start:
            return start, j
    raise SystemExit("unterminated interface: " + name)

def methods(name):
    s, e = interface_range(name)
    body = "\n".join(lines[s:e + 1])
    body = re.sub(r"/\*.*?\*/", "", body, flags=re.S)
    body = re.sub(r"#else\b.*?#endif", "", body, flags=re.S)
    out = []
    for m in re.finditer(r"\bvirtual\s+[^;{}]*?\bSTDMETHODCALLTYPE\s+(\w+)\s*\(", body):
        out.append(m.group(1))
    return s + 1, e + 1, out

interfaces = ["ID3D12Device", "ID3D12Device1", "ID3D12Device2", "ID3D12Device3", "ID3D12Device4",
              "ID3D12Device5", "ID3D12Device6", "ID3D12Device7", "ID3D12Device8", "ID3D12Device9",
              "ID3D12Device10", "ID3D12Device11",
              "ID3D12GraphicsCommandList", "ID3D12GraphicsCommandList1", "ID3D12GraphicsCommandList2",
              "ID3D12GraphicsCommandList3", "ID3D12GraphicsCommandList4", "ID3D12GraphicsCommandList5",
              "ID3D12GraphicsCommandList6", "ID3D12GraphicsCommandList7", "ID3D12GraphicsCommandList8"]
result = {}
for n in interfaces:
    s, e, m = methods(n)
    result[n] = {"line_start": s, "line_end": e, "methods": m}
    print("%-34s %3d  %s" % (n, len(m), ", ".join(m)))
with open(OUT, "w") as f:
    json.dump(result, f, indent=1)