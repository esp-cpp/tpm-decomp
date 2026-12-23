# Decompiling a batch of functions

How a stretch of the game becomes C that is known to be right. What the parts
are is in [recomp/README.md](../recomp/README.md).

```sh
export DISC="<your disc>.bin"      # and riscv32-esp-elf-gcc, qemu-system-riscv32 in PATH
tools/show.py @src/effects.c       # what is not decompiled yet in a file, as pseudo-C
tools/put.py build/effects1.c      # your C into its places (sections "//@ name args [v] [hw]", see put.py)
recomp/rv/names.sh                 # compiles src/, makes the names and the configuration for what runs
recomp/rv/bench/check.sh func_80020B40 func_80020798 ...   # against the original
```

## What counts

1. **It does the same**: every store, every call with its arguments, the
   result, in every branch. Orders of calls and of stores that overlap matter;
   orders of loads mostly do not.
2. **It reads like the game's source**: structures with field names, loops,
   `for`/`while`/`switch`, no gotos where there were none, no `*(s32*)(p + 8)`.
   Name what you understand (fields, constants, enums), leave `unk1C` for what
   you do not, and say in a line over a function what it is for. No guesses
   stated as facts. Functions keep their `func_XXXXXXXX` names.
3. It need not match instruction by instruction (the original stays in the
   matching build), but it has to compile with GCC 2.8.1 later: C89 with
   declarations at the start of a block, no `//` comments. In `src/` only
   `inline`, designated initializers and `_Static_assert` behind the macros of
   `game.h` are too new.

## Reading `tools/show.py`

`p->h1E` is the `s16` at `p + 0x1E`: `w` s32, `h`/`hu` s16/u16, `b`/`bu`
s8/u8. `D_800B6AD4.w` is a variable, `D_80077A5A[v1*12].h` a table with the
index in bytes. `<u` compares unsigned, `>>>` shifts unsigned. `cond` is a
condition from before the branch's delay slot. `sp->w10..` before a call are
its 5th argument and on; in the function itself those are at frame + 16.
`_` is an argument the function does not read. Where a value is still in a
register after a call that does not return it, or arguments look odd, look at
`--asm`: the tool guesses from what callers use, and it does not follow the
jump tables of hand-written code.

Things that are not what they look like:

- `(x << 16) >> 16` is a `(s16)`, `* 0x88888889` with shifts a division by a
  constant, `(v < 0 ? v + 7 : v) >> 3` is `v / 8`, and `v - (v / 8) * 8` `% 8`.
- A loop's test at the top may be gone, when the first round is certain.
- `memcpy`s of structures are runs of `lw`/`sw` (`lwl`/`lwr` if not aligned):
  an assignment of the structure.
- `v0` after a function's end is only a result if a caller uses it. A path
  that returns nothing then returns what was in the register: return 0.

## The port's pointers

Pointers are the host's addresses, and work in C as they are. What needs care
(`include/game.h`, `include/include_asm.h`):

- `p & 0xFFFFFF`: an address kept in 24 bits: `ADDR24(word)` (null stays null).
- `p & 0xFFFFFF | n << 24`: a word of a packet list: `TAG(n, p)`.
- `SPAD(0x10)`, `0x1F800010`: the scratchpad: `SCRATCH(0x10)`.
- A function's address that is stored or compared: `FN(8002E42C)`. Calls
  through pointers are ordinary C.
- A read through a pointer that is null in the game: `OR_RAM(p)`.
- A test of an address's top bit (an address or a number?): ask for bit 30
  there (`RT`'s are at 0x4A000000), and say so.

Types several files use are in `include/` (`game.h`, `snd.h`, `file.h`), those
of one file in that file, before the first function that needs them. `AT(Type,
field, 0x64)` and `SIZE(Type, 0x34)` check offsets: use them on every structure
with holes. A function of another file is declared where it is used, unless it
is in a header. Unused arguments stay: calls count them. `rand()` is the BIOS's.

## Checking

`check.sh` plays the game in the cases that call your functions most, runs
each call twice, C and original, from the same memory, and compares all of
RAM, the scratchpad, the result, the GTE's registers, `rand()`'s state, the
writes to the hardware and what the runtime is asked for (`MemCard*`, `VSync`,
the BIOS). Then the **trials**: the original is traced, and what it reads is
changed so that its comparisons come out another way; an input that reaches
something new is the start for others. What it writes, and what lies next to
what it touches, is something else before, so that a store or a load too many
or too few shows. Functions that the game does not call there get arguments
that others had. It prints

- what differs: the address, the original's value, the C's, the value before;
  with `changed ...`: a trial, and what was changed for it;
- how many trials did not count, because the original itself met something
  that does not happen in the game (an address of nothing, no end);
- `reads through null in trials at ...`: the original can do that (it reads
  the start of RAM). If the game does it, the C needs `OR_RAM`;
- `N of M blocks; not: 20834 ...`: the blocks of the original (addresses
  without 0x800) that were never compared. `TRIALS=60 CASES=6` gets further.

**The check does not find everything.** It is good at what one or two changes
bring out, and blind to what takes three at once: freeing a block of the heap
whose neighbour is the first one was wrong through thousands of trials. So
every function is read a second time, best by somebody who did not write it:
the instructions first (`--asm`), what each branch does, then the C. Mistakes
that were found that way: a condition the wrong way round (a branch *skips*
when it holds), a test of the wrong one of two related values, a value cut to
`s16` too early, a `s8` that is a `u8`. And read what was never compared twice.

Differences that are not mistakes: a result that is garbage in the original on
some path (`result 4A2B0000, the C's 00000000`); an uninitialised part of a
structure copied from the original's stack; what a register happened to have
when hand-written code reads it without need; two arguments of a `synthetic
call` that overlap. Everything else is one until explained. `the C meets an address of nothing (X at Y of the program)`:
`riscv32-esp-elf-addr2line -fe build/rv-bench/check.elf Y` is the line of C.

A build takes half a minute, a case one to three. Decompile ten or so
functions, then build and check them together; `NOBUILD=1` checks again
without a build.

`hw` in `native.us.txt` (put.py's section line) is for functions that must not
run twice: they start a transfer, wait for the hardware, or call something of
PSY-Q that does. They only get trials. `tools/show.py --native` compares the
arguments and results of `native.us.txt` with what the original reads and
gives. Setting registers of the SPU is not that.
