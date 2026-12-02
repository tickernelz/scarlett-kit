#!/usr/bin/env python3
"""Render docs/coverage.md from docs/coverage.json and recount the slot measures from the generated tables."""

import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, ".."))
DATA = os.path.join(ROOT, "docs", "coverage.json")
OUT = os.path.join(ROOT, "docs", "coverage.md")
TABLES = os.path.join(ROOT, "graphics", "xbox_side", "generated", "sk_tables.inc")


def count_slots():
    text = open(TABLES, encoding="utf-8").read()
    device = text[text.index("const D3D12Device11_Function_Table sk_device11_table"):]
    device = device[: device.index("\n    };")]
    device_slots = re.findall(r"\.([A-Za-z0-9_]+)\s*=\s*(sk_[A-Za-z0-9_]+)", device)
    all_slots = re.findall(r"\.([A-Za-z0-9_]+)\s*=\s*(sk_[A-Za-z0-9_]+)", text)
    real = lambda slots: sum(1 for _, fn in slots if not fn.startswith("sk_stub_"))
    return {"device": (real(device_slots), len(device_slots)), "tables": (real(all_slots), len(all_slots))}


def percent(measure):
    return round(100 * measure["value"] / measure["total"])


def bar(measure):
    p = percent(measure)
    return "%s | %s%s %d%%" % (measure["label"], "█" * round(p / 5), "░" * (20 - round(p / 5)), p)


def chart_label(measure, maxlen=22):
    text = (measure.get("chart") or measure["label"].split(" (")[0]).replace('"', "")
    if len(text) <= maxlen:
        return text
    return text[:maxlen].rsplit(" ", 1)[0] + "…"


def render(data):
    measures = data["measures"]
    names = ", ".join('"%s"' % chart_label(m) for m in measures)
    values = ", ".join(str(percent(m)) for m in measures)
    rows = "\n".join("| %s | %d / %d %s | %d%% | %s |" % (m["label"], m["value"], m["total"], m["unit"], percent(m), m["definition"]) for m in measures)
    bars = "\n".join(bar(m) for m in measures)
    return f"""# Coverage

One source for the numbers: [`coverage.json`](coverage.json). `tools/coverage.py` renders this page and recounts the two slot measures from the generated tables; the chart is a Mermaid xychart that GitHub draws natively.

```text
{bars}
```

```mermaid
xychart-beta horizontal
    title "Coverage by measure (percent)"
    x-axis [{names}]
    y-axis "percent" 0 --> 100
    bar [{values}]
```

Measured on {data['measured_on']}. {data['note']}

| Measure | Value | Percent | Definition |
|---|---|---|---|
{rows}

## How to read the percentages

They are not averages of each other and must not be summed. Boot gates measure how far the game gets before it stops; slot coverage measures how much of the graphics interface has a real function behind it; shader coverage measures the offline lifter on every record of shaders.rpf; visual coverage measures the picture. A high slot number with 0 % visual means the shim answers honestly but has not drawn anything yet.

## Updating

Change `coverage.json`, run `python3 tools/coverage.py --check` to confirm the slot counts still match the tables (or `--write` to refresh them), commit both. A number without a source line is removed in review.
"""


def main(argv):
    data = json.load(open(DATA, encoding="utf-8"))
    counted = count_slots()
    by_id = {m["id"]: m for m in data["measures"]}
    write = "--write" in argv
    stale = []
    for key, mid in (("device", "device"), ("tables", "tables")):
        value, total = counted[key]
        if (by_id[mid]["value"], by_id[mid]["total"]) != (value, total):
            stale.append(f"{mid}: json {by_id[mid]['value']}/{by_id[mid]['total']} vs tables {value}/{total}")
            if write:
                by_id[mid]["value"], by_id[mid]["total"] = value, total
    if stale and not write:
        print("\n".join(stale))
        return 1
    open(OUT, "w", encoding="utf-8").write(render(data))
    json.dump(data, open(DATA, "w", encoding="utf-8"), indent=1)
    open(DATA, "a", encoding="utf-8").write("\n")
    print(f"coverage.md written; {counted['device'][0]}/{counted['device'][1]} device slots, {counted['tables'][0]}/{counted['tables'][1]} all slots")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
