"""Compares the variables of the program in two runs of one build and names those that differ.

    python -I scripts/compare_globals.py <OpenYRGame.exe> <first> <second> [--noise FILE ...] [--all]

The files come from the `globals <path>` test step, each written on the same frame of the same game. A variable that also differs between
the first file and one of the --noise files, from another run started the same way as the first, is left out: it holds a clock or an
address. An address is compared by what it points at only as far as the program file itself; two heap addresses count as equal, and the
distance to the address before it is compared, so a list of another length still shows. --all prints each differing word of a variable.
The names come from the .pdb file next to the program. Windows only.
"""
import argparse
import ctypes
import struct
import sys
from ctypes import wintypes
from pathlib import Path

LOAD_BASE = 0x10000000000


class Symbols:
    """Names an address in the program with the help of its .pdb file."""

    class Info(ctypes.Structure):
        _fields_ = [('SizeOfStruct', wintypes.ULONG), ('TypeIndex', wintypes.ULONG), ('Reserved', ctypes.c_uint64 * 2),
                    ('Index', wintypes.ULONG), ('Size', wintypes.ULONG), ('ModBase', ctypes.c_uint64), ('Flags', wintypes.ULONG),
                    ('Value', ctypes.c_uint64), ('Address', ctypes.c_uint64), ('Register', wintypes.ULONG), ('Scope', wintypes.ULONG),
                    ('Tag', wintypes.ULONG), ('NameLen', wintypes.ULONG), ('MaxNameLen', wintypes.ULONG), ('Name', ctypes.c_wchar * 1024)]

    def __init__(self, exe):
        self.help = ctypes.WinDLL('dbghelp', use_last_error=True)
        self.process = ctypes.c_void_p(0x1234)
        self.help.SymSetOptions(0x2)
        self.help.SymInitializeW(self.process, ctypes.c_wchar_p(str(Path(exe).resolve().parent)), False)
        load = self.help.SymLoadModuleExW
        load.restype = ctypes.c_uint64
        load.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_wchar_p, ctypes.c_wchar_p, ctypes.c_uint64, wintypes.DWORD,
                         ctypes.c_void_p, wintypes.DWORD]
        if not load(self.process, None, str(Path(exe).resolve()), None, LOAD_BASE, 0, None, 0):
            sys.exit('compare_globals: no symbols for %s (error %d)' % (exe, ctypes.get_last_error()))
        self.help.SymFromAddrW.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_void_p, ctypes.c_void_p]

    def find(self, rva):
        """Returns the variable's name, its place and its size, or the bare place when nothing names it."""
        info = self.Info()
        info.SizeOfStruct = 88
        info.MaxNameLen = 1000
        offset = ctypes.c_uint64()
        if not self.help.SymFromAddrW(self.process, LOAD_BASE + rva, ctypes.byref(offset), ctypes.byref(info)):
            return '?%X' % (rva & ~0xFF), rva & ~0xFF, 0
        return info.Name, rva - offset.value, info.Size


def read(path):
    """Returns the base address of the program in that run and its sections by place."""
    data = Path(path).read_bytes()
    base, count = struct.unpack_from('<QQ', data)
    at = 16
    sections = {}
    for _ in range(count):
        rva, size = struct.unpack_from('<QQ', data, at)
        at += 16
        words = size // 8
        sections[rva] = struct.unpack_from('<%dQ' % words, data, at)
        at += size
    return base, sections


def is_address(value):
    return 0x100000000 < value < 0x7FFFFFFFFFFF


def same(words1, words2, index, base1, base2, size):
    first, second = words1[index], words2[index]
    if first == second and not is_address(first):
        return True
    in1, in2 = 0 <= first - base1 < size, 0 <= second - base2 < size
    if in1 or in2:
        return in1 and in2 and first - base1 == second - base2
    if not (is_address(first) and is_address(second)):
        return first == second
    before1, before2 = words1[index - 1], words2[index - 1]
    if index > 0 and is_address(before1) and is_address(before2) and 0 <= first - before1 < 0x1000000 and 0 <= second - before2 < 0x1000000:
        return first - before1 == second - before2
    return True


def differing(one, two):
    base1, sections1 = one
    base2, sections2 = two
    size = max(rva + 8 * len(words) for rva, words in sections1.items()) + 0x1000000
    places = {}
    for rva, words1 in sections1.items():
        words2 = sections2[rva]
        for index in range(len(words1)):
            if words1[index] != words2[index] or is_address(words1[index]):
                if not same(words1, words2, index, base1, base2, size):
                    places[rva + 8 * index] = (words1[index], words2[index])
    return places


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('exe')
    parser.add_argument('first')
    parser.add_argument('second')
    parser.add_argument('--noise', nargs='*', default=[])
    parser.add_argument('--all', action='store_true')
    options = parser.parse_args()
    symbols = Symbols(options.exe)
    first = read(options.first)
    places = differing(first, read(options.second))
    noise = set()
    for path in options.noise:
        noise |= set(differing(first, read(path)))
    variables = {}
    for rva, values in sorted(places.items()):
        if rva in noise:
            continue
        name, start, size = symbols.find(rva)
        variables.setdefault((name, start, size), []).append((rva - start, values))
    for (name, start, size), words in sorted(variables.items(), key=lambda item: item[0][0].lower()):
        print('%s (%d bytes): %d words' % (name, size, len(words)))
        for offset, (one, two) in words if options.all else words[:4]:
            print('    +%X  %X  %X' % (offset, one, two))
    print('%d variables differ, %d words left out as noise' % (len(variables), len(noise & set(places))))


if __name__ == '__main__':
    main()
