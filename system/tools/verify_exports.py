import argparse
import pathlib
import re
import subprocess
import sys

MODULE_DLLS = (
    "xapu", "chad", "AcpHal", "XCRDAPI", "GameInput", "xg_xs",
    "XboxBvhBuilder", "amd_fidelityfx_loader_xbox",
)
ORDINAL_ONLY = {"GameInput.dll": ["GameInputCreate"]}


def expected_by_dll(imports_text):
    expected = {}
    current = None
    for line in imports_text.splitlines():
        header = re.match(r"^## (\S+) \((\d+)\)", line)
        if header:
            current = header.group(1)
            expected[current] = []
            continue
        if current is None:
            continue
        ordinal = re.search(r"ord=(\d+)", line)
        name = re.search(r"ord=<none> hint=[0-9a-fA-F]{4} (\S+)", line)
        if ordinal and ordinal.group(1) != "<none>":
            expected[current].append(("#" + ordinal.group(1), ""))
        elif name:
            expected[current].append((name.group(1), ""))
    return expected


def exported(dll, objdump):
    listing = subprocess.run([objdump, "-p", str(dll)], capture_output=True, text=True, check=True).stdout
    ordinals = set()
    names = {}
    section = None
    for line in listing.splitlines():
        if line.startswith("Export Address Table --"):
            section = "address"
            continue
        if line.startswith("[Ordinal/Name Pointer] Table --"):
            section = "names"
            continue
        match = re.match(r"^\s*\[\s*\d+\]\s*\+base\[\s*(\d+)\]\s+(.*)$", line)
        if not match:
            continue
        ordinal = int(match.group(1))
        if section == "address":
            ordinals.add(ordinal)
        elif section == "names":
            rest = match.group(2).strip()
            name = re.sub(r"^[0-9a-f]{4}\s+", "", rest)
            names[ordinal] = name
    return ordinals, names


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", required=True)
    parser.add_argument("--imports", required=True)
    parser.add_argument("--objdump", default="x86_64-w64-mingw32-objdump")
    args = parser.parse_args()

    expected = expected_by_dll(pathlib.Path(args.imports).read_text())
    failures = []
    for module in MODULE_DLLS:
        dll_name = module + ".dll"
        want = expected.get(dll_name, [])
        dll = pathlib.Path(args.out) / dll_name
        if not dll.exists():
            failures.append(f"{dll_name}: missing")
            continue
        ordinals, names = exported(dll, args.objdump)
        want_names = sorted(n for n, _ in want if not n.startswith("#"))
        want_ordinals = sorted(int(n[1:]) for n, _ in want if n.startswith("#"))
        got_names = sorted(names.values())
        if dll_name in ORDINAL_ONLY:
            want_names = list(ORDINAL_ONLY[dll_name])
        if want_names != got_names:
            failures.append(f"{dll_name}: exports {got_names} != expected {want_names}")
        for ordinal in want_ordinals:
            if ordinal not in ordinals:
                failures.append(f"{dll_name}: ordinal {ordinal} not exported")
        print(f"{dll_name}: {len(got_names)} names, ordinals {sorted(ordinals)}")
        for name in got_names:
            print(f"    {name}")
    for failure in failures:
        print("FAIL", failure)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
