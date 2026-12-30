# Nintendo DS Firmware / PictoChat Decompilation (ndsDecomp)

A from-scratch decompilation (decomp) of **PictoChat**, targeting the
standalone DSi system title (`assets/pictochat.nds`), into matching C.
Started as an attempt to decompile PictoChat directly out of the original DS
firmware chip; that investigation is preserved as real, verified work (see
[notes/firmware-investigation.md](notes/firmware-investigation.md)) but is no
longer the critical path, once a genuine, unencrypted copy of PictoChat
turned up as a DSi system utility.

## Status

<!-- progress:start -->
**2165 / 2165 functions matched (100.0%)**  `[####################]`
235796 / 235796 bytes (100.0%)

**2165 / 2165 functions named (100.0%)**  `[####################]`
235796 / 235796 bytes (100.0%) under a real name in config/**/symbols.txt
<!-- progress:end -->

(regenerate with `python tools/progress.py --write-readme`; needs a local
`extracted/` - see Setup below. The total is Ghidra's current function count,
not a precise figure - see [notes/pictochat-layout.md](notes/pictochat-layout.md).)

See [CONTRIBUTING.md](CONTRIBUTING.md) for the matching workflow and
[notes/tooling.md](notes/tooling.md) for the tooling that helps with it.

## Building the ROM

The build compiles every source file, links it with the original linker and
puts out `build/pictochat.nds`, byte-for-byte identical to the original.

You need:

- **your own PictoChat dump** at `assets/pictochat.nds` - the build takes the
  graphics, text, sound and other data from it, and stops if it is missing or
  a different version (SHA-1 `434735c1abf25fcf1c7355b83381d69f9f40f108`). See
  [notes/dumping-pictochat.md](notes/dumping-pictochat.md);
- **mwccarm and mwldarm 2.0/sp2p2** under `tools/mwccarm/` (see
  [notes/setup-mwccarm.md](notes/setup-mwccarm.md)), or `MWCCARM_DIR` set to
  where they are;
- Python 3 (no packages) and [ninja](https://ninja-build.org/). In MSYS2, both
  from the MINGW64 shell: `pacman -S mingw-w64-x86_64-python
  mingw-w64-x86_64-ninja`. Outside Windows also wine, or another launcher named
  in `MWCCARM_LAUNCHER`.

```
python configure.py
ninja                 # -> build/pictochat.nds
```

Run `configure.py` again after adding, removing or renaming a source file.
`python configure.py --no-rom` sets up a build that only compiles.

What comes from the ROM is listed by address in `config/<cpu>/link_layout.txt`:
data, and the small stubs the original linker made for calls between ARM and
Thumb code. Every function comes from `src/`.

### Changing the code

Functions can grow, shrink and be added on both CPUs. Everything behind them
moves, and every reference follows. `ninja` then says how much bigger each part
got and how much room is left, and the ROM no longer matches the original.
Unchanged code has room for about 115 KB more on the ARM9 (the app) and 26 KB
more in the main part of the ARM7 (wireless); the ARM7 code in WRAM shares about
33 KB with the ARM7 heap.

- A name in `src/` that ends in an address, like `G_0238ede0` or
  `FUN_037c5a18`, says where something is in the *original*. The link turns it
  into a real reference to that thing, so it stays right when the thing moves.
  Do not type such an address as a number: numbers cannot follow.
- New functions, files, tables and variables need no entry anywhere. Put a new
  file in `src/arm9/` or `src/arm7/` and run `configure.py`; `ninja` lists what
  it added. (The checks in `tools/` are for matching the original and complain
  about functions it does not have.)
- On the ARM7, call a function by its real name in new code. The address names
  there are as seen from the original caller.
- The data taken from the ROM keeps its size. To change it, move the table into
  `src/` and replace its `rom` range by a `data` line.
- `_ll_mod` and `_ull_mod` jump into the function behind them by distance; keep
  the functions of `ll_mod.c` and `ll_div.c` as they are.

`ninja build/pictochat-moved.nds` builds the same program with filler between
the source files, so that nothing is where it was. It is a test of the above and
has to behave exactly like `build/pictochat.nds`.

## What "matching" means

The goal is source code that, when compiled with the original toolchain,
produces a binary byte-for-byte identical to the real PictoChat binary. This
is the same standard `sm64ds-decomp` and the wider decomp community hold to.
Every matched function is checked against the real binary with
`tools/match.py`, so the source is known to be correct, not just plausible.

## Legal and scope

This repo contains only original work: the tooling, the hand-written C, and
the notes. It contains no firmware dump, no ROM, and no extracted Nintendo
assets - those are read locally from your own dumps and are git-ignored.
Never commit anything derived from `assets/`. `assets/pictochat.nds` has to
be dumped from your own Nintendo DSi - see
[notes/dumping-pictochat.md](notes/dumping-pictochat.md).

## Setup

You supply your own PictoChat title and ARM7 BIOS dump (both git-ignored
under `assets/pictochat.nds` and `assets/bios7.bin` - see
[notes/dumping-pictochat.md](notes/dumping-pictochat.md); no firmware dump
needed unless you're picking up the separate, parked firmware investigation).
This repo already has a verified `mwccarm` toolchain checked out
(see [notes/setup-mwccarm.md](notes/setup-mwccarm.md) - no Discord round-trip
needed unless you're starting fresh on a new machine).

Building only needs the dump. The matching tools also use the BIOS and
`extracted/`:

```
pip install ndspy capstone pyelftools pyghidra
python tools/extract_pictochat.py    # -> extracted/ (git-ignored)
```

See [CONTRIBUTING.md](CONTRIBUTING.md) for the full matching workflow and
[notes/tooling.md](notes/tooling.md) for the free-match tools, `m2c`, and
decomp-permuter setup (`pip install toml pcpp pycparser`, plus
`git clone https://github.com/matt-kempster/m2c vendor/m2c` and
`git clone https://github.com/simonlindholm/decomp-permuter vendor/decomp-permuter` -
both optional, `vendor/` is git-ignored).

## Project layout

```
assets/            your own dumps: pictochat.nds + bios7.bin required, firmware.bin/bios9.bin only for the parked firmware investigation - gitignored
extracted/         unpacked binaries, derived from assets/ - gitignored
ghidra_project/    Ghidra analysis database - gitignored, see notes/ghidra-setup.md
vendor/            cloned third-party tools (m2c, decomp-permuter) - gitignored, see notes/tooling.md
src/arm9/ src/arm7/  matched C, one function per file - THE actual deliverable; each function
                   is named exactly as its config/<cpu>/symbols.txt row (no address line)
tools/             extraction, matching, free-match, and permuter-bridge tooling
notes/             setup docs, the memory-layout writeup, the tooling reference
config/            per-module symbol/relocation config (dsd-format; see notes/pictochat-layout.md)
progress/          local match ledger (gitignored - see tools/ledger.py)
CLAIMS.md          how to avoid duplicating another contributor's work
```

## How matching works

Compile a candidate with `mwccarm`, then compare the result to PictoChat's
real binary byte-for-byte, relocation-aware (`tools/match.py`). Nothing
counts as matched until that check passes.

The compiler flags follow `sm64ds-decomp`'s for the same compiler family:

```
-O4,p -enum int -lang c99 -char signed -interworking -thumb -proc arm946e -gccext,on -msgstyle gcc -DSDK_ARM9
```

but the **version** is a different story: `sm64ds-decomp` pinned `1.2/sp2p3`
for a 2004 NTR-SDK game. This project is pinned to the **`2.0/*` family**,
with `2.0/sp1` as `tools/match.py`'s canonical build. That pin is settled by
byte evidence, not by release dates: three banked functions match under
`2.0/*` and are structurally impossible under `dsi/*`, none match under
`dsi/*` only, and `2.0/base` is separately ruled out by five more. The
earlier `dsi/1.3` guess came from the DSi launch window and the `dsi/` builds'
2009 copyright dates, and was never verified by a match. See
[notes/setup-mwccarm.md](notes/setup-mwccarm.md) for the full record -
**do not restore a `dsi/` pin without new byte evidence.**

## PictoChat's real layout

PictoChat's ARM9 side isn't one flat binary - it's a tiny crt0 stub plus a
separate ~300KB application module loaded to a different RAM address, plus a
couple of small extras. Read
[notes/pictochat-layout.md](notes/pictochat-layout.md) before assuming an
address maps where you'd expect.

## Credits

Toolchain and conventions adapted from
[tangosdev/sm64ds-decomp](https://github.com/tangosdev/sm64ds-decomp) - same
compiler family, same matching standard, same overall shape of project. The
`dsd` toolkit is [AetiasHax/ds-decomp](https://github.com/AetiasHax/ds-decomp).
KEY1 encryption details are from GBATEK
(https://problemkaputt.de/gbatek.htm) and cross-checked against the real
`bios7.bin` disassembly from
[PikalaxALT/ndsbios](https://github.com/PikalaxALT/ndsbios).

## License

The original work in this repo (the C, the tooling, the notes) is released
under the MIT License, see [LICENSE](LICENSE). This applies only to that
original work and grants no rights to any Nintendo material, which is not
present here.
