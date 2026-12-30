#!/usr/bin/env python3
"""Link the compiled objects back into pictochat.nds. Run through ninja (configure.py).

    link_rom.py rom    ROM --stamp FILE              check the base ROM
    link_rom.py link   --cpu CPU --rom ROM --linker EXE -o ELF OBJECT...
    link_rom.py pack   --rom ROM --arm9 ELF --arm7 ELF -o NDS

The base ROM is the user's own PictoChat dump. Everything that is not code in src/
comes out of it while building and is never stored in the repo: graphics, text,
tables, sound data, the header, the banner and the stubs the original linker made for
calls between ARM and Thumb code.

Nothing is tied to an address. Functions and data are laid end to end by the original
linker (mwldarm), so a function can grow or shrink and everything behind it moves.
Three kinds of reference have an address in them and are turned into real ones first:

  * names in src/ that end in an address (G_0238ede0, FUN_037c5a18). They say where
    the thing is in the original ROM; here they become "that function" or "that many
    bytes into that data". An ARM7 call names its target as seen from where the caller
    is loaded, not from where it runs (see Module.shift);
  * words of the ROM data listed as `pointers` below;
  * the targets of the ARM/Thumb stubs.

config/<cpu>/link_layout.txt is the order of the image. Addresses are those of
symbols.txt. A line is one of

    module NAME ADDR SIZE BSS RUN ALIGN   a part that is copied to RUN (`after` = right
                                   behind the one before) with BSS bytes of zeros behind it
    params ADDR                    the start-up parameters: where the copy list is
    rom START END                  bytes taken from the base ROM
    pointers START END             the words in here that are addresses, inside a rom range
    data ADDR OBJECT SECTION SYMBOL  initialized data a source file defines (* = all of it)
    bss ADDR OBJECT SECTION SIZE   a variable a source file defines

and every function of config/<cpu>/symbols.txt goes between them by address. What the
original does not have goes in as well: a new function behind the others of its file, and
new files, data and variables at the end of the part in NEW_CODE."""
import argparse
import bisect
import hashlib
import os
import pathlib
import re
import struct
import subprocess
import sys

REPO = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO / "tools"))
import symnames as S  # noqa: E402

ROM_SHA1 = "434735c1abf25fcf1c7355b83381d69f9f40f108"
ROM_HELP = """
This build needs your own copy of PictoChat (the DSi system title), saved as
{path}. It supplies the graphics, text and sound; the repo has none of them.
See notes/dumping-pictochat.md for how to dump it."""

# Names nothing in src/ defines: values the original linker command file set.
CONSTANTS = {"arm7": {"SDK_IRQ_STACKSIZE": 0x400, "SDK_SYS_STACKSIZE": 0x400}, "arm9": {}}
# Names that are linked by another one: {(cpu, name): (object or None for all, name)}.
# _ull_mul is a second entry name of _ll_mul. On the ARM7 the few Thumb callers reach the
# compiler helpers through the linker's stubs in a `rom` range.
HELPERS = {("arm9", "_ull_mul"): (None, "_ll_mul"),
           ("arm9", "_start_ModuleParams"): (None, "G_02000f64"),
           ("arm7", "_ull_mul"): (None, "FUN_022c7a38"),
           ("arm7", "_ll_ushr"): (None, "FUN_022c7a44"),
           ("arm7", "_ll_shl"): ("SND_CalcTimer.o", "FUN_022c7a50"),
           ("arm7", "_u32_div_f"): ("RTC_Init.o", "FUN_022cd134")}
ADDRESS_NAME = re.compile(r"([0-9a-fA-F]{8})$")
# How far each part can grow: the first address behind it that something else uses.
LIMITS = {"arm9": {"itcm": (0x02000000, "the end of the ITCM"),
                   "unk_autoload_0": (0x023E0000, "the end of the memory the ARM9 program has")},
          "arm7": {"wram": (0x0380F600, "the reset code; the ARM7 heap is the room between"),
                   "main": (0x02320000, "the ARM9 program")}}
NEW_CODE = {"arm9": "unk_autoload_0", "arm7": "main"}
ARM7_LOAD_END = 0x02300000      # the ARM7 image is copied from below this to above it

SHT_PROGBITS, SHT_SYMTAB, SHT_STRTAB, SHT_RELA, SHT_NOBITS = 1, 2, 3, 4, 8
R_ARM_PC24, R_ARM_ABS32, R_ARM_THM_PC22 = 1, 2, 10
STUB_THUMB, STUB_LONG, STUB_BX = b"\x78\x47\xc0\x46", b"\x04\xf0\x1f\xe5", b"\x00\xc0\x9f\xe5\x1c\xff\x2f\xe1"


class Elf:
    """The little of a 32-bit little-endian ELF file this needs."""

    def __init__(self, path):
        self.path = pathlib.Path(path)
        self.raw = raw = self.path.read_bytes()
        if raw[:4] != b"\x7fELF":
            sys.exit(f"{path}: not an ELF file")
        shoff, = struct.unpack_from("<I", raw, 32)
        size, num, names = struct.unpack_from("<HHH", raw, 46)
        heads = [struct.unpack_from("<10I", raw, shoff + i * size) for i in range(num)]
        strings = heads[names][4]
        self.sections = [(self._str(strings + h[0]),) + h[1:] for h in heads]

    def _str(self, at):
        return self.raw[at:self.raw.index(b"\0", at)].decode("latin-1")

    def data(self, i):
        name, kind, flags, addr, off, size = self.sections[i][:6]
        return bytes(size) if kind == SHT_NOBITS else self.raw[off:off + size]

    def symbols(self):
        """[(name, value, size, bind, type, section index)]"""
        out = []
        for s in self.sections:
            if s[1] != SHT_SYMTAB:
                continue
            strings = self.sections[s[6]][4]
            for at in range(s[4], s[4] + s[5], 16):
                name, value, size, info, _, shndx = struct.unpack_from("<IIIBBH", self.raw, at)
                out.append((self._str(strings + name), value, size, info >> 4, info & 15, shndx))
        return out


def write_object(path, blob, symbols, align=4):
    """An object file with `blob` as its .text. `symbols` = [(name, offset, kind)], kind "thumb",
    "arm" or "data"."""
    marks = {({"data": "$d", "thumb": "$t"}.get(kind, "$a"), off) for _, off, kind in symbols}
    if not any(off == 0 for _, off in marks):
        marks.add(("$d", 0))
    marks = sorted(marks, key=lambda m: m[1])
    strtab, syms = b"\0", [bytes(16)]
    for name, off, kind in [(n, off, None) for n, off in marks] + list(symbols):
        info = 0 if kind is None else 0x11 if kind == "data" else 0x12
        syms.append(struct.pack("<IIIBBH", len(strtab), off, 0, info, 0, 1))
        strtab += name.encode() + b"\0"
    names = b"\0.text\0.symtab\0.strtab\0.shstrtab\0"
    parts, at, heads = [], 52, [bytes(40)]
    for name, kind, flags, body, link, info, unit, entry in (
            (".text", SHT_PROGBITS, 6, blob, 0, 0, align, 0),
            (".symtab", SHT_SYMTAB, 0, b"".join(syms), 3, 1 + len(marks), 4, 16),
            (".strtab", SHT_STRTAB, 0, strtab, 0, 0, 1, 0), (".shstrtab", SHT_STRTAB, 0, names, 0, 0, 1, 0)):
        padded = body + bytes(-len(body) % 4)
        heads.append(struct.pack("<10I", names.index(name.encode() + b"\0"), kind, flags, 0, at, len(body),
                                 link, info, unit, entry))
        parts.append(padded)
        at += len(padded)
    head = b"\x7fELF\x01\x01\x01" + bytes(9) + struct.pack("<HHIIIIIHHHHHH", 1, 40, 1, 0, 0, at, 0x02000000,
                                                          52, 0, 0, 40, len(heads), 4)
    path.write_bytes(head + b"".join(parts) + b"".join(heads))


# --- the base ROM -----------------------------------------------------------

def read_rom(path):
    path = pathlib.Path(path)
    if not path.is_file():
        sys.exit(f"error: no base ROM at {path}\n" + ROM_HELP.format(path=path))
    rom = path.read_bytes()
    got = hashlib.sha1(rom).hexdigest()
    if got != ROM_SHA1:
        sys.exit(f"error: {path} is not the PictoChat version this project rebuilds\n"
                 f"  expected SHA-1 {ROM_SHA1}\n  found         {got}\n" + ROM_HELP.format(path=path))
    return rom


def rom_part(rom, cpu):
    """(file offset, size) of a CPU's image."""
    offset, _, _, size = struct.unpack_from("<4I", rom, 0x20 if cpu == "arm9" else 0x30)
    return offset, size


# --- the layout -------------------------------------------------------------

class Module:
    """A part of the image. `addr` is where symbols.txt has it (for the ARM7: where it is
    loaded), `run` where the start-up code copies it and it runs. Both are the original's."""

    def __init__(self, name, addr, size, bss, run, align):
        self.name, self.addr, self.size, self.bss, self.run, self.align = name, addr, size, bss, run, align
        self.rom, self.pointers, self.data, self.bss_data = [], [], [], []
        self.follows = False
        self.pieces = []        # [(address, linker script text, symbol, kind, object)]

    @property
    def shift(self):
        return self.run - self.addr

    @property
    def end(self):
        return f"{self.name}_end"

    @property
    def start(self):
        return f"{self.name}_start"

    @property
    def bss_end(self):
        return f"{self.name}_bss_end"


def read_layout(cpu):
    """([modules in image order], address of the start-up parameters)"""
    mods, params = [], 0
    for line in (REPO / "config" / cpu / "link_layout.txt").read_text(encoding="utf-8").splitlines():
        f = line.split("#")[0].split()
        if not f:
            continue
        num = [int(x, 16) if x.startswith("0x") else x for x in f]
        if f[0] == "module":
            run = mods[-1].run + mods[-1].size + mods[-1].bss if f[5] == "after" else num[5]
            mods.append(Module(f[1], num[2], num[3], num[4], run, int(f[6], 0)))
            mods[-1].follows = f[5] == "after"
        elif f[0] == "params":
            params = num[1]
        elif f[0] in ("rom", "pointers", "data", "bss"):
            {"rom": mods[-1].rom, "pointers": mods[-1].pointers, "data": mods[-1].data,
             "bss": mods[-1].bss_data}[f[0]].append(tuple(num[1:]))
        else:
            sys.exit(f"link_layout.txt: cannot read: {line}")
    return mods, params


class Linker:
    def __init__(self, args):
        self.cpu, self.out = args.cpu, pathlib.Path(args.o)
        self.rom = read_rom(args.rom)
        self.mods, self.params = read_layout(self.cpu)
        self.rows = S.symbol_rows(self.cpu)
        self.work = self.out.parent / (self.out.stem + "-link")
        self.work.mkdir(parents=True, exist_ok=True)
        offset, size = rom_part(self.rom, self.cpu)
        at, self.original = offset, {}
        for m in self.mods:
            self.original[m.name] = self.rom[at:at + m.size]
            at += m.size
        self.home, self.modes, self.undefined = {}, {}, set()
        self.objects = [pathlib.Path(o) for o in args.objects]
        for o in self.objects:
            symbols = Elf(o).symbols()
            mark = {s[5]: s[0] for s in symbols if s[0] in ("$a", "$t") and not s[1]}
            for name, _, _, bind, _, shndx in symbols:
                if bind and shndx:
                    self.home[name], self.modes[name] = o, mark.get(shndx)
        missing = sorted(n for n in self.rows if n not in self.home)
        if missing:
            sys.exit(f"link: no object defines {', '.join(missing[:10])}" + (" ..." if len(missing) > 10 else ""))
        self.absolute, self.stubs, self.pointers = {}, {}, []
        self.place()

    # Where everything is in the original.

    def module_of(self, addr):
        return next((m for m in self.mods if m.addr <= addr < m.addr + m.size), None)

    def place(self):
        for name, r in self.rows.items():
            obj = self.home[name].name
            self.module_of(r["addr"]).pieces.append((r["addr"], f"OBJECT({name}, {obj})", name, "code", obj))
        self.place_new()
        for m in self.mods:
            for a, obj, sec, sym in m.data:
                text = f"{obj} ({sec})" if sym == "*" else f"OBJECT({sym}, {obj})"
                m.pieces.append((a, ". = ALIGN(4); " + text, sym if sym in self.home else None, "data", obj))
            for start, _ in m.rom:
                m.pieces.append((start, f"rom_{start:08x}.o (.text)", f"rom_{start:08x}", "rom", f"rom_{start:08x}.o"))
            m.pieces.sort(key=lambda p: (p[0], p[3] == "new"))

    def is_code(self, run):
        m = next((m for m in self.mods if m.run <= run < m.run + m.size), None)
        return m is not None and any(p[0] == run - m.shift and p[3] == "code" for p in m.pieces)

    def place_new(self):
        """Give the functions, data and variables that the original does not have a place."""
        self.module, self.new_data, self.new_bss = {}, [], []
        last = {}
        for m in self.mods:
            for p in sorted(m.pieces):
                self.module.setdefault(p[4], m)
                last[p[4]] = (m, p[0])
        listed = {}
        for m in self.mods:
            for _, obj, sec, sym in m.data:
                listed.setdefault(obj, []).append((sec, sym))
            for _, obj, sec, _ in m.bss_data:
                listed.setdefault(obj, []).append((sec, "*"))
        default = next(m for m in self.mods if m.name == NEW_CODE[self.cpu])
        for o in self.objects:
            e = Elf(o)
            names = {}
            for name, _, _, _, kind, shndx in e.symbols():
                if shndx and name and name[0] != "$":
                    names.setdefault(shndx, []).append(name)
            for i, s in enumerate(e.sections):
                if not s[2] & 2 or not s[5]:        # not part of the program, or empty
                    continue
                if s[2] & 4:
                    if any(n in self.rows for n in names.get(i, [])):
                        continue
                    m, a = last.get(o.name, (default, default.addr + default.size))
                    self.module.setdefault(o.name, m)
                    text = f"OBJECT({names[i][0]}, {o.name})" if i in names else f"{o.name} (.text)"
                    m.pieces.append((a, text, None, "new", o.name))
                    print(f"note: {self.cpu}: new function {names.get(i, ['?'])[0]} in {o.name}")
                elif not any(sec == s[0] and (sym == "*" or sym in names.get(i, [])) for sec, sym in listed.get(o.name, [])):
                    (self.new_bss if s[1] == SHT_NOBITS else self.new_data).append(f"{o.name} ({s[0]})")
        self.new_data, self.new_bss = list(dict.fromkeys(self.new_data)), list(dict.fromkeys(self.new_bss))

    def find(self, run, code, what, branch=False):
        """(symbol, offset) of what the original has at address `run` while running, or None
        when that is not part of the program (a register, the shared system area ...). `code`: it
        is used as a function, `branch`: by calling it."""
        for m in self.mods:
            image_end = m.run + m.size
            if m.run <= run < image_end:
                addr = run - m.shift
                original = [p for p in m.pieces if p[3] != "new"]
                p = original[bisect.bisect_right([p[0] for p in original], addr) - 1]
                off = addr - p[0]
                if p[3] == "rom":
                    head = self.original[m.name][addr - m.addr:][:4]
                    if branch or head == STUB_THUMB:
                        stub = f"stub_{addr:08x}"
                        self.stubs.setdefault(p[0], {})[off] = (stub, "thumb" if head == STUB_THUMB else "arm")
                        return stub, 0
                    return p[2], off
                if p[3] == "data" and p[2]:
                    return p[2], off
                if p[3] == "data":
                    sys.exit(f"link: {what} points into data that {p[4]} keeps to itself")
                if not code and self.modes[p[2]] == "$t":
                    # The address itself, without the bit that marks Thumb code.
                    if run == m.run:
                        return m.start, 0
                    sys.exit(f"link: {what} is Thumb code but is not used as a function")
                return p[2], off
            if image_end <= run < image_end + m.bss:
                for a, obj, sec, size in m.bss_data:
                    if a <= run < a + size:
                        sys.exit(f"link: {what} points into a variable that {obj} defines")
                starts = [m.run + m.size] + [a + size for a, _, _, size in m.bss_data]
                start = max(s for s in starts if s <= run)
                return f"bss_{start:08x}", run - start
        for m in self.mods:
            if run == m.run + m.size + m.bss:
                return (m.bss_end if m.bss else m.end), 0
        return None

    # Turning addresses into references.

    def prepare(self, path):
        """A copy of an object with its address names replaced by what is there, and two things a
        compiled object cannot say: the SDK's Thumb SVC stubs, one assembly file in the original,
        may start on any halfword (the compiler aligns every section to a word); and the
        compiler helpers in HELPERS get the name they are linked by."""
        e = Elf(path)
        raw, symbols = bytearray(e.raw), e.symbols()
        shoff, = struct.unpack_from("<I", raw, 32)
        tables = [i for i, s in enumerate(e.sections) if s[1] == SHT_SYMTAB]
        if len(tables) != 1:
            return path
        table = e.sections[tables[0]]
        new = self.module.get(path.name)
        where = {i: new for i in range(len(e.sections))}
        for name, _, _, _, _, shndx in symbols:
            r = self.rows.get(name)
            if r and shndx and self.home[name] == path:
                where[shndx] = self.module_of(r["addr"])
                if r["addr"] & 2:
                    struct.pack_into("<I", raw, shoff + shndx * 40 + 32, 2)
        index = {s[0]: i for i, s in enumerate(symbols) if s[3]}
        extra_syms, extra_names, names_size = b"", b"", e.sections[table[6]][5]

        def symbol(name):
            nonlocal extra_syms, extra_names
            if name not in index:
                index[name] = len(symbols) + len(extra_syms) // 16
                extra_syms += struct.pack("<IIIBBH", names_size + len(extra_names), 0, 0, 0x10, 0, 0)
                extra_names += name.encode() + b"\0"
            return index[name]

        for sec in e.sections:
            if sec[1] != SHT_RELA:
                continue
            module = where.get(sec[7])
            for at in range(sec[4], sec[4] + sec[5], 12):
                _, info, addend = struct.unpack_from("<IIi", raw, at)
                name, _, _, _, _, shndx = symbols[info >> 8]
                kind = info & 0xFF
                only, new = HELPERS.get((self.cpu, name), (None, None))
                if new and only in (None, path.name):
                    name = new
                elif shndx:
                    continue
                m = ADDRESS_NAME.search(name)
                if name in self.home:
                    pass
                elif name in CONSTANTS[self.cpu]:
                    self.absolute[name] = CONSTANTS[self.cpu][name]
                elif not m:
                    sys.exit(f"link: {path.name} uses {name} but nothing defines it")
                else:
                    addr, branch = int(m.group(1), 16), kind != R_ARM_ABS32
                    if branch:
                        if module is None:
                            sys.exit(f"link: {path.name}: a call to {name} from an unplaced section")
                        addr += module.shift
                    code = name.startswith("FUN_") or addr & 1 and self.is_code(addr & ~1)
                    if code:
                        addr &= ~1
                    hit = self.find(addr, branch or code, name, branch)
                    if hit:
                        name, off = hit
                        addend += off
                    elif branch:
                        sys.exit(f"link: {path.name}: the call to {name} leads out of the program")
                    else:
                        self.absolute[name] = int(m.group(1), 16)
                struct.pack_into("<Ii", raw, at + 4, symbol(name) << 8 | kind, addend)
        # The old names are still in the table, and the linker would look for them.
        extra_names += b"_start\0"
        for i, (name, _, _, bind, _, shndx) in enumerate(symbols):
            if bind and not shndx and name not in self.home and name not in self.absolute:
                struct.pack_into("<I", raw, table[4] + i * 16, names_size + len(extra_names) - 7)
        # Longer tables, at the end of the file.
        for i, body in ((tables[0], bytes(raw[table[4]:table[4] + table[5]]) + extra_syms), (table[6], e.data(table[6]) + extra_names)):
            raw += bytes(-len(raw) % 4)
            struct.pack_into("<II", raw, shoff + i * 40 + 16, len(raw), len(body))
            raw += body
        out = self.work / "objects" / path.name
        out.parent.mkdir(exist_ok=True)
        out.write_bytes(raw)
        return out

    def rom_object(self, m, start, end):
        """A range of ROM bytes, and [(offset, symbol, offset in it, Thumb bit)] for the addresses in
        it. fill_in puts them there after the link: mwldarm adds needless stubs of its own when
        an object with stubs in it has relocations."""
        blob = self.original[m.name][start - m.addr:end - m.addr]
        words = set()
        for a, b in m.pointers:
            words.update(range(a, b, 4) if start <= a and b <= end else ())
        first = -start % 4      # stubs start on a word
        at = first
        while at < len(blob):
            head = blob[at:at + 4]
            if head == STUB_THUMB:
                at += 4
            elif head == STUB_LONG:
                words.add(start + at + 4)
                at += 8
            elif blob[at:at + 8] == STUB_BX:
                words.add(start + at + 8)
                at += 12
            else:
                at += 4
        relocs, blob = [], bytearray(blob)
        for a in sorted(words):
            value, = struct.unpack_from("<I", blob, a - start)
            code = self.is_code(value & ~1)
            hit = self.find(value & ~1 if code else value, code, f"the word at 0x{a:08x}")
            if hit:
                relocs.append((a - start, *hit, value & 1 if code else 0))
                struct.pack_into("<I", blob, a - start, 0)
        return bytes(blob), relocs

    def write_rom_objects(self):
        blobs = {(m, s, e): self.rom_object(m, s, e) for m in self.mods for s, e in m.rom}
        out = []
        for (m, start, end), (blob, relocs) in blobs.items():
            symbols = [(f"rom_{start:08x}", 0, "data")]
            symbols += [(n, off, mode) for off, (n, mode) in sorted(self.stubs.get(start, {}).items())]
            path = self.work / f"rom_{start:08x}.o"
            align = 2 if start & 3 else 16 if start % 16 == 0 and end - start > 64 else 4
            write_object(path, blob, symbols, align)
            self.pointers += [(f"rom_{start:08x}", *r) for r in relocs]
            out.append(path)
        return out

    def write_bss_objects(self, m):
        """[linker script text], [objects] for the zeros behind a module. They are laid out like data,
        in a section of their own that does not go into the image: mwldarm crashes on an
        object with nothing but a .bss."""
        at, end, texts, objects = m.run + m.size, m.run + m.size + m.bss, [], []
        for a, obj, sec, size in sorted(m.bss_data) + [(end, None, None, 0)]:
            if a > at:
                path = self.work / f"bss_{at:08x}.o"
                write_object(path, bytes(a - at), [(f"bss_{at:08x}", 0, "data")], align=min(at & -at, 32))
                texts.append(f"{path.name} (.text)")
                objects.append(path)
            if obj:
                texts.append(f"{obj} ({sec})")
            at = a + size
        return texts, objects

    # The link.

    def filler(self, m, pad):
        """Test aid (--pad): words between source files, a different number every time, so that
        nothing stays the same distance from anything else."""
        out, last, n = [], None, 0
        for p in m.pieces:
            if last is not None and p[4] != last and p[3] == "code" and not p[0] & 3 and n < pad:
                n += 1
                name = f"pad_{m.name}_{n}"
                path = self.work / f"{name}.o"
                write_object(path, b"\xde\xad\xbe\xef" * (1 + n * 7 % 5), [(name, 0, "data")])
                out.append((p[0], f"{name}.o (.text)", path))
            last = p[4]
        return out

    def link(self, args):
        objects = [self.prepare(o) for o in self.objects]
        chunks = self.write_rom_objects()
        lcf_mem, lcf = [], []
        keep = [p.stem for p in chunks]
        before = None
        for m in self.mods:
            origin = f"AFTER({before})" if m.follows else f"0x{m.run:08x}"
            lcf_mem.append(f"    {m.name.upper()} : ORIGIN = {origin}, LENGTH = 0")
            before = m.name.upper()
            pieces = [(p[0], 2 if p[3] == "new" else 1, p[1]) for p in m.pieces]
            for a, text, path in self.filler(m, args.pad):
                pieces.append((a, 0, text))
                chunks.append(path)
                keep.append(path.stem)
            lcf.append(f"    .{m.name} : {{")
            if m is self.mods[0]:
                lcf += [f"        {s} = 0x{a:08x};" for s, a in sorted(self.absolute.items(), key=lambda x: x[1])]
            lcf.append(f"        {m.start} = .;")
            lcf += [f"        {t}" for _, _, t in sorted(pieces, key=lambda p: p[:2])]
            if m.name == NEW_CODE[self.cpu]:
                lcf += [f"        . = ALIGN(4); {t}" for t in self.new_data]
            lcf += [f"        . = ALIGN({m.align});", f"        {m.end} = .;", f"    }} > {m.name.upper()}", ""]
            if m.bss:
                texts, made = self.write_bss_objects(m)
                if m.name == NEW_CODE[self.cpu]:
                    texts += [f". = ALIGN(4); {t}" for t in self.new_bss]
                chunks += made
                keep += [p.stem for p in made]
                before = m.name.upper() + "_BSS"
                lcf_mem.append(f"    {before} : ORIGIN = AFTER({m.name.upper()}), LENGTH = 0")
                lcf += [f"    .{m.name}_bss : {{"] + [f"        {t}" for t in texts]
                lcf += ["        . = ALIGN(4);", f"        {m.bss_end} = .;", f"    }} > {before}", ""]
        script, response = self.work / f"{self.cpu}.lcf", self.work / f"{self.cpu}.rsp"
        script.write_bytes("\n".join(["MEMORY {"] + lcf_mem + ["}", "", "FORCE_ACTIVE {",
                                    ",\n".join(f"    {k}" for k in keep), "}", "", "SECTIONS {"] + lcf + ["}"] + [""]).encode())
        response.write_bytes("".join(p.as_posix() + "\n" for p in objects + chunks).encode())

        linker = pathlib.Path(args.linker).resolve()
        exe = str(linker).replace("/", "\\") if os.name == "nt" else str(linker)
        cmd = [exe, "-proc", "arm946e" if self.cpu == "arm9" else "arm7tdmi", "-nostdlib", "-interworking",
               "-nodead", "-main", "_start", "-map", "-msgstyle", "gcc", "-o", self.out.as_posix(),
               script.as_posix(), "@" + response.as_posix()]
        if os.environ.get("MWCCARM_LAUNCHER"):
            cmd[:0] = os.environ["MWCCARM_LAUNCHER"].split()
        elif os.name != "nt":
            cmd.insert(0, "wine")
        if self.out.exists():
            self.out.unlink()
        env = dict(os.environ, LM_LICENSE_FILE=str(linker.parent.parent.parent / "license.dat"))
        r = subprocess.run(cmd, capture_output=True, text=True, errors="replace", env=env)
        text = (r.stdout + r.stderr).strip()
        if text:
            print(text)
        if r.returncode or not self.out.is_file():
            sys.exit(f"link: mwldarm failed ({r.returncode})")
        self.fill_in()
        self.report()

    def fill_in(self):
        """Write the addresses in the ROM data into the linked program."""
        e = Elf(self.out)
        raw = bytearray(e.raw)
        values = {n: (v, shndx) for n, v, _, bind, _, shndx in e.symbols() if bind and shndx}
        for chunk, at, name, off, thumb in self.pointers:
            base, shndx = values[chunk]
            sec = e.sections[shndx]
            struct.pack_into("<I", raw, sec[4] + base - sec[3] + at, (values[name][0] & ~1) + off | thumb)
        self.out.write_bytes(raw)

    def report(self):
        """Say what moved and what room is left; when nothing did, what differs from the ROM."""
        built = Built(self.out, self.cpu)
        moved = [m for m in self.mods if (built.size[m.name], built.bss[m.name]) != (m.size, m.bss)]
        for m in moved:
            extra = built.bss[m.name] - m.bss
            print(f"note: {self.cpu} {m.name} is {built.size[m.name] - m.size:+d} bytes against the original"
                  + (f", and {extra:+d} bytes of variables" if extra else ""))
        by_addr = sorted((r["addr"], n) for n, r in self.rows.items())
        for m in self.mods:
            top = built.run[m.name] + built.size[m.name] + built.bss[m.name]
            limit, what = LIMITS[self.cpu].get(m.name, (None, ""))
            if limit and top > limit:
                sys.exit(f"link: {self.cpu} {m.name} is {top - limit} bytes too big: it reaches 0x{top:08x}, "
                         f"into {what}")
            if limit and m in moved:
                print(f"      {limit - top} bytes left before {what}")
            if moved:
                continue
            new, old = built.part[m.name], self.original[m.name]
            diff = [i for i in range(m.size) if new[i] != old[i]]
            skip = range(self.params - m.addr, self.params - m.addr + 8)
            diff = [i for i in diff if i not in skip]
            if diff:
                a = m.addr + diff[0]
                owner = [n for x, n in by_addr if x <= a][-1:]
                print(f"note: {m.name}: {len(diff)} byte(s) differ from the ROM, first at 0x{a:08x} ({''.join(owner)})")


class Built:
    """A linked program: the parts of its image and the few numbers that depend on their sizes."""

    def __init__(self, path, cpu):
        self.cpu = cpu
        self.mods, params = read_layout(cpu)
        e = Elf(path)
        self.values = {n: v for n, v, _, bind, _, _ in e.symbols() if bind}
        index = {s[0]: i for i, s in enumerate(e.sections)}
        self.part, self.size, self.run, self.bss = {}, {}, {}, {}
        for m in self.mods:
            self.run[m.name] = self.values[m.start]
            self.size[m.name] = self.values[m.end] - self.values[m.start]
            self.bss[m.name] = self.values[m.bss_end] - self.values[m.end] if m.bss else 0
            body = e.data(index[m.name.upper()])
            self.part[m.name] = bytearray(body[:self.size[m.name]].ljust(self.size[m.name], b"\0"))
        self.params = params
        self.base = self.mods[0].addr

    def image(self):
        """The file the ROM holds: the parts end to end, then the list the start-up code copies
        them by: where to, how long, how many zeros behind."""
        total = sum(self.size.values())
        table = b"".join(struct.pack("<3I", self.run[m.name], self.size[m.name], self.bss[m.name]) for m in self.mods[1:])
        at = self.params_offset()
        struct.pack_into("<II", self.part[self.mods[0].name], at, self.base + total, self.base + total + len(table))
        return b"".join(self.part[m.name] for m in self.mods) + table

    def params_offset(self):
        rom = next(s for s, e in self.mods[0].rom if s <= self.params < e)
        return self.values[f"rom_{rom:08x}"] + self.params - rom - self.base


def crc16(data, crc=0xFFFF):
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = crc >> 1 ^ (0xA001 if crc & 1 else 0)
    return crc


def pack(args):
    """The ROM file: header, both programs and the rest of the base ROM, moved up as needed."""
    rom = read_rom(args.rom)
    arm9, arm7 = Built(args.arm9, "arm9"), Built(args.arm7, "arm7")
    image9, image7 = arm9.image(), arm7.image()
    if arm7.base + len(image7) > ARM7_LOAD_END:
        sys.exit(f"pack: the ARM7 image is {arm7.base + len(image7) - ARM7_LOAD_END} bytes too big to load")
    header = bytearray(rom[:0x4000])
    u32 = lambda at: struct.unpack_from("<I", header, at)[0]    # noqa: E731
    old9, old7 = rom_part(rom, "arm9"), rom_part(rom, "arm7")
    # Behind the ARM9 program: a marker, where in it the start-up parameters are, zero.
    footer = bytearray(rom[sum(old9):sum(old9) + 12])
    struct.pack_into("<I", footer, 4, arm9.params_offset())
    out = bytearray(header)

    def add(body, unit=0x200):
        out.extend(b"\xff" * (-len(out) % unit))
        at = len(out)
        out.extend(body)
        return at

    add(image9 + footer)
    struct.pack_into("<I", out, 0x2C, len(image9))
    struct.pack_into("<I", out, 0x30, add(image7))
    struct.pack_into("<I", out, 0x3C, len(image7))
    struct.pack_into("<I", out, 0x40, add(rom[u32(0x40):u32(0x40) + u32(0x44)]))    # file names
    struct.pack_into("<I", out, 0x48, add(rom[u32(0x48):u32(0x48) + u32(0x4C)]))    # file table
    struct.pack_into("<I", out, 0x68, add(rom[u32(0x68):u32(0x80)]))                # banner
    struct.pack_into("<I", out, 0x80, len(out))
    # Two debugger hooks: the ends of the start-up code's copy loops.
    struct.pack_into("<I", out, 0x70, arm9.values["_start_AutoloadDoneCallback"])
    struct.pack_into("<I", out, 0x74, arm7.values["do_autoload"] + 0x58)
    while 0x20000 << out[0x14] < len(out):
        out[0x14] += 1
    struct.pack_into("<H", out, 0x6C, crc16(out[0x4000:0x8000]))
    struct.pack_into("<H", out, 0x15E, crc16(out[:0x15E]))
    path = pathlib.Path(args.o)
    path.write_bytes(out)
    got = hashlib.sha1(out).hexdigest()
    if got == ROM_SHA1:
        print(f"{path}: OK, identical to the original ROM (SHA-1 {got})")
    else:
        print(f"{path}: built; different from the original ROM (SHA-1 {got})")
        if args.strict:
            sys.exit(1)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("rom")
    p.add_argument("rom")
    p.add_argument("--stamp")
    p = sub.add_parser("link")
    p.add_argument("--cpu", choices=("arm9", "arm7"), required=True)
    p.add_argument("--rom", required=True)
    p.add_argument("--linker", required=True)
    p.add_argument("--pad", type=int, default=0, metavar="N",
                   help="put filler in front of the first N source files of every part, to test that all of it moves")
    p.add_argument("-o", required=True)
    p.add_argument("objects", nargs="+")
    p = sub.add_parser("pack")
    p.add_argument("--rom", required=True)
    p.add_argument("--arm9", required=True)
    p.add_argument("--arm7", required=True)
    p.add_argument("-o", required=True)
    p.add_argument("--strict", action="store_true", help="fail unless the result is the original ROM")
    # @file: one argument per line, for command lines Windows would refuse
    argv = []
    for a in sys.argv[1:]:
        argv += pathlib.Path(a[1:]).read_text(encoding="utf-8").split() if a.startswith("@") else [a]
    args = ap.parse_args(argv)
    if args.cmd == "rom":
        read_rom(args.rom)
        if args.stamp:
            pathlib.Path(args.stamp).write_text("ok\n")
    elif args.cmd == "link":
        Linker(args).link(args)
    else:
        pack(args)


if __name__ == "__main__":
    main()
