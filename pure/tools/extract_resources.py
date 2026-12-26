"""Copies the resources (dialogs, strings, icons, bitmaps, menu) of your own GEX.exe into a .res file.

They belong to the game and are not part of this repository.
Usage: python extract_resources.py path/to/GEX.exe resources/gex.res
"""
import struct
import sys


def read_sections(exe):
    pe = struct.unpack_from('<I', exe, 0x3c)[0]
    count, opt_size = struct.unpack_from('<H12xH', exe, pe + 6)
    rsrc_rva = struct.unpack_from('<I', exe, pe + 24 + 96 + 2 * 8)[0]
    sections = []
    for i in range(count):
        _, rva, raw_size, raw = struct.unpack_from('<4I', exe, pe + 24 + opt_size + 40 * i + 8)
        sections.append((rva, raw_size, raw))
    return rsrc_rva, sections


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    with open(sys.argv[1], 'rb') as f:
        exe = f.read()
    if exe[:2] != b'MZ':
        sys.exit('not an exe file')
    rsrc_rva, sections = read_sections(exe)

    def offset(rva):
        for start, size, raw in sections:
            if start <= rva < start + size:
                return rva - start + raw
        sys.exit('bad address in the resource section')

    base = offset(rsrc_rva)

    def name(value):
        if value & 0x80000000:
            at = base + (value & 0x7fffffff)
            length = struct.unpack_from('<H', exe, at)[0]
            return exe[at + 2:at + 2 + 2 * length] + b'\0\0'
        return struct.pack('<HH', 0xffff, value)

    def walk(at, path):
        named, ids = struct.unpack_from('<HH', exe, at + 12)
        for i in range(named + ids):
            key, target = struct.unpack_from('<II', exe, at + 16 + 8 * i)
            if target & 0x80000000:
                yield from walk(base + (target & 0x7fffffff), path + [key])
            else:
                rva, size = struct.unpack_from('<II', exe, base + target)
                start = offset(rva)
                yield path + [key], exe[start:start + size]

    def entry(kind, ident, language, data):
        names = name(kind) + name(ident)
        names += b'\0' * (-len(names) % 4)
        header = struct.pack('<II', len(data), 8 + len(names) + 16) + names
        header += struct.pack('<IHHII', 0, 0x1030, language, 0, 0)
        return header + data + b'\0' * (-len(data) % 4)

    out = entry(0, 0, 0, b'')
    count = 0
    for (kind, ident, language), data in walk(base, []):
        out += entry(kind, ident, language, data)
        count += 1
    with open(sys.argv[2], 'wb') as f:
        f.write(out)
    print('%d resources written to %s' % (count, sys.argv[2]))


if __name__ == '__main__':
    main()
