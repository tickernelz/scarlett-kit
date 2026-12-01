import argparse, hashlib, json, os, re, struct, sys

HEAD = re.compile(r"CreatePipelineState: size=0x([0-9a-f]+) riid=([0-9a-f]+)-([0-9a-f]+) \[caller rva 0x([0-9a-f]+)\]")
NEW = re.compile(r"CreatePipelineState: new stream size=0x([0-9a-f]+) \(distinct so far (\d+)\)")
DUMP = re.compile(r"CreatePipelineState: dump\[0x([0-9a-f]+)\]=([0-9a-f]{16})")


def extract(log_path, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    groups = []
    current = None
    head = None
    for line in open(log_path, errors="replace"):
        if "CreatePipelineState" not in line:
            continue
        m = HEAD.search(line)
        if m:
            head = (int(m.group(1), 16), int(m.group(4), 16))
            continue
        m = NEW.search(line)
        if m:
            current = {"size": int(m.group(1), 16), "distinct": int(m.group(2)), "words": {}, "head": head}
            groups.append(current)
            continue
        if "dump[0x" in line and current is not None:
            m = DUMP.search(line)
            if m:
                current["words"][int(m.group(1), 16)] = int(m.group(2), 16)
    manifest = []
    for index, g in enumerate(groups):
        size = g["size"]
        blob = bytearray(size)
        complete = True
        for off in range(0, size, 8):
            word = g["words"].get(off)
            if word is None:
                complete = False
                break
            blob[off:off + min(8, size - off)] = struct.pack("<Q", word)[:min(8, size - off)]
        record = {
            "index": index,
            "size": size,
            "distinct": g["distinct"],
            "words": len(g["words"]),
            "complete": complete,
            "caller_rva": None if g["head"] is None else hex(g["head"][1]),
            "declared_size": None if g["head"] is None else g["head"][0],
            "sha256": hashlib.sha256(bytes(blob)).hexdigest(),
            "file": None,
        }
        if complete:
            record["file"] = "stream%02d_0x%x.bin" % (index, size)
            with open(os.path.join(out_dir, record["file"]), "wb") as f:
                f.write(blob)
        manifest.append(record)
    with open(os.path.join(out_dir, "manifest.json"), "w") as f:
        json.dump(manifest, f, indent=1)
    return manifest


def main(argv):
    ap = argparse.ArgumentParser(prog="pso_extract")
    ap.add_argument("log")
    ap.add_argument("out_dir")
    args = ap.parse_args(argv)
    for record in extract(args.log, args.out_dir):
        print(json.dumps(record))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
