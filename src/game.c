#include "common.h"
#include "file.h"
#include "snd.h"

/* not yet named */
void func_80060F58(void);
void func_8001ED34(void);
void func_80010204(void);
void EnterCriticalSection(void);
void ExitCriticalSection(void);
void func_800616CC(int);
void func_80061840(int);
void InitGeom(void);
void func_80067F14(void);
void func_80067174(void);
void func_80011ED4(void);
void func_8001109C(void);
void func_80011CA4(void);
void func_800141A4(void);
void func_80023CB0(void);
void func_800237BC(void);
extern u8* D_80088A1C[3];
extern u8 D_800BBCE4[];
void func_8001164C(int, int, int, int);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010000);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010074);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800100E8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010204);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800102A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010BAC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010BEC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010C80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010DB8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010EBC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010F54);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010F84);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011050);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011080);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001109C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800110F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011614);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001164C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001185C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800118A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800119B8);

/* NON_MATCHING (File_RebaseFiles, File_RebaseStreams): the original
 * zeroes the loop counter first in the prologue; GCC 2.8.1 schedules it after
 * the argument copies. Same instructions otherwise. File_Init: one register
 * ($v1 for the loop test where GCC picks $v0). */
#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", File_RebaseFiles);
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
INCLUDE_ASM("asm/us/nonmatchings/game", File_RebaseStreams);
#else
void File_RebaseStreams(u32 count, CdlLOC* base, StreamEntry* table) {
    u32 i;

    for (i = 0; i < count; i++) {
        CdIntToPos(CdPosToInt(base) + CdPosToInt(&table[i].pos), &table[i].pos);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", File_Init);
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

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011CA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011CB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011CFC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011DC4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011E94);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011ED4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011F7C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012034);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001214C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012210);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012300);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800123A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800123E0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012418);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800124AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012580);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800125DC);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_800126A8);
#else
/* PSY-Q's, as far as the game uses it */
typedef struct {
    s16 left, right;
} SpuVolume;
typedef struct {
    /* 0x00 */ u32 voice; /* a bit for each */
    /* 0x04 */ u32 mask;  /* which of these are set */
    /* 0x08 */ SpuVolume volume;
    /* 0x0C */ s32 unkC[13];
} SpuVoiceAttr;
#define SPU_VOICE_VOLL 1
#define SPU_VOICE_VOLR 2
void SpuSetVoiceAttr(SpuVoiceAttr* attr);
extern SpuVoiceAttr D_80096A4C;
extern u8 D_80077B36; /* sound on */
void func_800126A8(s32 voice, SpuVolume* volume) {
    D_80096A4C.voice = 1 << voice;
    D_80096A4C.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    if (D_80077B36 == 0) {
        D_80096A4C.volume.left = 0;
        D_80096A4C.volume.right = 0;
    } else {
        D_80096A4C.volume.left = volume->left;
        D_80096A4C.volume.right = volume->right;
    }
    SpuSetVoiceAttr(&D_80096A4C);
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001271C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012778);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_800127D0);
#else
void SpuSetKey(s32 on, u32 voices);
void func_80065C48(u8* status); /* (SpuGetAllKeysStatus, it seems: 1 is on) */
/* these voices off, and those that are done and still on */
void func_800127D0(u32 voices) {
    u8 status[24];
    u32 bit;
    u16 i;
    func_80065C48(status);
    for (i = 5, bit = 1 << 5; i < 24; i++, bit <<= 1) {
        if ((D_80098CB8 & bit) && status[i] == 1) {
            voices |= bit;
            D_80098CB8 &= ~bit;
        }
    }
    if (voices != 0) {
        SpuSetKey(0, voices);
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012864);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8001289C);
#else
/* is the voice done? */
s32 func_8001289C(s32 voice) {
    return D_80098CB8 & (1 << voice);
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_800128B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001290C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012940);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012974);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800129B8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800129F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012CC4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012DCC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012EE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012F54);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001300C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013040);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013060);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013080);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800130A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800130C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013138);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800131C8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013218);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013314);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001337C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013408);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013490);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001359C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800136C8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013734);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001389C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001398C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014000);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014054);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014094);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800141A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800144E0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014640);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014678);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014750);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8001480C);
#else
extern s32 D_800A2EA4[3];
void func_8001359C(void);
s32 func_8001480C(void) {
    s32 all = 0;
    func_8001359C();
    if (D_800A2EA4[0] == 2 && D_800A2EA4[1] == 2) {
        all = D_800A2EA4[2] == 2;
    }
    return all;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014864);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014A54);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014AD0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014D34);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014D74);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800150E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800151BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800151E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015214);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001525C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001527C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015330);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800153BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800154FC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015524);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015738);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001576C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001597C);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80015B10);
#else
typedef struct {
    s16 unk0, unk2;
    u8 unk4, unk5, unk6;
    u8 width;
} Glyph;
extern Glyph D_800B2F3C[];
extern u8 D_8007858C[]; /* characters to glyphs */
extern s16 D_800B3C14;  /* the characters of the last one measured */
/* how wide a line of text is (it ends at 0 or 1) */
s32 func_80015B10(s32 font, u8* text) {
    s32 n = 0;
    s32 width;
    if (text == NULL) {
        return 0;
    }
    width = 0;
    while (*text > 1) {
        switch (*text) {
        case 9:
        case 10:
        case 13:
        case 32:
        case 160:
            width += 4;
            break;
        default:
            width += D_800B2F3C[D_8007858C[*text] + font].width + 1;
            break;
        }
        text++;
        n++;
    }
    D_800B3C14 = n;
    return width;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015BE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015C90);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015D8C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015E18);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015EE4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015F5C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800162D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016308);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016388);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016438);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016480);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016638);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016760);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800167A8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016830);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016C04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016CF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016E14);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016EE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016F4C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800170EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017120);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017154);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800171D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017234);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001758C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800175B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017604);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001769C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017744);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017840);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017CBC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017D38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017D5C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017FB0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018284);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800184A8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018530);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018608);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800187BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018854);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018B58);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018DA8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018E04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018E2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018E64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018EB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800191DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800195F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800199C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80019A74);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A164);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A300);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A470);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A4C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A550);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A5EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A698);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A7AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A91C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001AB78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001AC88);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B2F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B390);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B4A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B69C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B6B0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B794);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B950);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001BA88);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001BD58);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001BF7C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C04C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C284);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C2D4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C808);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C868);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C9A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CA1C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CC08);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CCB8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CDEC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CE14);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CFEC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D018);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D04C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D108);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D304);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D578);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D6D4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D758);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D79C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D910);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001DD08);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001DE0C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001DE9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001DEC0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001DF38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E208);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E284);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E414);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E5AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E60C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E764);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E848);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E940);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EA2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EA9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EAD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EB38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EBF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EC64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001ECA8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001ED1C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001ED34);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001ED54);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EDD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EF58);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EF8C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EFD0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F050);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F0A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F14C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F1F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F228);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F2D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F324);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F958);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F970);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F9CC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001FA84);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001FAB0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001FD00);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001FF0C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001FF90);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002003C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800201C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80020350);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800206EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80020768);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80020798);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80020B40);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80021188);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002135C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80021378);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002138C);
#else
typedef struct {
    s32 id;
    s32 unk4[12];
} Unk800B546C; /* size = 0x34 */
extern Unk800B546C D_800B546C[16];
extern u32 D_800B57AC; /* a bit for each that is used */
s32 func_8002138C(s32 id) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if ((D_800B57AC & (1 << i)) && D_800B546C[i].id == id) {
            return 1;
        }
    }
    return 0;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_800213E8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800214FC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002155C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800217C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800218DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80021938);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800219AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80021C70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80021D10);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800220AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800220E8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022108);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002212C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022150);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022174);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022194);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800221B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800221F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022280);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800225D4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022704);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022BA0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80023070);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800230B0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002331C);

void func_80023680(void) {
}

void func_80023688(void) {
}

void func_80023690(void) {
}

void func_80023698(void) {
}

void func_800236A0(void) {
}

void func_800236A8(void) {
}

void func_800236B0(void) {
}

void func_800236B8(void) {
}

void func_800236C0(void) {
}

void func_800236C8(void) {
}

void func_800236D0(void) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", main);
#else
/* NON_MATCHING: one instruction: the original loads the 4th argument of
 * func_8001164C as a fresh constant (li $a3, 1) where GCC 2.8.1 copies $a2. */
void main(void) {
    func_80060F58();
    func_8001ED34();
    func_80010204();
    EnterCriticalSection();
    func_800616CC(0);
    func_80061840(0);
    InitGeom();
    func_80067F14();
    func_80067174();
    ExitCriticalSection();
    File_Init();
    func_80011ED4();
    func_8001109C();
    func_8001164C(320, 240, 1, 1);
    func_80011CA4();
    func_800141A4();
    D_80088A1C[0] = D_800BBCE4;
    D_80088A1C[1] = D_80088A1C[0] + 0x1B800;
    D_80088A1C[2] = D_80088A1C[1] + 0x1B800;
    func_80023CB0();
    func_800237BC();
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_800237BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80023B30);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80023C7C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80023CB0);

void func_80023DE0(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_80023DE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002401C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80024108);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800241D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80024734);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800247D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80024850);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80024918);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80024D1C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800253D4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800253F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800256A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800256DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002585C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80025AF8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80025B2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026074);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026358);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026498);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800265E0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800266F0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026B38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026D84);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026F9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026FA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80027480);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002788C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80027AC0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80027DE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028050);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028238);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028314);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002846C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028858);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028898);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028954);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028998);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028B04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028B40);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028C64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028C74);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028DA8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028E78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028EE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002995C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80029974);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80029980);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800299E8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80029A14);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80029E64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80029F10);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80029FC4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A1A0);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A37C);
#else
/* An animation's sounds: what is to start or stop at a key it has just passed. */
typedef struct {
    /* 0x00 */ s32 key;
    /* 0x04 */ s32 what;  /* 1: stop, 2: start */
    /* 0x08 */ s32 sound[2];
    /* 0x10 */ s32 flags;
    /* 0x14 */ s32 unk14[2];
} AnimSound; /* size = 0x1C */
typedef struct {
    /* 0x00 */ s32 unk0[5];
    /* 0x14 */ s32 count;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ AnimSound* sounds;
    /* 0x20 */ s32 anim;
} AnimSounds; /* size = 0x24 */
typedef struct {
    /* 0x00 */ s16 flags;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 blend; /* 0..0x1000 */
    /* 0x06 */ u8 speed;
    /* 0x07 */ u8 unk7[0x1D];
    /* 0x24 */ s32 time; /* in keys, 20.12 */
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 anim;
    /* 0x30 */ s16 unk30;
    /* 0x32 */ s16 blendSpeed;
} AnimTrack; /* size = 0x34 */
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ AnimTrack tracks[1];
} AnimState;
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ AnimState* anim;
    /* 0x08 */ s32 unk8[2];
    /* 0x10 */ s32 flags;
} Unk8002A37C_0;
typedef struct {
    /* 0x00 */ u8 unk0[0x3A];
    /* 0x3A */ s16 count;
    /* 0x3C */ AnimSounds* sounds;
} Unk8002A37C_4;
typedef struct {
    /* 0x00 */ Unk8002A37C_0* unk0;
    /* 0x04 */ Unk8002A37C_4* unk4;
    /* 0x08 */ s16 unk8[5];
    /* 0x12 */ s16 channel; /* the sound that plays; -1: none */
    /* 0x14 */ s16 unk14[6];
    /* 0x20 */ s16 at[4];
} Unk8002A37C;
void func_8002E5E0(s32* sound, s16* owner, s16* at);
void func_8002A37C(Unk8002A37C* obj, s32 n, s32 step) {
    AnimTrack* track = &obj->unk0->anim->tracks[n];
    s32 anim = track->anim;
    s32 i, k;
    for (i = 0; i < obj->unk4->count; i++) {
        AnimSounds* list = &obj->unk4->sounds[i];
        if (list->anim == anim && list->count > 0) {
            s32 from = track->time - step;
            AnimSound* s = list->sounds;
            for (k = 0; k < list->count; k++, s++) {
                s32 key = s->key << 12;
                if (key < track->time && key >= from) {
                    if (s->what & 2) {
                        s16* owner = (s->flags & 0x10) ? &obj->channel : NULL;
                        if (obj->unk0->flags >= 0) {
                            func_8002E5E0(s->sound, owner, obj->at);
                        }
                    }
                    if ((s->what & 1) && obj->channel >= 0) {
                        func_8002E3C8(obj->channel);
                    }
                }
            }
            return;
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A510);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A574);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A814);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A858);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AA60);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AAC8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AB74);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002ABD8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AC38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AD18);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002ADA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002ADF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AE50);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B5F0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B6F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B76C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B7B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B7F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B840);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B884);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B8FC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B950);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002BA78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002BC08);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002BD9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002BE64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002BF64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002C464);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002C4E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002C548);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002C6DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002CA5C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002CB74);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002CBE4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D1D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D304);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D400);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D470);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D4B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D524);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D58C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D748);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D788);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D878);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D96C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D99C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D9D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DAA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DAF8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DB34);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DB98);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DBD8);
#else
extern s32 D_8007A0EC;
void func_8002E658(void);
void func_8002EA8C(void);
void func_8002E68C(s32 voice);
/* the sounds, each frame (the first six voices are the music's) */
s32 func_8002DBD8(void) {
    s32 i;
    if (D_8007A0EC == 1) {
        func_8002E658();
        func_8002EA8C();
    }
    for (i = 6; i < 24; i++) {
        func_8002E68C(i);
    }
    return 0;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DC30);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DC74);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DCC8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DE24);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DF5C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DFB0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DFD0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E0E0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E3C8);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E42C);
#else
/* the channel is free */
void func_8002E42C(SndChannel* ch) {
    if (ch->owner != NULL) {
        *ch->owner = -1;
        ch->owner = NULL;
    }
    ch->id = -1;
    ch->source = NULL;
    ch->flags = 0x80000;
    ch->distance = 0;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E460);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E49C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E4F0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E5E0);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E658);
#else
void func_8002E658(void) {
    D_800B7024.x = D_800B7024.source[0];
    D_800B7024.y = D_800B7024.source[1];
    D_800B7024.z = D_800B7024.source[2];
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E68C);
#else
void func_8002E68C(s32 voice) {
    switch (func_8002E984(voice)) {
    case 4:
        func_8002E718(voice, 0);
        break;
    case 2:
        if (D_800B70C0[voice].id != -1) {
            func_8002E42C(&D_800B70C0[voice]);
        }
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E718);
#else
/* where the sound is now, and how loud; 1: too far away, it is stopped */
s32 func_8002E718(s32 voice, s32 moved) {
    s32 dx, dy;
    u32 range;
    if (D_800B70C0[voice].source != NULL) {
        if (!(D_800B70C0[voice].flags & SND_FIXED) || moved) {
            D_800B70C0[voice].x = D_800B70C0[voice].source[0];
            D_800B70C0[voice].y = D_800B70C0[voice].source[1];
            D_800B70C0[voice].z = D_800B70C0[voice].source[2];
        }
        dx = D_800B70C0[voice].x - D_800B7024.x;
        dy = D_800B70C0[voice].y - D_800B7024.y;
        range = D_800B70C0[voice].range;
        D_800B70C0[voice].distance = SquareRoot0(dx * dx + dy * dy);
        if (range < D_800B70C0[voice].distance) {
            func_8002E3C8(voice);
            return 1;
        }
    }
    func_8002E88C(voice, &D_800B70C0[voice].x, &D_800B7024.x);
    return 0;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E88C);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E984);
#else
/* what a channel is at: 2 it plays, 4 its voice is done, 8 done and it goes on */
s32 func_8002E984(s32 voice) {
    if (!func_8001289C(voice)) {
        return 2;
    }
    return (D_800B70C0[voice].flags & SND_LOOPS) ? 8 : 4;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E9EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EA54);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EA8C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002ECE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002ED40);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EDB8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EE3C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EE50);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EEC4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EF0C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EF70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EFC0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EFE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002F340);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002F654);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FA44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FB08);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FC50);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FCDC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FD44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FE68);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FE94);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FF10);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FF9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FFC8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030004);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80030228);
#else
void func_80030004(AnimState* anim, s32 n, s32 step);
void func_8002FE68(AnimState* anim, s32 n);
/* one of an animation's tracks goes on by a frame's time, and blends in or out; the step it made */
s32 func_80030228(AnimState* anim, s32 time, s32 n, s32 step) {
    AnimTrack* track = &anim->tracks[n];
    if (anim->unk0 != 0 || track->flags == 0) {
        return 0;
    }
    if (!(track->flags & 0x10)) {
        if (step == 0) {
            step = time * track->speed * 2;
        }
        func_80030004(anim, n, step);
    }
    if (track->flags & 4) {
        track->blend += (time * track->blendSpeed) >> 8;
        if (track->blend >= 0x1000) {
            track->blend = 0x1000;
            track->flags &= ~4;
        }
    } else if (track->flags & 8) {
        track->blend -= (time * track->blendSpeed) >> 8;
        if (track->blend <= 0) {
            if (track->flags & 0x100) {
                track->flags = (track->flags & ~8) | 0x10;
            } else {
                func_8002FE68(anim, n);
            }
        }
    }
    return step;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003039C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030400);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030474);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030514);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003054C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030580);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800305F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003067C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800306A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800307C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030870);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800308C8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030974);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030A2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030A70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030AC0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030B38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030BB0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030BFC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030C24);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030C44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030C64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030C84);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030CA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030D04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030DA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030E60);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030E80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030F8C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030F9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030FA8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030FC4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030FD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030FE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003102C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800310B8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80031100);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800311A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80031658);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80031CF4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80031E2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003251C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80032548);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80032600);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800326B8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003289C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003409C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003462C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003500C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80035048);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80037E0C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80037F94);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800383F0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800385A8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038790);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038928);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038960);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038A60);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038A6C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038B38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038B4C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038BB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038FD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800390B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800392CC);

void func_80039534(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003953C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800395C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80039798);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80039B80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80039C9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80039DF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80039E94);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003A5EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003AB6C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003ABD8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003ACA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003B5F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003BDDC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003E5EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003E61C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003F164);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003F310);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003F5B0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003FE58);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003FF14);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040018);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040800);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040844);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040888);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800408F0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040934);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040A44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040A6C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040A90);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040AF4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040B70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040BE4);

void func_80040D08(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040D10);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004164C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800417B0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800417F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041818);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041C2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041C64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041DAC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041DEC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041E60);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004217C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800421D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800423B0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042848);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004294C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042A34);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042D40);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042DF0);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80042E0C);
#else
typedef struct {
    /* 0x000 */ s32 unk0[3];
    /* 0x00C */ s32 unkC;
    /* 0x010 */ s32 unk10[20];
    /* 0x060 */ s32* state;
    /* 0x064 */ s32 unk64[119];
    /* 0x240 */ s32 unk240;
} Unk8007A7A8;
extern Unk8007A7A8* D_8007A7A8;
extern s32 D_8007A9B0[];
extern s32 D_8007A90C[];
s32 func_80042E0C(void) {
    if (D_8007A7A8->state == D_8007A9B0 || (D_8007A7A8->state == D_8007A90C && D_8007A7A8->unk240 == 2)) {
        return 0;
    }
    return D_8007A7A8->unkC;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042E58);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042FA0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043458);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800434D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800435C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800435EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043600);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800437AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043998);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043B70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043CE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043E8C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043F84);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044204);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004428C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044394);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800445E8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004479C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044888);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044948);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044A50);

void func_80044B44(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044B4C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044C44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044CB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044E04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044EB8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800451BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800453F0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004586C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045888);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800459A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045AF4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045BB8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045CAC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045CE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045E50);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046054);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046244);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004626C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800462E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046458);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046500);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004673C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046950);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046BCC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004703C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800470C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800471FC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004726C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800472D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800473C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047410);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004749C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047508);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004764C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800477A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047864);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800478D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047BA0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047DCC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047F90);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048038);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800480AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800481D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048258);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004833C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004837C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800483B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048674);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048744);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048A78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048AC8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048CCC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048E4C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004913C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049198);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004930C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800494B8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049608);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049688);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049910);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049A08);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049A8C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049BA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049D00);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049DA8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004A4F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004A5D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004A6B8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004A700);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004AB14);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004AC80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004ACF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004AF88);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B0BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B1F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B594);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B63C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B6C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B858);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B9D8);

void func_8004BA44(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BA4C);

void func_8004BACC(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BAD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BB0C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BBF8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BDB0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BE24);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BECC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C040);

void func_8004C0B4(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C0BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C124);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C144);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C150);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C168);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C218);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C360);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C3A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C3E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C490);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C4BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C55C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C5D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C60C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C640);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C658);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C70C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C734);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C834);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CB54);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CD80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CDFC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CE50);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CE70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CEE4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CF08);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CF70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004D078);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004D184);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004D4C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004DEC4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004DF20);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004DFDC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E06C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E098);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E0CC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E170);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E1C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E1DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E200);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E238);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E280);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E2AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E2DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E30C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E330);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E390);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E424);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E44C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E498);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E4F8);

/* the next one of a list (what follows its link), NULL at the end; then it starts again */
typedef struct ListNode {
    struct ListNode* next;
} ListNode;
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ ListNode* first;
    /* 0x08 */ ListNode* at;
} List;
void* func_8004E50C(List* list) {
    ListNode* n = list->at;
    if (n != NULL) {
        list->at = n->next;
        return n + 1;
    }
    list->at = list->first;
    return NULL;
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E53C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E5C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E67C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E6C8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E6F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E728);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E74C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E774);

void func_8004E7F0(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E7F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E8B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E968);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E9D4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004EB80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004ECE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004ED1C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F280);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F35C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F428);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F5E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F64C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F6A8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F708);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FA24);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FBB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FCE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FEB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FF14);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FF78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005001C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005004C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005011C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800501EC);

void func_80050254(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005025C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050298);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050350);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800504DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005055C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050590);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800505BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050644);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050814);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800508A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005099C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050BA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050DF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050EF8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005139C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800516D8);

void func_80051700(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051708);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800517C8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800518A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051AE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051BD8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051DA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051E0C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051E2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051E84);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051EA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051F10);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051F80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80052070);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800520D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800521C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80052538);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80052618);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80052668);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80052EB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80053BD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80053D2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800545B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054B78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054C04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054CF4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054D44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054E20);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054E40);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054E7C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800550EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80055124);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80055148);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800552E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80056824);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005688C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800569A8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80056E70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80056F44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80057060);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80057264);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80057398);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800573D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800573FC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005740C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80057418);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005765C);
