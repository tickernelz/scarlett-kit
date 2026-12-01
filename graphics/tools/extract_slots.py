import re, sys, json

HEADER = sys.argv[1]
OUT = sys.argv[2]

with open(HEADER, encoding="utf-8", errors="replace") as f:
    lines = f.read().split("\n")

def find_struct(name):
    pat = re.compile(r"^\s*struct\s+" + re.escape(name) + r"\b")
    for i, l in enumerate(lines):
        if pat.match(l):
            return i
    raise SystemExit("struct not found: " + name)

def struct_body(start):
    depth = 0
    out = []
    for i in range(start, len(lines)):
        out.append(lines[i])
        depth += lines[i].count("{") - lines[i].count("}")
        if depth == 0 and i > start:
            return out
    raise SystemExit("unterminated struct at line %d" % (start + 1))

def parse_table(name):
    body = struct_body(find_struct(name))
    joined = "\n".join(body)
    joined = re.sub(r"/\*.*?\*/", "", joined, flags=re.S)
    joined = re.sub(r"//[^\n]*", "", joined)
    parent = re.search(r"^\s*([A-Za-z0-9_]+_Function_Table)\s+(\w+)\s*;", joined, re.M)
    members = [m.group(1) for m in re.finditer(r"\(D3DAPI\s*\*\s*([A-Za-z0-9_]+)\s*\)\s*\(", joined)]
    rets = [m.group(1).strip() for m in re.finditer(r"([A-Za-z0-9_ \*]+?)\s*\(D3DAPI\s*\*\s*[A-Za-z0-9_]+\s*\)\s*\(", joined)]
    sigs = []
    for m in re.finditer(r"([A-Za-z0-9_ \*]+?)\s*\(D3DAPI\s*\*\s*([A-Za-z0-9_]+)\s*\)\s*\(", joined):
        start = m.end() - 1
        depth = 0
        i = start
        while i < len(joined):
            if joined[i] == "(":
                depth += 1
            elif joined[i] == ")":
                depth -= 1
                if depth == 0:
                    break
            i += 1
        sigs.append((m.group(1).strip(), joined[start:i + 1]))
    return {"name": name, "line_start": find_struct(name) + 1, "line_end": find_struct(name) + len(body),
            "parent": parent.group(1) if parent else None,
            "parent_field": parent.group(2) if parent else None,
            "members": members, "returns": rets, "sigs": sigs}

tables = {}
order = []
for m in re.finditer(r"^\s*struct\s+([A-Za-z0-9_]+_Function_Table)\s*\{", "\n".join(lines), re.M):
    n = m.group(1)
    if n in tables:
        continue
    tables[n] = parse_table(n)
    order.append(n)

def chain(name):
    out = []
    cur = name
    while cur:
        out.append(tables[cur])
        cur = tables[cur]["parent"]
    out.reverse()
    return out

def flat(name):
    rows = []
    for t in chain(name):
        for i, mem in enumerate(t["members"]):
            rows.append({"table": t["name"], "own_index": i, "member": mem, "flat_index": len(rows)})
    return rows

result = {"tables": [tables[n] for n in order],
          "device11_flat": flat("D3D12Device11_Function_Table"),
          "list8_flat": flat("D3D12GraphicsCommandList8_Function_Table")}
with open(OUT, "w") as f:
    json.dump(result, f, indent=1)

own = {t["name"]: len(t["members"]) for t in result["tables"]}
print("tables:", len(order))
print("total own slots:", sum(own.values()))
for n in order:
    t = tables[n]
    print("%-45s parent=%-40s field=%-20s own=%d" % (n, t["parent"], t["parent_field"], own[n]))
print("device11 flat:", len(result["device11_flat"]))
print("list8 flat:", len(result["list8_flat"]))
