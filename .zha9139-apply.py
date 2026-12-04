import json, sys
edits = json.load(open(".zha9139-edits.json"))
for path, pairs in edits:
    s = open(path).read()
    for old, new in pairs:
        n = s.count(old)
        if n != 1:
            print("FAIL %s: %d matches for %r" % (path, n, old[:70])); sys.exit(1)
        s = s.replace(old, new)
    open(path, "w").write(s)
    print("ok " + path)
