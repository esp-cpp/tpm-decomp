# Star Wars Episode I: The Phantom Menace as an emulator-SDK core: one file,
# tpm.core. There is nothing of the disc's in it: the game's own functions are
# C (../src); what is left of its executable, Sony's libraries, is read from the
# player's disc image when it starts. On an ESP32-P4 it is translated to the
# chip's machine code (../recomp/rv), on an ESP32-S3 interpreted. The console
# around it is ../recomp/runtime, with psyz's drawing and sound.
#
#   cmake -S sdk -B build-sdk -G Ninja -DEMU_SDK_DIR=<emu-sdk> -DEMU_SDK_ESPP_DIR=<espp> \
#         -DTPM_PSYZ=<psyz> -DMGS_SDK=<mgs_reversing>/sdk \
#         -DCMAKE_TOOLCHAIN_FILE=<emu-sdk>/cmake/toolchain-<chip>.cmake
#   cmake --build build-sdk        # -> build-sdk/tpm.core
#
# The settings are a firmware's (tab5-emu's Kconfig has them, by the same names
# with CONFIG_).
cmake_minimum_required(VERSION 3.20)
project(tpm-core C CXX ASM)

if(NOT EMU_SDK_DIR)
  message(FATAL_ERROR "-DEMU_SDK_DIR=<the emu-sdk checkout>")
endif()
include("${EMU_SDK_DIR}/cmake/emu_core.cmake")

get_filename_component(TPM_DECOMP "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(TPM_PSYZ ${TPM_DECOMP}/recomp/psyz CACHE PATH "the esp-cpp/psyz checkout")
set(MGS_SDK "" CACHE PATH "mgs_reversing's sdk/ (the picture's colours, the board's calls)")
if(NOT EXISTS ${TPM_PSYZ}/psyz/src/psyz/psyz_spu.c)
  message(FATAL_ERROR "psyz is not in ${TPM_PSYZ}: -DTPM_PSYZ=<the psyz checkout>")
endif()
if(NOT EXISTS ${MGS_SDK}/bgr555.cpp)
  message(FATAL_ERROR "-DMGS_SDK=<mgs_reversing>/sdk")
endif()
set(small OFF)
if(EMU_SDK_TARGET STREQUAL "esp32s3")
  set(small ON) # (8 MB of PSRAM)
endif()
set(TPM_GPU_BENCH_FILE "" CACHE FILEPATH "test: a GPU recording to embed and replay")
set(tpm_numbers MOVIES=1 GPU_WORKERS=1 PPA_FILL=1 FRAMESKIP=2 TEST_PAUSE_VBLANK=0
                SERIAL_SCREENSHOT_SECONDS=0 SERIAL_FULL_SHOT_VBLANK=0 GPU_TRACE_VBLANK=0 PROFILE_VBLANK=0
                BENCH_FROM=0 BENCH_TO=0)
if(small)
  list(TRANSFORM tpm_numbers REPLACE "^PPA_FILL=1" "PPA_FILL=0") # (it has none)
endif()
set(tpm_strings TEST_STATE AUTOPRESS)
set(config_defs)
foreach(nv ${tpm_numbers})
  string(REPLACE "=" ";" nv "${nv}")
  list(GET nv 0 n)
  list(GET nv 1 v)
  set(TPM_${n} ${v} CACHE STRING "")
  list(APPEND config_defs "CONFIG_TPM_${n}=${TPM_${n}}")
endforeach()
foreach(n ${tpm_strings})
  set(TPM_${n} "" CACHE STRING "")
  list(APPEND config_defs "CONFIG_TPM_${n}=\"${TPM_${n}}\"")
endforeach()

set(rt ${TPM_DECOMP}/recomp/runtime)
set(rv ${TPM_DECOMP}/recomp/rv)
file(GLOB rt_srcs ${rt}/*.c)
if(small)
  set(rv_srcs ${rv}/rv_rt.c ${rv}/rv_in.c)
  set(rv_defs RT_RV RV_INTERP)
  # what the game spends most of its time in (measured in levels 0, 1 and 2), in internal RAM
  set(fast_functions _ZN7Tab5Emu16bgr555_to_rgb565EPKtPtj list_walk list_draw spu_block voice_next_block
      func_80052618 func_800838E4 func_80037E0C interpret mdec_native_mb vlc_block block_out idct_fast CACHE STRING "")
  # the queues between the game, the lists' walker and the drawing, the pictures
  # on their way to video memory, the drawing's own
  set(sizes XFER_PIXELS=0x4000 RING_WORDS=0x4000 LBUF_WORDS=0x10000 FRONT_PACKED=1 FRONT_ARENA=0x6000u
            HELPER_ARENA=0x3800u FRONT_PRIMS=3072u FRONT_PAGES=16 IN_WORDS=0u FRONT_FAST=EMU_SDK_FAST_CODE)
else()
  set(rv_srcs ${rv}/rv_rt.c ${rv}/rv_xlate.c)
  set(rv_defs RT_RV)
  set(sizes)
endif()
set(psyz_srcs ${TPM_PSYZ}/psyz/src/psyz/psyz_spu.c ${TPM_PSYZ}/psyz/src/psyz/psyz_mcd.c)
# the runtime's statics, which are put back between launches and are part of
# save states, are between the markers (tpm_statics_*.c); the translated code
# (rv_mem.c) is outside: it is the same in every run
set(game "${CMAKE_CURRENT_LIST_DIR}/tpm_statics_begin.c" ${rv_srcs} ${rt_srcs} ${psyz_srcs}
         "${CMAKE_CURRENT_LIST_DIR}/tpm_statics_end.c" ${rv}/rv_mem.c)
set_source_files_properties(${game} PROPERTIES
  COMPILE_OPTIONS "-w;-fno-strict-aliasing;-Wno-error"
  COMPILE_DEFINITIONS "${rv_defs};${sizes};psyz_fill_hook=tpm_psyz_fill_hook;SOFT_RASTER_NO_PIE;ESP_PLATFORM")
# the game's own functions (recomp/native.us.txt), and guest RAM with the game's
# names for what is in it (outside the statics too: the save states hold it by
# itself). It has to be at a multiple of 2 MB in the first 4 of 16 (rv.h). In the
# P4's core window: first in the link, it is where .bss starts, which its
# alignment puts at the second MB pair (what is between the image and there is
# not used). On the S3 the firmware's MMU shows it at 0x3D000000 (tpm_engine.cpp)
file(GLOB native_srcs ${TPM_DECOMP}/src/*.c)
set_source_files_properties(${native_srcs} PROPERTIES
  COMPILE_OPTIONS "-w;-fno-strict-aliasing;-fwrapv;-Wno-error;-fomit-frame-pointer;-include;${rv}/rv_in_calls.h"
  COMPILE_DEFINITIONS "TPM_PORT;NON_MATCHING;main=tpm_main;${rv_defs}"
  INCLUDE_DIRECTORIES "${TPM_DECOMP}/include;${rt};${rv}")
set(asm_srcs ${rv}/rv_syms_us.S)
if(small)
  list(APPEND asm_srcs ${rv}/rv_in_xtensa.S)
endif()
set_source_files_properties(${asm_srcs} PROPERTIES COMPILE_DEFINITIONS "${rv_defs}")
# (psyz's headers for these only: its setjmp.h is the PSX's, which the glue
# must not get)
set_property(SOURCE ${game} APPEND PROPERTY INCLUDE_DIRECTORIES ${rt} ${rv} ${TPM_PSYZ}/psyz/include
             ${TPM_PSYZ}/psyz/src ${TPM_PSYZ}/decomp/src/libspu)
set_property(SOURCE ${rv_srcs} APPEND PROPERTY COMPILE_OPTIONS "-fomit-frame-pointer")
set_property(SOURCE ${rt}/rt_gpu.c ${TPM_PSYZ}/psyz/src/psyz/psyz_spu.c ${rt}/rt_gte.c ${rt}/rt_mdec.c APPEND PROPERTY
             COMPILE_OPTIONS "-O3;-fomit-frame-pointer")
set(glue "${CMAKE_CURRENT_LIST_DIR}/tpm_engine.cpp" "${CMAKE_CURRENT_LIST_DIR}/tpm_core.cpp" "${MGS_SDK}/bgr555.cpp")
if(NOT small)
  list(APPEND glue "${MGS_SDK}/bgr555.S")
endif()
set(defs ${rv_defs})
# (test: a GPU recording, replayed when the game starts)
if(TPM_GPU_BENCH_FILE)
  configure_file("${TPM_GPU_BENCH_FILE}" ${CMAKE_CURRENT_BINARY_DIR}/gpubench.bin COPYONLY)
  file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/gpubench.S
       "  .section .rodata.gpubench, \"a\"\n  .balign 4\n"
       "  .global _binary_gpubench_bin_start\n  .global _binary_gpubench_bin_end\n"
       "_binary_gpubench_bin_start:\n  .incbin \"${CMAKE_CURRENT_BINARY_DIR}/gpubench.bin\"\n"
       "_binary_gpubench_bin_end:\n")
  set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/gpubench.S PROPERTIES OBJECT_DEPENDS
                              ${CMAKE_CURRENT_BINARY_DIR}/gpubench.bin)
  list(APPEND glue ${CMAKE_CURRENT_BINARY_DIR}/gpubench.S)
  list(APPEND defs TPM_GPU_BENCH=1)
endif()

execute_process(COMMAND git describe --always --dirty --tags WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
                OUTPUT_VARIABLE version OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)

emu_sdk_add_core(tpm
  VERSION "${version}"
  COMPAT
  ESPP logger task
  FAST_CODE_FUNCTIONS ${fast_functions}
  SOURCES ${asm_srcs} ${game} ${native_srcs} ${glue}
  INCLUDE_DIRS "${MGS_SDK}/include" "${CMAKE_CURRENT_LIST_DIR}" ${rt}
  DEFINITIONS ${defs} ${config_defs} "TPM_CORE_VERSION=\"${version}\""
  OPTIONS $<$<COMPILE_LANGUAGE:CXX>:-Wno-error>)
