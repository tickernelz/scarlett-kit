import hashlib
import struct
import sys


def sections(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise SystemExit("not a PE file")
    count = struct.unpack_from("<H", data, pe + 6)[0]
    optional = pe + 24
    table = optional + struct.unpack_from("<H", data, pe + 20)[0]
    out = []
    for i in range(count):
        at = table + i * 40
        name = data[at:at + 8].rstrip(b"\0").decode(errors="replace")
        virtual_size, virtual_address, raw_size, raw_address = struct.unpack_from("<IIII", data, at + 8)
        out.append((name, virtual_address, virtual_size, raw_address, raw_size))
    return out


def main(paths):
    for path in paths:
        data = open(path, "rb").read()
        pe = struct.unpack_from("<I", data, 0x3C)[0]
        time_date_stamp = struct.unpack_from("<I", data, pe + 8)[0]
        print(f"{path}: TimeDateStamp={time_date_stamp} size={len(data)}")
        for name, virtual_address, virtual_size, raw_address, raw_size in sections(data):
            digest = hashlib.sha256(data[raw_address:raw_address + raw_size]).hexdigest()
            print(f"  {name:<10} rva={virtual_address:#08x} raw_size={raw_size:<8} sha256={digest}")


if __name__ == "__main__":
    main(sys.argv[1:])
