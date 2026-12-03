#!/usr/bin/env python3
"""Fold survey event lines into the unique findings of a run, first seen first."""

import json
import sys


def parse(path):
    events = []
    starts = []
    stops = []
    with open(path, encoding="utf-8", errors="replace") as handle:
        for line in handle:
            if line.startswith("survey start "):
                starts.append(fields_of(line[len("survey start "):]))
            elif line.startswith("survey stop "):
                stops.append(fields_of(line[len("survey stop "):]))
            elif line.startswith("survey note "):
                events.append(fields_of(line[len("survey note "):]))
    return starts, events, stops


def fields_of(body):
    body = body.rstrip("\n")
    label = ""
    cut = body.find(" label=")
    if cut >= 0:
        label = body[cut + len(" label="):]
        body = body[:cut]
    out = {}
    for part in body.split(" "):
        if "=" in part:
            key, value = part.split("=", 1)
            out[key] = value
    out["label"] = label
    return out


def fold(events):
    order = []
    folded = {}
    for event in events:
        key = (event.get("kind", ""), event.get("owner", ""), event.get("rva", ""), event.get("label", ""))
        row = folded.get(key)
        if row is None:
            row = {
                "kind": key[0],
                "owner": key[1],
                "rva": key[2],
                "label": key[3],
                "seq": event.get("seq", ""),
                "hits": 0,
                "frames": event.get("frames", ""),
                "site": event.get("site", ""),
            }
            folded[key] = row
            order.append(key)
        row["hits"] = max(row["hits"], int(event.get("hits", "1")))
        if event.get("frames"):
            row["frames"] = event["frames"]
        if event.get("site"):
            row["site"] = event["site"]
    return [folded[key] for key in order]


def main(argv):
    paths = [a for a in argv if not a.startswith("-")]
    as_json = "--json" in argv
    if not paths:
        print("usage: report.py [--json] <survey log>...")
        return 2
    report = []
    for path in paths:
        starts, events, stops = parse(path)
        rows = fold(events)
        entry = {
            "file": path,
            "start": starts[0] if starts else {},
            "stop": stops[-1] if stops else {},
            "counts": {},
            "rows": rows,
        }
        for row in rows:
            entry["counts"][row["kind"]] = entry["counts"].get(row["kind"], 0) + 1
        report.append(entry)
    if as_json:
        print(json.dumps(report, indent=2))
        return 0
    for entry in report:
        start = entry["start"]
        counts = entry["counts"]
        print(f"{entry['file']}: {counts.get('assert', 0)} assert sites, {counts.get('refuse', 0)} refusals, "
              f"{counts.get('failfast', 0)} fail-fasts (cap={start.get('cap', '?')} seconds={start.get('seconds', '?')})")
        if entry["stop"]:
            print(f"  stopped: {entry['stop'].get('reason', '?')} after {entry['stop'].get('handled', '?')} handled")
        for row in entry["rows"]:
            where = row["site"] or ("+" + row["rva"] if row["rva"].startswith("0x") else row["rva"])
            line = f"  {row['seq']:>3} {row['kind']:<8} {row['owner']:<10} {where:<14} hits={row['hits']}"
            if row["frames"]:
                line += f" frames={row['frames']}"
            if row["label"]:
                line += f" {row['label']}"
            print(line)
        owners = {}
        for row in entry["rows"]:
            owners.setdefault(row["owner"], []).append(row)
        for owner in owners:
            print(f"  lane candidate {owner}: {len(owners[owner])} finding(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
