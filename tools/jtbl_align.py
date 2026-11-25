"""Align jump tables in GCC's assembly as the game's assembler did, in place.

usage: python tools/jtbl_align.py FILE.s [OFFSET:PARITY,...]

GCC puts each jump table under `.align 3`. In CHOCOBO.BIN a function's first table only sits on a word
(jtbl_800A0034 is 4 mod 8), and the tables after it are 8-aligned from the first (sub_800ABABC's second table has a
zero word before it): the game's assembler aligned them within the function's own read-only data.

With a list of OFFSET:PARITY (hex offsets into the object's read-only data), each table from OFFSET on sits at PARITY
mod 8 instead, a zero word before it where needed, counting the read-only data of the asm the file includes. In
FIELD.BIN tables sit at 0 mod 8 in some stretches and 4 in others, zero words before some functions' first tables:
the game's assembler aligned them within each source file, and where those files began isn't settled.
"""
import re
import sys
from pathlib import Path

SIZES = {'.word': 4, '.half': 2, '.byte': 1}


def size(line: str) -> int:
    """The bytes one directive line of read-only data takes."""
    op, _, arg = line.strip().partition('\t')
    if op in SIZES:
        return SIZES[op] * len(arg.split(','))
    if op == '.space':
        return int(arg, 0)
    if op == '.ascii':
        return len(arg.strip('"').encode().decode('unicode_escape'))
    raise ValueError(f'unsized read-only data: {line!r}')


def align(lines: list[str]) -> list[str]:
    out = []
    off = None  # the offset in the current function's read-only data from its first jump table
    rdata = False
    for line in lines:
        s = line.strip()
        if s.startswith('.ent'):
            off = None
        if s == '.rdata':
            rdata = True
        elif s in ('.text', '.data', '.bss') or s.startswith('.section'):
            rdata = False
        elif rdata and s == '.align\t3':
            if off is None:
                off = 0
            pad = -off % 8
            out.append('\t.align\t2')
            out += ['\t.word\t0'] * (pad // 4)
            off += pad
            continue
        elif rdata and off is not None and s.startswith('.align'):
            off += -off % (1 << int(s.split('\t')[1]))
        elif rdata and off is not None and s and not s.endswith(':') and not s.startswith(('#', '.globl', '.type', '.size')):
            off += size(line)
        out.append(line)
    return out


def included(path: str) -> list[str]:
    """The read-only data lines of an asm file INCLUDE_ASM pulls in, as GCC-style directives."""
    out = []
    rodata = False
    for line in Path(path).read_bytes().decode().split('\n'):
        s = re.sub(r'/\*.*?\*/', '', line).strip()
        if s.startswith('.section'):
            rodata = s.split()[1].startswith('.rodata')
        elif rodata and s.startswith('dlabel jtbl_') and not any(d.startswith(('.word', '.ascii')) for d in out):
            out.append('jtbl')  # a table first: its pad lies in the function before
        elif rodata and s.startswith(('.align', '.word')):
            out.append(s.replace(' ', '\t', 1))
        elif rodata and s.startswith('.asciz'):
            out.append('.ascii\t' + s.split(None, 1)[1][:-1] + '\\000"')
    return out


def align_parity(lines: list[str], ranges: list[tuple[int, int]]) -> list[str]:
    out = []
    off = 0  # the offset in the object's read-only data
    rdata = False

    def parity(at):
        return [p for start, p in ranges if start <= at][-1]

    def add(s):
        nonlocal off
        if s.startswith('.align'):
            off += -off % (1 << int(s.split('\t')[1]))
        elif s and not s.endswith(':') and not s.startswith(('#', '.globl', '.type', '.size')):
            off += size(s)
    for line in lines:
        s = line.strip()
        m = re.match(r'\.include\s+"([^"]+\.s)"', s)
        if m and m.group(1) != 'include/labels.inc':
            for d in included(m.group(1)):
                if d != 'jtbl':
                    add(d)
                    continue
                off += -off % 4
                if off % 8 != parity(off):  # the function before, now C, carried the game's pad for this table
                    off += 4
                    # inside INCLUDE_ASM's wrapper maspsx keeps only tagged lines
                    out += ['\t.section\t.rodata # maspsx-keep', '\t.word\t0 # maspsx-keep', '\t.text # maspsx-keep']
        if s == '.rdata':
            rdata = True
        elif s in ('.text', '.data', '.bss') or s.startswith('.section'):
            rdata = False
        elif rdata and s == '.align\t3':
            off += -off % 4
            pad = (parity(off) - off) % 8
            out.append('\t.align\t2')
            out += ['\t.word\t0'] * (pad // 4)
            off += pad
            continue
        elif rdata:
            add(s)
        out.append(line)
    return out


def main():
    p = Path(sys.argv[1])
    lines = p.read_bytes().decode().split('\n')
    if sys.argv[2:] and sys.argv[2] != '1':
        ranges = [tuple(int(x, 16) for x in r.split(':')) for r in sys.argv[2].split(',')]
        lines = align_parity(lines, ranges)
    else:
        lines = align(lines)
    p.write_bytes('\n'.join(lines).encode())


if __name__ == '__main__':
    main()
