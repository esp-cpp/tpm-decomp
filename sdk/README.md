# The Phantom Menace as an emulator-SDK core

One file for the SD card, `tpm.core`, for the firmwares of
[tab5-emu](https://github.com/esp-cpp/tab5-emu) (ESP32-P4) and
[esp-box-emu](https://github.com/esp-cpp/esp-box-emu) (ESP32-S3-BOX). There is
nothing of the game's disc in it: the game's own functions are the C of
[../src](../src), and Sony's libraries are read from the player's disc image when
the game starts. On an ESP32-P4 they are translated to machine code, on an
ESP32-S3 interpreted ([../recomp](../recomp/README.md)).

## Building

The firmwares build it with their other cores. By itself:

```sh
cmake -S sdk -B build-sdk -G Ninja -DEMU_SDK_DIR=<emu-sdk> -DEMU_SDK_ESPP_DIR=<espp> \
      -DTPM_PSYZ=<psyz> -DMGS_SDK=<mgs_reversing>/sdk \
      -DCMAKE_TOOLCHAIN_FILE=<emu-sdk>/cmake/toolchain-<esp32p4 or esp32s3>.cmake
cmake --build build-sdk        # -> build-sdk/tpm.core, for /sdcard/cores/
```

`psyz` is [esp-cpp/psyz](https://github.com/esp-cpp/psyz), branch `tpm`
(`recomp/psyz` here is one). Of
[mgs_reversing](https://github.com/esp-cpp/mgs_reversing) (branch `esp32p4`) it
takes the picture's colours and the boards' calls.

## On the SD card

The disc image, USA Rev 1, as the `.bin` of a bin/cue rip (raw 2352-byte
sectors):

```
/sdcard/tpm/Star Wars - Episode I - The Phantom Menace (USA) (Rev 1).bin
```

and a line in the firmware's `metadata.csv` (the path names the game; the file
itself may be absent):

```
tpm/SLUS_008.84,boxart/tpm.jpg,Star Wars Episode I: The Phantom Menace
```

## The two boards

| | Tab5 (ESP32-P4) | ESP32-S3-BOX |
|---|---|---|
| Sony's libraries | translated to RISC-V at the start | interpreted |
| Guest RAM, 2 MB | in the core's own memory | in the firmware's 4 MB block, shown at `0x3D000000` |
| Drawing | front to back, texture pages of 64 KB unpacked | front to back, texture pages of 32 KB as they are |
| Code in internal RAM | none (PSRAM through the L2 cache is faster) | 41 KB: the drawing's inner loops, sound, movies (`fast_functions` in CMakeLists.txt) |
| Drawn frames a second, in the levels | 28 to 30 | 20 to 29, 14 in Otoh Gunga |
| Movies | 15 a second, all | the same |
| Save states | 3.8 MB, saved in 1 s | the same, 2.3 s |

If the drawing falls behind, up to two frames in a row are not drawn, so that the
game keeps its speed.

**The box's pad** has no shoulder buttons, so SELECT is a shift for them:

| | |
|---|---|
| SELECT + up / down | run |
| SELECT + left / right | step to the side |
| SELECT + A / B | the next weapon, the one before |
| SELECT by itself | SELECT, when it is let go |

**Save states** load only into the very core that wrote them (the same sources give
the same `tpm.core`, wherever it is built: they stay good until the code, the tools
or the settings change), and only if the game's memory is at the same address: a new
firmware can move it. On the box
the code in internal RAM has to be at the same address, too, which it is unless
something else took that memory first. The game's own saves (START, Save Game)
do not depend on any of this: they are on a memory card,
`/sdcard/saves/tpm_card1.mcd`, in the format of PC emulators.
