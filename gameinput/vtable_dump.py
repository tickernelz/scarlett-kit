import re, struct, subprocess, sys

def symbols(dll):
    out = subprocess.run(['x86_64-w64-mingw32-nm', '-C', '--defined-only', dll],
                         capture_output=True, text=True, check=True).stdout
    table = {}
    vtable = None
    for line in out.splitlines():
        parts = line.split(' ', 2)
        if len(parts) < 3:
            continue
        addr, name = int(parts[0], 16), parts[2]
        if name == 'vtable for KitInput':
            vtable = addr
        elif name.startswith('KitInput::') or name.startswith('KitCom<IGameInput, KitInput>::'):
            table[addr] = name
    return table, vtable

def sections(dll):
    out = subprocess.run(['x86_64-w64-mingw32-objdump', '-h', dll],
                         capture_output=True, text=True, check=True).stdout
    found = {}
    for line in out.splitlines():
        m = re.match(r'\s*\d+\s+(\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)', line)
        if m and m.group(1) in ('.rdata', '.data'):
            found[m.group(1)] = (int(m.group(3), 16), int(m.group(5), 16), int(m.group(2), 16))
    return found

def slot_names(dll, count=24):
    table, vtable = symbols(dll)
    if vtable is None:
        sys.exit('no vtable for KitInput in ' + dll)
    secs = sections(dll)
    data = open(dll, 'rb').read()
    start = vtable + 16
    name, (vma, foff, size) = next((n, s) for n, s in secs.items() if s[0] <= start < s[0] + s[2])
    base = start - vma + foff
    out = []
    for i in range(count):
        ptr = struct.unpack_from('<Q', data, base + i * 8)[0]
        out.append((i, i * 8, table.get(ptr, 'not a KitInput method: 0x%x' % ptr)))
    return out

if __name__ == '__main__':
    for i, off, name in slot_names(sys.argv[1]):
        print('slot %2d +0x%02x %s' % (i, off, name))

