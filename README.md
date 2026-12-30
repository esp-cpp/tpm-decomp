# tpm-decomp

A decompilation of **Star Wars Episode I: The Phantom Menace** for the
PlayStation (Big Ape Productions / LucasArts, 1999), USA Rev 1
(`SLUS_008.84`).

Two goals, in this order:

1. a **matching** decompilation: C that compiles with the original compiler
   (PSY-Q 4.3's GCC 2.8.1) back to the byte-identical executable;
2. a **native port** of that C, built against
   [psyz](https://github.com/Xeeynamo/psyz) (a PlayStation SDK
   reimplementation with a software GPU) for the M5Stack Tab5 (ESP32-P4) in
   [tab5-emu](https://github.com/esp-cpp/tab5-emu) and the ESP32-S3-BOX in
   [esp-box-emu](https://github.com/esp-cpp/esp-box-emu), the way their Metal Gear
   Solid port runs [mgs_reversing](https://github.com/FoxdieTeam/mgs_reversing).

**The game runs**, natively, on the desktop, the Tab5 and the ESP32-S3-BOX. Its own
functions are C. What is left of the executable, Sony's libraries, comes from
your copy of the game, in one of three ways: see [recomp/](recomp/README.md).
On the desktop all of the executable becomes C, at build time, from `SLUS_008.84`; that
C is the game's code in another form and is never committed or distributed.
On the Tab5 the program translates the executable on your own disc image to
RISC-V machine code each time it starts, and on the box it interprets the
libraries, so there is nothing of the game in either program
and it can be shared; you need the disc. All of them are stopgaps: the aim is the
matching decompilation below, which can replace the translated code one
function at a time until the port builds entirely from hand-written source.
Contributions are very welcome.

https://github.com/user-attachments/assets/a1001e13-553d-4048-aa23-dba5409316e3

<p>
<img src="docs/images/tpm-conference.jpg" width="32%"> <img src="docs/images/tpm-corridor.jpg" width="32%"> <img src="docs/images/tpm-pause.jpg" width="32%">
</p>

On the M5Stack Tab5 (ESP32-P4, two 360 MHz RISC-V cores) it draws 25 to
30 frames a second in the levels against the game's 30, with sound, music, speech, the
full-motion movies and save states. On the ESP32-S3-BOX (two 240 MHz Xtensa
cores, 8 MB of PSRAM) it has all of that, too, with 20 to 29 drawn frames a
second in most levels. Either is one file for the SD card, `tpm.core`: see
[sdk/](sdk/README.md). The
decompilation below continues alongside it; decompiled functions can replace
translated ones one at a time.

Decompilation status: the executable is split (splat) and rebuilds byte-identical from
`INCLUDE_ASM` stubs; PSY-Q library functions are identified by signature; the
disc's file system is understood. The game is C: all of its 869
functions, each one checked against the original and read twice (what is left
are the PSY-Q libraries and `__start`). It does the
same, but does not compile to the same instructions yet, so it builds under
`NON_MATCHING` (the port build) only. The Tab5's build runs these functions in
place of the translated ones ([recomp/README.md](recomp/README.md)). See
[docs/LAYOUT.md](docs/LAYOUT.md) for everything known about the image and the
disc, and [docs/PLAN.md](docs/PLAN.md) for the road map.

## You need your own copy of the game

Nothing from the game is in this repository: no code, no data, no names
derived from the disc beyond what is needed to describe its layout. Bring your
own disc image.

## Building

```sh
tools/setup_toolchain.sh                 # venv, mips binutils, GCC 2.8.1, maspsx
python3 tools/extract_disc.py "<your disc>.bin" disc/   # ISO9660 -> files
cp disc/SLUS_008.84 disks/us/
make setup                               # split the executable
make                                     # rebuild and compare: "OK"
```

`make setup` regenerates `asm/` and, **only for files that do not exist yet**,
the `src/*.c` stubs: splat never overwrites C.

To find the PSY-Q functions again (after changing the split, say):

```sh
git clone https://github.com/lab313ru/psx_psyq_signatures /tmp/sigs
tools/psyq_match.py disks/us/SLUS_008.84 /tmp/sigs --union --symbols config/symbols.psyq.us.txt
```

## Decompiling a function

1. pick an `INCLUDE_ASM` line in `src/*.c`; `tools/show.py <func>` shows it as
   pseudo-C, short enough to read a whole subsystem at once (the asm is in
   `asm/us/nonmatchings/<file>/<func>.s`);
2. write the C. [docs/DECOMPILING.md](docs/DECOMPILING.md) is how, for one
   function or a file of them, and how it is checked against the original;
3. `make` must still print `OK`. `tools/fdiff.py <func>` shows the built
   function against the original, instruction by instruction. If it does not
   match, the C stays guarded: `#ifndef NON_MATCHING` / `INCLUDE_ASM(...)` /
   `#else` / C / `#endif` (`tools/put.py` does that). The port builds with
   `NON_MATCHING`; correct C is what it needs.

Renaming a function: add it to `config/symbols.us.txt`, rename its
`INCLUDE_ASM` line in `src/`, then `rm -rf asm && make setup` (splat files
the asm of functions it does not see in an `INCLUDE_ASM` under
`asm/us/matchings/`).

## Tools

| | |
|---|---|
| `tools/extract_disc.py` | list / extract the ISO9660 files of a raw `.bin`, all or the ones named (Form 2 files as raw 2336-byte sectors) |
| `tools/tpm_files.py` | the game's own file table: list / extract `FILE.000` by name |
| `tools/psyq_match.py` | find PSY-Q library objects by signature, write splat symbols |
| `tools/gte_words.py` | post-split pass: GTE commands as raw `.word`s (their encodings are not all canonical) |
| `tools/setup_toolchain.sh` | fetch / build the toolchain |
| `tools/fdiff.py` | one function of the build against the original, instruction by instruction |
| `tools/show.py` | a function of the original as compact pseudo-C, to read |
| `tools/put.py` | decompiled functions into their places in `src/` |
| `tools/recomp.py` | the static recompiler (see [recomp/](recomp/README.md)) |
| `tools/rv_config.py` | the addresses the RISC-V translator needs (`recomp/rv/rv_config_us.h`) |
| `tools/rv_syms.py` | the game's names for decompiled C that runs with it (`recomp/rv/rv_syms_us.S`) |

## License

MIT (see [LICENSE](LICENSE)) for the code in this repository. The game
itself is not covered: it stays the property of its owners and is not here.

## Credits

splat / spimdisasm / rabbitizer (decompals, ethteck, AngheloAlf), maspsx
(mkst), old-gcc (decompals), psx_psyq_signatures (lab313ru), and the
OpenPhantom project's work on the PC version.
