#include "common.h"
#include "file.h"
#include "snd.h"
#include "music.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_80014864);
#else
/* A piece's first sector tells where it starts again and how long it is (0: the file's length, and it does not start
 * again). It goes behind the one that plays, if there is one: that one's end comes nearer then */
void func_80014864(s32 which, s32* header) {
    D_8009AA28 = header[1];
    D_8009AA24 = header[2];
    D_8009AA2C = header[3];
    if (header[1] == 0) {
        D_8009AE90 = 0;
        D_8009AA28 = D_800B2EB0;
    } else {
        D_8009AE90 = 1;
    }
    D_800B2EB0 = 0;
    if (D_80077B14 & DISC_FOLLOWS) {
        s32 end = D_8009A9C0[D_80077AF8].at + 0x4000;
        if (end < D_8009AA20) {
            s32 next = (end + 0x5000) & ~4095;
            D_8009AA20 = end;
            if (next < D_8009AA18) {
                D_8009AA18 = next;
                D_8009A9C0[D_80077AF8 ^ 1].at = next;
            }
        }
        D_800A2E9C = D_8009AA18 + D_8009AA28;
    } else {
        D_8009AA20 = D_8009AA18 + D_8009AA28;
        D_800A2E9C = D_8009AA20;
    }
    LOC_ADD(D_800B2ED4[which].again, D_8009AA24 / 2048);
    LOC_ADD(D_800B2ED4[which].end, D_8009AA28 / 2048 + 10);
    D_80077B14 &= ~DISC_20;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_80014A54);
#else
#define CD_PAUSE 9
#define CD_READ 6
#define CD_SET_MODE 14
#define CD_DOUBLE_SPEED 0x80
#define CD_WITH_HEADERS 0x20 /* a sector's data come after 12 bytes: where it is, what it is */
void DsControl(s32 command, u8* param, u8* result);
void DsSyncCallback(void* f); /* (the symbols have it so; it is DsReadyCallback: f is told of each sector) */
/* the drive, to begin with */
void func_80014A54(s32 state) {
    u8 result[8];
    s32 mode = CD_DOUBLE_SPEED | CD_WITH_HEADERS;
    DsControl(CD_SET_MODE, (u8*)&mode, result);
    DsSyncCallback(FN(80014D74));
    D_800B2ED4[0].ring = D_800A2EB0;
    D_800B2ED4[1].ring = D_8009AE94;
    D_80077B14 = state;
    D_800B2ED4[0].size = sizeof(D_800A2EB0);
    D_800B2ED4[1].size = sizeof(D_8009AE94);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_80014AD0);
#else
#define SECTOR_ROOM 0x1000 /* a ring is full if it has no more than that */
#define CD_READY 1
s32 func_800672D8(s32 command, u8* param, void* f, s32 tries); /* DsCommand: it is done some time (-1: tried on and on) */
s32 func_80067B80(void); /* DsSystemStatus */
static s32 room(DiscStream* d) {
    return d->size - (*d->read - *d->played);
}
/* the drive, each frame: it starts when something is wanted, stops when nothing is, and goes on when there is room */
void func_80014AD0(void) {
    s32 state = D_80077B14;
    if ((state & (DISC_READS | DISC_SPEECH | DISC_MUSIC)) == DISC_READS) {
        func_800672D8(CD_PAUSE, NULL, NULL, -1);
        D_80077B14 = 0;
        state = 0;
    }
    if (state & DISC_READS) {
        if (D_800A2EA0 != 0) {
            D_80077B18++;
        }
    } else if (D_80077B14 & (DISC_SPEECH | DISC_MUSIC)) {
        if (D_80077B14 & DISC_MUSIC) {
            D_800B2EB4 = 0;
        } else {
            D_800B2EB4 = 1;
        }
        LOC_ADD(D_800B2ED4[D_800B2EB4].at, 1);
        func_800672D8(CD_READ, (u8*)&D_800B2ED4[D_800B2EB4].at, NULL, -1);
        D_80077B14 |= DISC_READS;
    }
    if ((D_80077B14 & DISC_FULL) && room(&D_800B2ED4[D_800B2EB4]) > SECTOR_ROOM) {
        D_80077B14 &= ~DISC_FULL;
        LOC_ADD(D_800B2ED4[D_800B2EB4].at, 1);
        D_80077B10 = 1;
    }
    if (D_80077B18 > 240 && (D_80077B14 & DISC_READS)) { /* four seconds without a sector: again */
        s32 mode = CD_DOUBLE_SPEED | CD_WITH_HEADERS;
        while (func_80067B80() != CD_READY) {
            WAITS();
        }
        DsControl(CD_SET_MODE, (u8*)&mode, NULL);
        func_800672D8(CD_READ, (u8*)&D_800B2ED4[D_800B2EB4].at, NULL, -1);
        D_80077B18 = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_80014D34);
#else
/* the music's turn, if the drive reads speech */
void func_80014D34(void) {
    if (D_800B2EB4 != 0 && (D_80077B14 & DISC_MUSIC)) {
        D_800B2EB4 ^= 1;
        D_80077B10 = 1;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_80014D74);
#else
#define CD_DATA_READY 1
extern s32 D_800B2EB8[3]; /* a sector's header */
extern s32 D_800B2EC4[4]; /* the start of a piece's first sector */
void func_8006461C(void* to, s32 words); /* CdGetSector: the next words of the sector */
void func_8006463C(void* to, s32 words); /* CdGetSector2: the same, and does not wait for them */
/* the ring is full (or nothing more is wanted): the other one's turn, if that is wanted */
static void other_ones_turn(void) {
    D_80077B14 |= DISC_FULL;
    if (D_80077B14 & DISC_WANTS(D_800B2EB4 ^ 1)) {
        D_800B2EB4 ^= 1;
    }
}
/* the drive has a sector */
void func_80014D74(s32 event) {
    KEPT s32 wanted; /* (DsCommand keeps the address, and may look there later) */
    DiscStream* d;
    wanted = LOC(D_800B2ED4[D_800B2EB4].at);
    if ((u8)event != CD_DATA_READY || !(D_80077B14 & DISC_READS)) {
        return;
    }
    func_8006461C(D_800B2EB8, 3);
    if ((D_800B2EB8[0] & 0xFFFFFF) != wanted) {
        if (!(D_80077B14 & DISC_FULL) && (D_80077B14 & (DISC_SPEECH | DISC_MUSIC))) {
            if (D_80077B10 != 0) {
                func_800672D8(CD_READ, (u8*)&wanted, NULL, -1);
            }
            D_80077B10 = 1;
        }
        return;
    }
    D_80077B18 = 0;
    D_80077B10 = 0;
    if (D_800B2EB4 != 0 && (D_80077B14 & DISC_SPEECH_STARTS)) {
        func_80014640();
    }
    if (D_800B2EB4 == 0 && D_800B2EB0 != 0) {
        func_8006461C(D_800B2EC4, 4);
        func_80014864(D_800B2EB4, D_800B2EC4);
        LOC_ADD(D_800B2ED4[D_800B2EB4].at, 1);
        return;
    }
    d = &D_800B2ED4[D_800B2EB4];
    func_8006463C(d->ring + (*d->read & (d->size - 1)), 512);
    *d->read += 2048;
    if (LOC(d->end) == wanted) {
        func_80013734(D_800B2EB4);
    }
    if (!(D_80077B14 & DISC_WANTS(D_800B2EB4))) {
        other_ones_turn();
    } else if (room(d) > SECTOR_ROOM) {
        D_80077B14 &= ~DISC_FULL;
        LOC_ADD(d->at, 1);
    } else {
        if (D_800A2E98 >= 0 && D_800B2EB4 == 0 && !(D_80077B14 & DISC_20) && !(D_80077B14 & DISC_FOLLOWS)) {
            func_8001389C();
        }
        other_ones_turn();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_800150E4);
#else
extern u32 D_800B3F24[8]; /* the last buttons pressed in the menu */
extern u32 D_80077B6C[8]; /* those that are the secret */
extern u32 D_80077B8C;    /* it has been found */
void func_80015214(s32 sound, s32 volume);
void func_800150E4(u32 buttons) {
    s32 same = 1;
    u32 i;
    if (D_80077B8C == 0) {
        for (i = 0; i < 7; i++) {
            D_800B3F24[i] = D_800B3F24[i + 1];
        }
        D_800B3F24[7] = buttons;
        for (i = 0; i < 8; i++) {
            if (D_800B3F24[i] != D_80077B6C[i]) {
                same = 0;
            }
        }
        if (same) {
            D_80077B8C = 0x460924;
            func_80015214(2, D_80077B3C);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_800151BC);
#else
extern u8 D_800B3BD4[4]; /* the menus one came through, the last one first */
extern s16 D_800B3BF0;   /* the menu that is to come */
/* on to another menu: back from there goes to this one */
void func_800151BC(s32 menu) {
    D_800B3BD4[3] = D_800B3BD4[2];
    D_800B3BD4[2] = D_800B3BD4[1];
    D_800B3BD4[1] = D_800B3BD4[0];
    D_800B3BD4[0] = menu;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_800151E4);
#else
/* back */
void func_800151E4(void) {
    D_800B3BF0 = D_800B3BD4[0];
    D_800B3BD4[0] = D_800B3BD4[1];
    D_800B3BD4[1] = D_800B3BD4[2];
    D_800B3BD4[2] = D_800B3BD4[3];
    D_800B3BD4[3] = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_80015214);
#else
s32 func_80012864(void);
s32 func_80012418(u32 id, s32 volume, s32 pan, s32 fixed, s32 voice);
/* a sound of the menus */
void func_80015214(s32 sound, s32 volume) {
    func_80012418(sound, volume * 16, 1, 1, func_80012864());
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_8001525C);
#else
void func_8001290C(void);
void func_8001525C(void) {
    func_8001290C();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_8001527C);
#else
/* a rectangle of one color */
typedef struct {
    /* 0x0 */ u8 next[3], words;
    /* 0x4 */ u8 r, g, b, code;
    /* 0x8 */ s16 x0, y0, x1, y1, x2, y2, x3, y3;
} FlatBox; /* size = 0x18 */
#define CODE_F4 0x28
#define CODE_SEE_THROUGH 2
extern struct {
    u8 r, g, b, pad;
} D_80077B90[]; /* the menus' colors */
void func_8001527C(s32 x, s32 y, s32 w, s32 h, s32 color, s32 seeThrough) {
    FlatBox* p = (FlatBox*)D_80088A08;
    D_80088A08 = (u8*)(p + 1);
    p->words = 5;
    p->code = CODE_F4;
    p->r = D_80077B90[color].r;
    p->g = D_80077B90[color].g;
    p->b = D_80077B90[color].b;
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w;
    p->y1 = y;
    p->x2 = x;
    p->y2 = y + h;
    p->x3 = x + w;
    p->y3 = y + h;
    if (seeThrough) {
        p->code = CODE_F4 | CODE_SEE_THROUGH;
    }
    AddPrim(D_80088A14, p);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/stream", func_80015330);
#else
void func_80061D0C(void* prim); /* DrawPrim */
s32 func_80061934(s32 how);     /* DrawSync (0: waits) */
/* 4 x 4 pixels of a color in the picture's corner, at once (func_8001B794 reads them back) */
void func_80015330(s32 color) {
    FlatBox box;
    box.words = 5;
    box.code = CODE_F4;
    box.r = D_80077B90[color].r;
    box.g = D_80077B90[color].g;
    box.b = D_80077B90[color].b;
    box.x0 = 0;
    box.y0 = 0;
    box.x1 = 4;
    box.y1 = 0;
    box.x2 = 0;
    box.y2 = 4;
    box.x3 = 4;
    box.y3 = 4;
    func_80061D0C(&box);
    func_80061934(0);
}
#endif
