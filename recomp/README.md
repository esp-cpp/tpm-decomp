# recomp: the game as C, now

The decompilation will take a long time. This directory gets the game
running natively in the meantime: `tools/recomp.py` translates the whole
executable (MIPS R3000A) into C, mechanically, and the runtime here is the
PlayStation around it. Decompiled functions can replace recompiled ones one
at a time later; the runtime stays.

Nothing generated is committed: the C is derived from the game, so it is
produced at build time from your own `SLUS_008.84` (and, for the movie
player overlay, your disc image).

On the ESP32-P4 the game's code is made another way: [rv/](#the-translator-rv)
translates the executable on the player's disc straight to RISC-V machine
code when the game starts. A program built with it has nothing of the game in
it, so it can be shared. The C is the reference it is checked against, and
what the desktop runs.

## The recompiler (`tools/recomp.py`)

- **Functions**: the split's entry points (`config/recomp_entries.us.txt`,
  addresses only), the PSY-Q symbols, every `jal` target, and every return
  point of a call to the BIOS `setjmp` stub (the kernel "longjmps" back there
  on an interrupt). Code is what is *reachable* from those: tables and strings
  that sit in `.text` stay data. Where code branches into the middle of a
  neighbour (a mis-split, or hand-written asm sharing tails) the two become
  one C function with several entry points.
- **Instructions**: registers are C locals, written back to `g_cpu` around
  calls and returns. Branch delay slots and the R3000's load delay slot are
  honoured; `jr $ra` returns, other `jr`/`jalr` go through a switch over the
  function's address-taken labels or the runtime's dispatcher. GTE
  instructions call psyz's software GTE.
- **Memory accesses**: each load and store checks where its address lands
  (RAM, else the scratchpad, else I/O). A value flow over each function (a
  few constants or an unsigned range per register, following the C the
  recompiler writes) proves the accesses that always reach the scratchpad,
  and those skip the check (`LWk`, ...; `RT_DEBUG` builds verify the proof).
  A local call's `jr $ra` goes back only to the return sites of the calls
  whose entry reaches it (anything else reaches `rt_jump_ra`, which reports
  it). `--no-value-flow` turns it off for comparisons.
- **GTE FLAG**: every command rewrites FLAG, and TPM reads it once (right
  after `RotTransPers`' RTPS). When every read has a command before it on
  each path inside its function, a command none of them is reachable from
  leaves FLAG alone (`GTE_CMDNF`), and what only fed it is not computed.
- **Time**: every loop back-edge counts down a budget; at zero the runtime
  advances its clock, runs the hardware (vblank, CD, SPU) and takes
  interrupts there.
- **SPU in a task**: the runtime picks every mixing chunk (64 frames or
  more) on the game's thread, at the same emulated times, and hands it to the
  platform's worker (`plat_spu_async`; on the board a task on the game's own
  core, over the game's); it waits for the chunk only before
  touching the SPU again (a register access, a transfer, a pause). The output
  is the same wherever it is mixed; a chunk's SPU interrupts are delivered at
  that next wait. Movies mix in place (their XA ring is not shared).
- **GPU lists on another core**: a linked-list DMA that starts in one of
  the ordering tables the game clears (DMA6) goes to the platform's walker
  (`plat_list_async`) unwalked, with a marker in the GPU queue where its
  packets belong; the GPU worker draws them from the walker's buffer. The
  game waits for a walk only when it clears that list's table again (a
  vblank of game time later in TPM; a walk takes ~3 ms on the board), before
  a transfer into RAM that writes a page walked packets were in, and before a
  VRAM read. Lists outside the tables (a packet rewritten at once) are walked
  in place. The drawing is the same (host: every dumped frame, with and
  without `RT_MOVIES=0`).
- **GPU lists front to back** (`rt_gpu_set_front_to_back(1)`, off unless a
  platform asks for it): the console draws a list back to front, and in play a
  third of its pixels are covered again (two thirds in some levels). A walked
  list is known as a whole, so the worker goes through it from the last primitive to the first and draws
  opaque ones only where nothing nearer has been (a bit a pixel); blended ones
  come after them, in the list's order, on what was not covered at their turn.
  The picture is the same to the last bit, for less than half of the
  instructions (48 recordings of play from all levels: 9.6 million a frame
  become 3.7). The order stays the list's where it has to: a primitive that
  reads the area it draws to, areas larger than 320 x 256, the mask bit, and
  what comes outside the lists. It also does where fewer than 16 primitives are
  drawn at a time, and in rows whose blended primitives need more memory than is
  set aside for them. It is psyz's `soft_front.inc.c`; `rt_gpu.c`
  collects the primitives. With `RT_FRONT_CHECK` defined every batch of 16 and
  more is drawn both ways and compared (`rv/bench`, `--front`: all its cases).
  What is made of a texture page once is not in the numbers above, and a
  replay's warm-up leaves it out, too: its texels unpacked (70 thousand
  instructions), and for a texture with holes how far each one is from the next
  texel (0.5 to 0.95 million). In the game that is one page a frame at most,
  after a level's start, and not in frames of many small batches (a wipe).
  With a helper (`rt_gpu_set_helper(1)`, a task that runs `rt_gpu_helper` on
  the other core, below the game's thread) a list is drawn in bands of 16 rows
  that the worker and the helper take from both ends, so the drawing gets what
  the game leaves idle. Bands need nothing of each other; about 8 % more work
  is done, as what lies over a border is set up on both sides. The bench tries
  it on a second hart (`--hart`), and as if on a second core that has only a
  part of its time for it, which also tells what a list takes then (`--helper`).
- **Overlays**: with `--disc`, `FMV.CPE` (the movie player, loaded at
  `0x80160000`) is pulled out of `FILE.000` through the game's own file table
  and recompiled too.
- **HLE**: `hle.us.txt` lists functions replaced by native code
  (`runtime/rt_hle.c`): the BIOS patches, libmcrd (on a card image file, psyz's `mcd`), the
  movie player's play function (`runtime/rt_movie.c`: the movies natively,
  see below), and a wrapper on `PadInitDirect`.
- **Movies**: the overlay streams STR files through libcd's ring, which
  holds one frame: the game only keeps up at the hardware's exact pace. So
  its play function is replaced: the movie's sectors are read at double
  speed in emulated time, each frame is decoded natively (`rt_mdec.c`: its
  variable-length codes, the MDEC's tables and IDCT, only the lines that are
  shown) into VRAM, and the XA
  audio sectors are decoded into the SPU's CD input. Start or Cross skips;
  `RT_MOVIES=0` (or `rt_set_movies(0)`) skips them all, as the overlay's
  absence (no `--disc`) does.

## The translator (`rv/`)

`rv_xlate.c` turns the executable (and `FMV.CPE`) into RV32IMC code in
memory, in about a second on the ESP32-P4: 583 KB, where the C compiles to
2.9 MB. It runs faster than the C there (a minute of the game, unpaced: 48.5 s,
and 54.3 s with the C).

- **Registers**: a guest register has the same host register everywhere, so
  calls and returns move nothing: a guest call is one instruction. The ones
  left over live in memory. `$ra` holds host addresses. The big renderer
  (`0x80052618`) has an assignment of its own, with gates in and out.
- **Memory**: the game's pointers are the host's. Guest RAM is at a multiple
  of 2 MB of the host's addresses, the constants of the code become them as
  it is translated, and the words of the data when it is loaded. An access
  uses its register as it is, after one branch for a pointer that may be
  something else (null, a hardware register): the interpreter goes on from
  there. The hardware's registers are calls into the runtime
  (`config/io_sites.us.txt`).
- **24-bit addresses**: the game counts on RAM's addresses fitting 24 bits (it
  keeps types and packet lengths over them) and on KSEG0's top bit (it tells
  addresses from colours by it, and marks near and far with it). The
  instructions where that shows are listed in `config/ptr_sites.us.txt`, each
  with what it does instead.
- **Dead values**: a flow over all the code tells which registers may still be
  read; what nothing reads is not stored.
- **The rest** (rare instructions, code entered where nothing was expected) is
  an interpreter's, `rv_rt.c`, which has the runtime's side too: calls
  through pointers, the replaced functions, the start.
- **`rv_config_us.h`**: addresses only (function starts, code reached through
  pointers, ...), made by `tools/rv_config.py` from the recompiler's analysis.
- **Time** passes as in the C (the same budget at the same loops), so a run is
  the same frame by frame. `rv/bench/` runs both on QEMU (`build.sh`,
  `cmp.sh`) at the board's addresses, with nothing at the PlayStation's, and
  compares VRAM and the sound every few frames; `ramdiff.py` compares memory,
  pointer for pointer. `RV_STRICT` reports pointers that are still the
  PlayStation's, and with `--interp 80010000 80180000` every instruction that
  looks at a pointer's top byte.

A platform builds `runtime/`, `rv/*.c`, `rv/*.S`, the game's `src/*.c` (below)
and psyz's sources with `RT_RV`, and gives `plat_code_sync`. `rv_mem.c` (the
code) and guest RAM (`g_ram`, in `rv_syms_us.S`) go outside the statics its
save states hold; RAM is a part of its own in them, and `rt_code_id()` tells
one translation from another. `g_ram` has to be in the first 4 MB of a 16 MB
stretch, the statics in the first 8 (it is checked at the start).

## The interpreter (`rv/rv_in.c`)

For a processor that the translator has no code for, or that has no room for its
result (1 MB with the tables), as the ESP32-S3: the build with `RV_INTERP`. The
game's functions are C there as well, and the 93 KB that are left, Sony's
libraries and the start, are interpreted. They take 3 to 4 % of the time.

It is the translated game's model in all else: the game's pointers are the
host's, and time passes at the same places, so a run is the same, frame by
frame (`rv/bench/build.sh in` builds it for QEMU).

- **The copy**: what is interpreted is copied out of guest RAM at the start, with
  addresses made the host's and calls already looked up.
- **C to the libraries**: a function's first two words in guest RAM are for the C
  that calls it. On RISC-V they are a jump. An ESP32-S3 cannot run code from
  data memory, so each name is a small stub (`rv_syms_us.S`), and a call through
  a pointer looks where it leads (`rv_in_calls.h`, a macro in the place of the
  instruction).
- **Guest RAM** has to be in the first 4 MB of 16. The ESP32-S3's heap is not, so
  the platform has the MMU show it there: at `0x3D000000`
  (`emu::sdk::memory::map_at`).
- **Division by 0** is an exception on an ESP32-S3. The game does it now and then,
  and goes on with what comes out: `rv_in_calls.h` gives what the ESP32-P4 does.

## Decompiled functions in the translated game

`native.us.txt` lists functions of `src/` that run in place of the translated
ones. They are compiled as they are, with `TPM_PORT` and `NON_MATCHING`
(`INCLUDE_ASM` is nothing there): the game's structures are where the C looks
for them, since its pointers are the host's.

- `tools/rv_syms.py` makes `rv/rv_syms_us.S`: the game's variables, and its
  functions that are still translated, as places in guest RAM.
- A call from translated code to C, or back, is a few moves (the arguments,
  up to twelve; results and the registers a function keeps are the same
  ones), so C can replace a function in the middle of anything.
- **Pointers to functions**: the game's are the functions' addresses in guest
  RAM. Nothing runs the MIPS code there any more, so the first two words of
  each function are a jump into its translation: C calls such a pointer as it
  is. Where C stores or compares a function's address, that is `FN(8002E42C)`
  (`include/include_asm.h`). Not the hand-written code's functions, which have
  tables between them; C calls those by name only.

How to add one, and how it is checked against the original:
[docs/DECOMPILING.md](../docs/DECOMPILING.md). `rv/bench/check.sh` runs the
game on QEMU, in all its levels: each call of a decompiled function is run in
C and as the original from the same memory (`bench/check.c`), and again in
trials with other values, in the CPU's user mode with only the game's memory
to write to. It tells which blocks of the original were never compared.

## The runtime (`runtime/`)

| file | |
|---|---|
| `recomp_rt.h` | what generated code sees: `g_cpu`, memory accessors, `DIV`, hooks |
| `rt_core.c` | dispatch, traps, COP0, interrupt delivery (`HookEntryInt` / `ReturnFromException`), the clock, boot |
| `rt_bios.c` | the A0/B0/C0 calls: C library, heap, kernel events, printf |
| `rt_hw.c` | I/O space: interrupt controller, DMA, root counters, SPU (psyz's register-level emulator), SIO stand-in |
| `rt_mdec.c` | the MDEC: commands, tables, run-length decoding, IDCT, YUV to 15/24-bit macroblocks, DMA0/1; the movies' own decoder, from the bitstream to pixels |
| `rt_movie.c` | the movies natively (above), XA-ADPCM decoding into the SPU's CD input |
| `rt_gpu.c` | GP0/GP1 ports, VRAM transfers, display state, in front of psyz's software rasterizer |
| `rt_cdrom.c` | the CD-ROM controller over a raw `.bin` (commands, INT1-5, data FIFO, XA audio sectors skipped) |
| `rt_hle.c` | the native replacements, and the pad buffers filled every vblank |
| `rt_platform.h` | what a platform provides (sectors, vblank, pads, audio, time, memory) and gets |

The platforms: `host/main.c` (headless desktop runner) and [../sdk](../sdk/README.md)
(the core for the M5Stack Tab5 and the ESP32-S3-BOX).

## The desktop runner

```sh
git submodule update --init recomp/psyz
make -C recomp DISC="<your disc>.bin"          # -> build/recomp/tpm-host
build/recomp/tpm-host disks/us/SLUS_008.84 "<your disc>.bin" \
    --frames 1800 --dump out/ --every 60 --wav out/audio.wav \
    --press 300:cross --press 600:cross --press 900:start
```

It runs in emulated time (as fast as the host can, deterministic), writes
the display as PNGs and the SPU's output as a WAV, and presses buttons on
cue (`RT_SPU_THREAD=1` mixes on a thread, as the board does in a task on
the game's core; the output is the same; with `--async-gpu`, `RT_LIST_THREAD=1` walks
the GPU's lists on a thread, as the board does, and prints its time at the
end). The default build keeps a shadow call stack (`DEBUG=1`): fatal errors
print the guest call chain, `RT_TRACE=1` logs CD / DMA / interrupt traffic,
`RT_WATCH=<addr>` logs every store to one word.

## Status

Boots through the memory-card notice, the loading screens and the level
intro into the first level (Trade Federation ship), in 3D: on the desktop
(~1100 fps, release build) and on the M5Stack Tab5 (ESP32-P4, 25 to 30 fps of
the game's 30, with the GPU on the second core; see tab5-emu's
`components/tpm/README.md`), with sound, music, speech and the movies.

The emulated timeline is deterministic (emulated time advances with the work
done; real-time mode only throttles), so the same `--press` script gives the
same frames on every machine: `--gpu-trace N` on the desktop and the board's
GPU trace can be diffed line by line.

Not yet: root-counter interrupts. (XA audio outside the
movies: TPM streams none.)

Runner options: `--realtime` (pace to the wall clock), `--async-gpu` (the
GPU's command stream on a second thread, as on the board), `--front` (its
lists front to back), `--gpu-trace N`,
`--memcard FILE` (a memory card: a raw 128 KB image as PC emulators use,
made if missing; without it the ports are empty). The menus read the pad
slowly: `RT_PRESS_HOLD=20` holds each press for 20 vblanks instead of 10.
