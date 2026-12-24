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
- A loop that waits for an interrupt (`VSync(-1)`, the disc, the controller):
  `WAITS()` in it. Time passes with the rounds of translated loops, not of C's,
  and such a loop would never end.
- A local variable whose address is still used when the function is over (a
  command of the drive's, a sound that follows something): `KEPT`.
- The C library's names (`memcpy`, `strcmp`, `sprintf`...) are the host's.
  An assignment of a large structure is a call of `memcpy`.
- `u8` and `s16` arguments: take an `s32` and cast. The port's callers pass
  whole registers.
- A function's address that is stored or compared: `FN(8002E42C)`. Calls
  through pointers are ordinary C.
- A read through a pointer that is null in the game: `OR_RAM(p)`.
- What hand-written code finds in a register that nobody has set for it (`$s4` in func_80057738: what the main loop,
  far up, keeps there): once the function that has it is C, it is anything. `config/unset_regs.us.txt` puts it there.
  `func_80015524` does the same with `$t2`, which many functions change: `LEFT` (`include/text.h`). An address left in it
  is `LEFT_ADDRESS`, a negative number: the translated original has a positive one there, so a picture drawn right
  after differs by a column in each call, and the C is right.
- GTE commands: `include/gte.h` has its registers and commands (`func_800253D4` is the smallest example). The words of a
  matrix, a vector or two screen coordinates go there as they are, whole; `GTE_FLAG_CMD` only if FLAG is read after.
  Plain arithmetic is easier to read, and took a half to a ninth of the instructions in game_57738.c: but it
  leaves something else in the GTE's registers, and `tools/gte_live.py` lists who could read that. The GTE cuts numbers
  to 16 bits when they go in, and to -0x8000..0x7FFF in IR1 to IR3, not in MAC1 to MAC3.
- A function that hand-written code calls with a branch or a jump may have to keep every register (func_80052070 for
  func_800521C0, until that was C, too): C does not, and no check sees it. `show.py --who` lists such callers.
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
when it is read without having been set (but look who sets it: if it is the same
each time, the game counts on it: `include/text.h`); two arguments of a `synthetic
call` that overlap; a null or a garbage string in the host's string functions, or one longer than its buffer on the
stack; a voice's volume read from the SPU, which the first run has silenced; the fourth halfword of a place (`SVec.pad`), which the original copies from its stack; the GTE's input
registers after func_800844BC, func_800843B8 and func_8005D9AC, which load on behind their arrays; a trial that has
changed the original's own constants or jump tables (the C has its own). Everything else is one until explained.
`CFL=-DRV_SELF check.sh ...` compares the original with itself: what differs then
is the bench's (the hardware's state is not put back between the two runs). `the C meets an address of nothing (X at Y of the program)`:
`riscv32-esp-elf-addr2line -fe build/rv-bench/check.elf Y` is the line of C.

A build takes half a minute, a case one to three. Decompile ten or so
functions, then build and check them together; `NOBUILD=1` checks again
without a build.

`hw` in `native.us.txt` (put.py's section line) is for functions that must not
run twice: they start a transfer, wait for the hardware, or call something of
PSY-Q that does. They only get trials. `tools/show.py --native` compares the
arguments and results of `native.us.txt` with what the original reads and
gives. Setting registers of the SPU is not that.

In a trial the PSY-Q functions listed in `rv.h` (`RV_LIB`) do nothing, return
numbers, and their arguments are compared (`N writes to the hardware, the C's
..., other ones`: another call or argument); the SPU's and the disc's
registers take everything and answer something (`bench_main.c`), any other access
to the hardware ends it. Add what is missing there.

A function that goes on for frames (a menu's loop, the main loop, a movie) is `hw`, too, and no trial of it ends. Read it
twice, and compare whole games: one with it in C, one without its line in `native.us.txt` (`run.sh`, the cases' `F` lines;
not each of them is the same, as C takes other time).

`pairs.sh` plays all cases with two builds and compares pictures and sound. With `-DRV_SCRAMBLE` in one of them there is
nonsense in `$s0` to `$s7` whenever C calls something: a difference is a function that uses one without having set it.

`N=1000000 TRIALS=0` compares every call, for functions that run once a frame. `names.sh` has to run by hand after a
change of `config/unset_regs.us.txt`. A folder of the bench's that has a `card.mcd` from an earlier run plays another game.

What the game never turns on, or a trial's garbage never reaches, can be set:
`SET="8007788C.w=1 80086354.w=80086414" check.sh func_80010C80` puts these
values there in the trials (an address of RAM is made the host's). For what needs a
whole situation (a script, a saved game, somebody in a rare state) there can be many of them, up to 1000 groups:
`SETS=FILE TRIALS=200 check.sh ...`, a line of the file is a name and then such values, `0.w=801DA000 801DA000.w=5 ...`;
each group is tried as it is, then with changes, and a difference says which one it was. `8003ACA4:near` as its name:
only that function gets it, so one file does for all of them, and one game. A structure from a real game to
start from: the bench's `--ram` (bench_main.c) writes the RAM to a file. `IGNORE="800B7810"`: words that are not
compared, once it is proved that they are garbage in the original; `1F8001A8-1F8001C0`: a stretch of the scratchpad;
`gte`: what is left in the GTE's registers.
each group is tried as it is, then with changes, and a difference says which one it was. A structure from a real game to
start from: the bench's `--ram` (bench_main.c) writes the RAM to a file. For functions that nobody calls, `LATE=2200` with
it: their trials begin at that frame, not in the menus, where there is no level that such a structure could be in.
`IGNORE="800B7810 1F800270 gte20"`: words that are not compared, once it is proved that they are garbage in the original, or
that nobody reads them before they are set again: of RAM, the scratchpad, the GTE (as the differences number them).

`CFL="-DRV_SPEED -URV_COUNT" TRIALS=0 check.sh ...` says how many instructions a call takes, the original and the C (what
leads into both is in it: func_8005DA3C, a single load, tells how much that is).

A range of words is `1F800000-1F8003FC`; `gte:80052618` is all that function leaves in the GTE. Prove it with the whole game:
a build whose C fills those places with junk when it returns, against one that does not (`pairs.sh`).

`KEEP=64 TRIALS=0 CFL="-DRV_SPEED -URV_COUNT" check.sh func_80052618 A L1` keeps every 64th call, with the memory before it
and what the original makes of it (`build/rv-bench/check/A/keep.bin`). `replay.sh FILE...` runs these calls with the C as it is now:
a second for each file, without the game. Only for C that calls none of the game's functions that are still translated.
`DUMP=1` writes the memory of the first call that differs, for both scripts.

The translated original is not the original: where hand-written code keeps something in an address's top byte, or tests
it, it can be wrong itself (`config/ptr_sites.us.txt`). If the C and it differ and the C looks right, ask a third one: an
interpreter of the MIPS code at the PlayStation's addresses. Such an interpreter can make up calls, too: random arguments that
make sense (a view, a model, points), what it makes of them written as a `keep.bin`, and `replay.sh` compares thousands of
them in a minute, in every block (draw.c was compared that way).

A build without `RV_CHECK` leaves out the originals of what is C. If something is still needed there (a neighbor that is not
C), only a game without the check shows it: `pairs.sh`, or `run.sh`, before anything is called done.
