#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

/* NON_MATCHING (File_RebaseFiles, File_RebaseStreams): the original
 * zeroes the loop counter first in the prologue; GCC 2.8.1 schedules it after
 * the argument copies. Same instructions otherwise. File_Init: one register
 * ($v1 for the loop test where GCC picks $v0). */
#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/file", File_RebaseFiles);
#else
/* Rebase a FILE.000 table from archive-relative to absolute disc positions. */
void File_RebaseFiles(u32 count, CdlLOC* base, FileEntry* table) {
    u32 i;

    for (i = 0; i < count; i++) {
        CdIntToPos(CdPosToInt(base) + CdPosToInt(&table[i].pos), &table[i].pos);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/file", File_RebaseStreams);
#else
void File_RebaseStreams(u32 count, CdlLOC* base, StreamEntry* table) {
    u32 i;

    for (i = 0; i < count; i++) {
        CdIntToPos(CdPosToInt(base) + CdPosToInt(&table[i].pos), &table[i].pos);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/file", File_Init);
#else
void File_Init(void) {
    CdlLOC base[NUM_DISC_FILES];
    CdlFILE unused;
    u32 i;

    for (i = 0; i < NUM_DISC_FILES; i++) {
        CdIntToPos(g_DiscFileSectors[i], &base[i]);
    }
    File_RebaseFiles(NUM_FILES, &base[0], g_FileTable);
    File_RebaseStreams(NUM_STREAMS_001, &base[1], g_StreamTable);
    File_RebaseStreams(NUM_STREAMS_002, &base[2], g_StreamTable002);
    File_RebaseStreams(NUM_STREAMS_003, &base[3], g_MovieTable);
}
#endif
