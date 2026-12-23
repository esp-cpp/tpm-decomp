#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/video", func_80011050);
#else
extern s32 D_800BBCBC[10]; /* counters; [0]: a demo's frames */
void func_80011050(void) {
    func_8008470C(D_800BBCBC, 0, sizeof(D_800BBCBC));
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/video", func_80011080);
#else
extern s32 D_800B778C; /* vertical blanks */
/* each vertical blank (an interrupt) */
void func_80011080(void) {
    D_800B778C++;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/video", func_8001109C);
#else
void EnterCriticalSection(void);
void ExitCriticalSection(void);
s32 VSync(s32 mode); /* -1: how many there were, 0: waits for one */
void func_800615D0(u32 counter, s32 target, s32 mode); /* SetRCnt */
void func_8006166C(u32 counter);                       /* StartRCnt */
void func_80060FE8(void* function);                    /* VSyncCallback */
#define RCNT_HBLANK 0xF2000001
void func_8001109C(void) {
    EnterCriticalSection();
    func_800615D0(RCNT_HBLANK, 0xFFFF, 0x2000);
    func_8006166C(RCNT_HBLANK);
    VSync(-1);
    func_80060FE8(FN(80011080));
    ExitCriticalSection();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/video", func_800110F8);
#else
/* PSY-Q's: what is shown of VRAM, */
typedef struct {
    /* 0x00 */ Rect shown;
    /* 0x08 */ Rect screen; /* where on it */
    /* 0x10 */ u8 interlaced, rgb24, pad[2];
} DispEnv; /* size = 0x14 */
SIZE(DispEnv, 0x14);
/* and where is drawn */
typedef struct {
    /* 0x00 */ Rect clip;
    /* 0x08 */ s16 x, y; /* 0, 0 is there */
    /* 0x0C */ Rect window;
    /* 0x14 */ u16 tpage;
    /* 0x16 */ u8 dither, drawShown;
    /* 0x18 */ u8 clears, r, g, b; /* first, in that color */
    /* 0x1C */ u32 packet[16];
} DrawEnv; /* size = 0x5C */
SIZE(DrawEnv, 0x5C);
void func_80061934(s32 mode);                    /* DrawSync */
void func_80061C60(u32* list, s32 n);            /* ClearOTagR */
void func_80061D68(u32* list);                   /* DrawOTag */
void func_80061DD8(DrawEnv* env);                /* PutDrawEnv */
void func_80061E98(DispEnv* env);                /* PutDispEnv */
void func_80063F70(DrawEnv* env, s32 x, s32 y, s32 w, s32 h); /* SetDefDrawEnv */
void func_80064024(DispEnv* env, s32 x, s32 y, s32 w, s32 h); /* SetDefDispEnv */
s32 func_80015E18(s32 font, s32 x, s32 y, u8* text, s32 color, s32 unused);
#define DEPTHS 1038
extern u32 D_80086824[2][DEPTHS]; /* the two frames' lists, */
extern u8* D_80088A1C[3];         /* packets, */
extern DispEnv D_80088898[2];     /* and places in VRAM */
extern DrawEnv D_800888C0[2];
extern s32 D_80077928;            /* which one is drawn into */
extern s32 D_8009A9A8;            /* the size of a buffer of packets */
extern u8 D_80057248[4];          /* the background's color */
extern s32 D_80088978;            /* how long the last frame took, in vertical blanks */
extern s32 D_80077918;            /* when it was shown, */
extern s32 D_80077914;            /* how long the next one is to be, */
extern s32 D_80077920;            /* and this one */
extern s32 D_8007791C;            /* so long it has been fast enough */
extern s16 D_80088A34;            /* half of the picture's height: 120, or 90 with bars, */
extern s16 D_80088A30;            /* that of the environments, */
extern s16 D_8007792C;            /* and the frames until they are changed */
extern s16 D_8008897C;            /* 1: the picture gets brighter, -1: darker */
extern s16 D_80088A0C;            /* 0: black, 32: as it is */
extern s16 D_80088A10;
extern s32 D_8007788C;            /* a demo plays */
extern u8 D_8007E218[];           /* "press start" */
typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 mode;
    /* 0x08 */ u32 boxTag;
    /* 0x0C */ u8 r, g, b, code;
    /* 0x10 */ s16 x0, y0, x1, y1, x2, y2, x3, y3;
} Shade; /* size = 0x20 */
SIZE(Shade, 0x20);
/* the frame that is ready is shown, and drawing of the next one starts */
void func_800110F8(void) {
    s32 change = 0;
    s32 now, took, late;
    func_80061934(0);
    now = VSync(-1);
    took = now - D_80077918;
    late = took - D_80077920 + 1;
    if (took != D_80088978 && late != -2) {
        D_8007791C = 0;
    }
    D_80088978 = took;
    while (took < D_80077920) {
        WAITS();
        now = VSync(-1);
        took = now - D_80077918;
    }
    /* a frame gets one more vertical blank (up to 4) when it was late, one less (2) after some time without that */
    if (late > 0 && D_80077914 < 4 && D_80077914 == D_80077920) {
        change = 1;
    } else if (late < 0 && D_80077914 >= 3 && D_80077914 == D_80077920 && D_8007791C > 80) {
        change = -1;
    }
    D_80077918 = now;
    D_80077920 = D_80077914;
    D_80077914 += change;
    D_8007791C += took;

    if (D_80088A34 != D_80088A30 || D_8007792C != 0) {
        if (D_8007792C == 0) {
            D_80088A30 = D_80088A34;
            D_8007792C = 3;
        }
        if (D_8007792C < 3) {
            DispEnv* env = &D_80088898[D_80077928];
            func_80064024(env, 0, (1 - D_80077928) * 256 - (D_80088A34 - 120), 320, D_80088A34 * 2);
            env->screen.h = D_80088A34 * 2;
            env->screen.y = 120 - D_80088A34;
        }
        D_8007792C--;
    }
    D_80077928 = (D_80077928 + 1) % 2;
    D_800888C0[D_80077928].r = D_80057248[0];
    D_800888C0[D_80077928].g = D_80057248[1];
    D_800888C0[D_80077928].b = D_80057248[2];
    func_80061E98(&D_80088898[D_80077928]);
    func_80061DD8(&D_800888C0[D_80077928]);
    func_80061D68(&D_80088A14[DEPTHS - 1]);
    D_80088A14 = ADDR24(D_80086824[D_80077928]);
    func_80061C60(D_80088A14, DEPTHS);
    D_80088A08 = ADDR24(D_80088A1C[D_80077928]);
    D_80088A2C = D_80088A08 + D_8009A9A8;

    if (D_8008897C != 0) {
        if (D_80088A0C == (D_8008897C > 0 ? 32 : 0)) {
            if (++D_80088A10 >= 3) {
                D_8008897C = 0;
            }
        } else {
            D_80088A0C += D_8008897C > 0 ? 2 : -2;
        }
    }
    if (D_80088A0C != 32) {
        /* a box over it all, whose color is taken away from what is there */
        Shade* p = (Shade*)D_80088A08;
        D_80088A08 += sizeof(Shade);
        p->boxTag = 5 << 24;
        p->code = 0x2A;
        p->x0 = p->x2 = -160;
        p->x1 = p->x3 = 160;
        p->y0 = p->y1 = -120;
        p->y2 = p->y3 = 120;
        p->r = p->g = p->b = ~(D_80088A0C * 8);
        AddPrim(D_80088A14, &p->boxTag);
        p->mode = 0xE1000240;
        p->tag = TAG(1, D_80088A14[0]);
        D_80088A14[0] = TAG(0, p);
    }
    if (D_8007788C != 0) {
        D_800BBCBC[0]++;
        if (!(D_800BBCBC[0] >> 4 & 1)) {
            func_80015E18(60, -40, -6, D_8007E218, 20, 0);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/video", func_80011614);
#else
s32 func_8006189C(s32 on); /* SetDispMask */
extern s32 D_80088A18;
/* the screen is on again after so many frames */
void func_80011614(void) {
    if (D_80088A18 != 0 && --D_80088A18 == 0) {
        func_8006189C(1);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/video", func_8001164C);
#else
void func_80061AB8(Rect* rect, s32 r, s32 g, s32 b); /* ClearImage */
void SetGeomOffset(s32 x, s32 y);
void SetGeomScreen(s32 distance);
/* black, and two empty frames */
void func_8001164C(s32 width, s32 height, s32 clears, s32 unused) {
    Rect all;
    D_80088A34 = 120;
    D_80088A30 = 120;
    D_80088A08 = ADDR24(D_80088A1C[D_80077928]);
    func_80061C60(D_80086824[0], DEPTHS);
    func_80061C60(D_80086824[1], DEPTHS);
    D_80088A14 = ADDR24(D_80086824[0]);
    D_80077928 = 0;
    all.x = 0;
    all.y = 0;
    all.w = 320;
    all.h = 512;
    func_80061AB8(&all, 0, 0, 0);
    func_80061934(0);
    VSync(0);
    func_8006189C(0);
    SetGeomOffset(0, 0);
    SetGeomScreen(256);
    func_80063F70(&D_800888C0[0], 0, 0, 320, 240);
    func_80063F70(&D_800888C0[1], 0, 256, 320, 240);
    func_80064024(&D_80088898[0], 0, 256, 320, 240);
    func_80064024(&D_80088898[1], 0, 0, 320, 240);
    D_800888C0[0].clears = D_800888C0[1].clears = clears;
    D_800888C0[0].dither = D_800888C0[1].dither = 1;
    D_800888C0[0].r = D_800888C0[1].r = 0;
    D_800888C0[0].g = D_800888C0[1].g = 0;
    D_800888C0[0].b = D_800888C0[1].b = 0;
    D_80088898[0].screen.y = D_80088898[1].screen.y = 0;
    D_80088898[0].screen.h = D_80088898[1].screen.h = 240;
    D_80088A18 = 2;
    D_800888C0[0].x += 160;
    D_800888C0[0].y += 120;
    D_800888C0[1].x += 160;
    D_800888C0[1].y += 120;
    D_80077918 = VSync(-1);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/video", func_8001185C);
#else
void func_8004DF20(s32 on);
/* bars over and under the picture (scenes) */
void func_8001185C(s32 bars) {
    if (bars) {
        D_80088A34 = 90;
        func_8004DF20(0);
    } else {
        D_80088A34 = 120;
        func_8004DF20(1);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/video", func_800118A4);
#else
u32 strlen(const char* text);
/* the entry of a file, by what is after the last \ of its name; NULL: there is none */
FileEntry* func_800118A4(char* path) {
    s32 length = strlen(path);
    char* name;
    char* at;
    s32 i, k;
    while (path[length - 1] != '\\' && length > 0) {
        length--;
    }
    name = path + length;
    at = name;
    for (i = 0; i < NUM_FILES && *at != 0; i++) {
        at = name;
        if (g_FileTable[i].name[0] == *name) {
            k = 0;
            while (*at != 0) {
                k++;
                at = name + k;
                if (g_FileTable[i].name[k] != *at) {
                    break;
                }
            }
        }
    }
    return *at != 0 ? NULL : &g_FileTable[i - 1];
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/video", func_800119B8);
#else
s32 func_8006459C(CdlLOC* pos);                                /* DsPosToInt, */
void func_80064060(CdlLOC* pos, s32 sectors, void* to, s32 mode); /* DsRead, */
s32 func_80064410(u8* result);                                 /* DsReadSync: the sectors left, -1: again */
void func_8001DE9C(s32 sectors, s32 pos);                      /* a bar that shows how far it is */
void func_8001DEC0(s32 left);
void func_8006456C(s32 result);                                /* exit */
extern s32 D_80088A38;
extern u8 D_80077938; /* there is such a bar */
extern s32 D_80077930;
/* Reads a file, or as much of it as *size says; 0: there is none of that name. wait: it is there when this is over */
s32 func_800119B8(char* name, void* to, s32* size, s32 wait) {
    u8 result[8];
    s32 bytes, left;
    FileEntry* file = func_800118A4(name);
    if (file == NULL) {
        return 0;
    }
    if (*(s32*)OR_RAM(size) != 0 && size != NULL) {
        bytes = *size;
    } else {
        bytes = file->size;
        if (size != NULL) {
            *size = bytes;
        }
    }
    if (to == NULL) {
        func_8006456C(0);
    }
    D_80088A38 = (bytes + 2047) / 2048;
    if (D_80077938) {
        func_8001DE9C(D_80088A38, func_8006459C(&file->pos));
    }
    func_80064060(&file->pos, D_80088A38, to, 0x80);
    if (wait) {
        do {
            WAITS();
            left = func_80064410(result);
            if (left != -1 && D_80077938) {
                func_8001DEC0(left);
            }
        } while (left != 0);
    } else {
        D_80077930 = 1;
    }
    return 1;
}
#endif
