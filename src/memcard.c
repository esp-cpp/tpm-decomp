#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001ED1C);
#else
/* The memory card: one task at a time that goes on in the background, func_8001F324 looks after it each frame. */
#define SAVES 15 /* (a card has so many blocks, a saved game needs one) */
typedef struct {
    /* 0x00 */ char name[20];
    /* 0x14 */ s32 attr;
    /* 0x18 */ s32 size;
    /* 0x1C */ void* next;
    /* 0x20 */ s32 head;
    /* 0x24 */ char system[4];
} CardFile; /* size = 0x28, (libmcrd's DIRENTRY) */
SIZE(CardFile, 0x28);
typedef struct {
    /* 0x000 */ u8 unk0;
    /* 0x001 */ u8 step;
    /* 0x002 */ u8 task;     /* what the card does */
    /* 0x003 */ u8 load;     /* 1: file `file` is wanted */
    /* 0x004 */ u8 file;
    /* 0x005 */ u8 save;     /* 1: `name` is to be written */
    /* 0x006 */ char name[34];
    /* 0x028 */ s32 state;   /* CARD_ */
    /* 0x02C */ s32 fileCount;
    /* 0x030 */ u8 free;     /* blocks */
    /* 0x034 */ s32 result;
    /* 0x038 */ CardFile files[SAVES];
    /* the game's among them, sorted; 0: a new one */
    /* 0x290 */ u16 count;
    /* 0x292 */ u8 level[16]; /* (255: a new one) */
    /* 0x2A2 */ u8 index[16]; /* in files */
    /* 0x2B2 */ u8 hours[16], minutes[16];
    /* 0x2D4 */ s32 error;
    /* 0x2D8 */ s32 unk2D8;
} Card;
AT(Card, files, 0x38);
AT(Card, count, 0x290);
AT(Card, error, 0x2D4);
SIZE(Card, 0x2DC);
enum { STEP_START, STEP_READY, STEP_LIST, STEP_SAVED };
enum { TASK_NONE, TASK_ACCEPT, TASK_EXIST, TASK_LOAD, TASK_SAVE };
#define CARD_OK 1
#define CARD_NOT_FORMATTED 4
#define CARD_NEW 0x10 /* another one than before */
#define CARD_BAD 0x20
#define CARD_NONE 0x40
#define CARD_LOADS 0x80
#define CARD_LOADED 0x100
#define CARD_SAVES 0x200
#define CARD_SAVED 0x400
#define CARD_WRONG_FILE 0x800
extern Card D_800B3F74;
extern s32 D_800B3F6C, D_800B3F70; /* what the card did, and how that went (nobody asks) */
extern u8 D_800B3BD9;
void MemCardInit(s32 val);
void MemCardStart(void);
void MemCardStop(void);
s32 MemCardSync(s32 mode, s32* cmds, s32* rslt);
s32 MemCardExist(s32 chan);
s32 MemCardAccept(s32 chan);
s32 MemCardOpen(s32 chan, char* file, s32 flag);
void MemCardClose(void);
s32 MemCardReadFile(s32 chan, char* file, void* adrs, s32 ofs, s32 bytes);
s32 MemCardWriteFile(s32 chan, char* file, void* adrs, s32 ofs, s32 bytes);
s32 MemCardGetDirentry(s32 chan, char* name, CardFile* dir, s32* files, s32 ofs, s32 max);
s32 MemCardCreateFile(s32 chan, char* file, s32 blocks);
s32 MemCardDeleteFile(s32 chan, char* file);
s32 MemCardFormat(s32 chan);
s32 MemCardUnformat(s32 chan);
s32 func_8001ED1C(s32 a) {
    return D_800B3BD9 == a;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001ED34);
#else
void func_8001ED34(void) {
    MemCardInit(1);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001ED54);
#else
void func_8001ED54(void) {
    MemCardSync(0, &D_800B3F6C, &D_800B3F70);
    func_8008470C(&D_800B3F74, 0, sizeof(D_800B3F74));
    D_800B3F74.free = SAVES;
    MemCardStart();
    MemCardSync(0, &D_800B3F6C, &D_800B3F70);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001EDD4);
#else
/* A saved game: a file of one block, first what the console shows of it, */
typedef struct {
    char text[64]; /* (Shift-JIS) */
} SaveTitle;
typedef struct {
    u8 colors[32], pictures[3][128];
} SaveIcon;
typedef struct {
    /* 0x000 */ u8 magic[2]; /* "SC" */
    /* 0x002 */ u8 type;     /* 0x13: three pictures */
    /* 0x003 */ u8 blocks;
    /* 0x004 */ SaveTitle title;
    /* 0x044 */ u8 unk44[28];
    /* 0x060 */ SaveIcon icon;
} SaveHeader; /* size = 0x200 */
SIZE(SaveHeader, 0x200);
/* then the game's */
typedef struct {
    s32 unk0[6];
} Options;
typedef struct {
    s32 unk0[2];
    u8 unk8;
} Unk8007A0A0;
typedef struct {
    /* 0x0000 */ SaveHeader header;
    /* 0x0200 */ u32 magic;
    /* 0x0204 */ Options options;
    /* 0x021C */ s32 unk21C[2];
    /* 0x0224 */ s32 time; /* the level's */
    /* 0x0228 */ u8 unk228;
    /* 0x022C */ s32 unk22C;
    /* 0x0230 */ u8 state[0x1DD0]; /* the level's and everybody's in it (func_80051708) */
} Save; /* size = 0x2000 */
AT(Save, unk22C, 0x22C);
SIZE(Save, 0x2000);
#define SAVE_MAGIC 0x99081000
extern Save D_801FD800;
extern SaveIcon D_8007874C;
void func_8001EDD4(SaveTitle* title, SaveHeader* h) {
    h->magic[0] = 'S';
    h->magic[1] = 'C';
    h->type = 0x13;
    h->blocks = 1;
    h->title = *title;
    func_8008470C(h->unk44, 0, sizeof(h->unk44));
    h->icon = D_8007874C;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001EF58);
#else
void func_8001F0A0(Save* s);
void func_8001EF58(char* name, SaveTitle* title) {
    func_8001EDD4(title, &D_801FD800.header);
    func_8001F0A0(&D_801FD800);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001EF8C);
#else
void func_8001EF8C(char* name) {
    MemCardSync(0, &D_800B3F6C, &D_800B3F70);
    MemCardDeleteFile(0, name);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001EFD0);
#else
s32 func_8001EFD0(s32 chan) {
    s32 error;
    MemCardSync(0, &D_800B3F6C, &D_800B3F70);
    error = MemCardFormat(chan);
    D_800B3F74.state = 0;
    D_800B3F74.step = STEP_START;
    MemCardSync(0, &D_800B3F6C, &D_800B3F70);
    return error;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001F050);
#else
s32 func_8001F050(s32 chan) {
    s32 error;
    MemCardSync(0, &D_800B3F6C, &D_800B3F70);
    error = MemCardUnformat(chan);
    D_800B3F74.state = 0;
    D_800B3F74.step = STEP_START;
    return error;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001F0A0);
#else
extern Options D_80077B34;
extern Unk8007A0A0 D_8007A0A0;
extern s32 D_8009AE90;
void func_80051708(void* to, s32 size); /* what is in the level, packed */
void func_8001F0A0(Save* s) {
    s->magic = SAVE_MAGIC;
    s->options = D_80077B34;
    s->unk22C = D_8009AE90;
    s->unk21C[0] = D_8007A0A0.unk0[0];
    s->unk21C[1] = D_8007A0A0.unk0[1];
    s->unk228 = D_8007A0A0.unk8;
    s->time = D_8009A9A0->time;
    func_80051708(s->state, 0x1DCC);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001F14C);
#else
void func_80010000(s32 a);
/* what does not need the level, from a file that was read; 0: it is no saved game */
s32 func_8001F14C(Save* s) {
    if (s->magic != SAVE_MAGIC) {
        return 0;
    }
    func_80010000(1);
    D_80077B34 = s->options;
    D_8009AE90 = s->unk22C;
    D_8007A0A0.unk0[0] = s->unk21C[0];
    D_8007A0A0.unk0[1] = s->unk21C[1];
    D_8007A0A0.unk8 = s->unk228;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001F1F4);
#else
s32 func_80051BD8(void* from);
/* and the rest, when the level is there */
s32 func_8001F1F4(void) {
    s32 ok = func_80051BD8(D_801FD800.state);
    D_8009A9A0->time = D_801FD800.time;
    return ok;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001F228);
#else
void func_8001F324(void);
/* 0: stop, 1: start, 2: go on */
void func_8001F228(s32 what) {
    switch (what) {
    case 0:
        MemCardSync(0, &D_800B3F6C, &D_800B3F70);
        MemCardStop();
        MemCardSync(0, &D_800B3F6C, &D_800B3F70);
        break;
    case 1:
        func_8001ED54();
        D_800B3F74.unk0 = 0;
        D_800B3F74.state = 0;
        D_800B3F74.step = STEP_START;
        D_800B3F74.task = TASK_NONE;
        break;
    case 2:
        func_8001F324();
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001F2D8);
#else
extern char* D_8007804C; /* "BASLUS-00884PM000000" */
/* is a file one of the game's? */
s32 func_8001F2D8(char* name) {
    u32 i;
    if (name == NULL) {
        return 0;
    }
    for (i = 0; i < 14; i++) {
        if (name[i] != D_8007804C[i]) {
            return 0;
        }
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001F324);
#else
extern char D_8007FA54[]; /* "*" */
static inline void swap(u8* a, u8* b) {
    u8 c = *a;
    *a = *b;
    *b = c;
}
void func_8001F324(void) {
    Card* const c = &D_800B3F74;
    s32 r = MemCardSync(1, &D_800B3F6C, &D_800B3F74.error);
    c->result = r;
    if (r == 0) {
        return; /* (busy) */
    }
    if (r == 1 && c->task != TASK_NONE && c->task <= TASK_SAVE) {
        switch (c->error) {
        case 0:
            if (c->task == TASK_ACCEPT) {
                c->step = STEP_LIST;
            } else if (c->task == TASK_LOAD) {
                c->task = TASK_EXIST;
                c->state &= ~CARD_LOADS;
                c->state |= func_8001F14C(&D_801FD800) ? CARD_LOADED : CARD_WRONG_FILE;
            } else if (c->task == TASK_SAVE) {
                c->task = TASK_EXIST;
                c->state = (c->state & ~CARD_SAVES) | CARD_SAVED;
                MemCardClose();
                c->step = STEP_SAVED;
            }
            c->state |= CARD_OK;
            break;
        case 1:
            c->state = CARD_NONE;
            break;
        case 2:
            c->state = CARD_BAD;
            break;
        case 3:
            c->state = (c->state | CARD_NEW | CARD_OK) & ~(CARD_NONE | CARD_BAD);
            break;
        case 4:
            c->state = (c->state | CARD_NOT_FORMATTED | CARD_OK) & ~(CARD_BAD | CARD_NEW | 8);
            break;
        }
        if (c->state & CARD_NEW) {
            c->step = c->task == TASK_EXIST ? STEP_START : STEP_LIST;
        }
    }
    switch (c->step) {
    case STEP_START:
        c->step = STEP_READY;
        c->state = 0;
        c->task = TASK_ACCEPT;
        c->fileCount = 0;
        MemCardAccept(0);
        break;
    case STEP_READY:
        if (c->load) {
            c->load = 0;
            c->task = TASK_LOAD;
            D_801FD800.magic = 0;
            c->state |= CARD_LOADS;
            MemCardReadFile(0, c->files[c->file].name, &D_801FD800, 0, sizeof(Save));
        } else if (c->save) {
            c->save = 0;
            c->task = TASK_SAVE;
            c->state |= CARD_SAVES;
            if (MemCardOpen(0, c->name, 2) == 5 && MemCardCreateFile(0, c->name, 1) == 0) {
                MemCardWriteFile(0, c->name, &D_801FD800, 0, sizeof(Save));
            }
        } else {
            c->task = TASK_EXIST;
            MemCardExist(0);
        }
        break;
    case STEP_LIST:
        c->step = STEP_READY;
        c->state &= CARD_NEW;
        r = MemCardGetDirentry(0, D_8007FA54, c->files, &c->fileCount, 0, SAVES);
        c->result = r;
        if (r == 0) {
            u32 n = 1;
            s32 blocks = 0;
            u32 i;
            s32 swapped;
            c->level[0] = 255;
            for (i = 0; i < (u32)c->fileCount; i++) {
                char* name = c->files[i].name;
                u32 size = c->files[i].size;
                blocks += (size + ((size + 0x1FFF) & 0x1FFF)) >> 13;
                if (func_8001F2D8(name)) {
                    c->level[n] = name[15] - 'A';
                    c->index[n] = i;
                    c->hours[n] = (name[16] - '0') * 10 + name[17] - '0';
                    c->minutes[n] = (name[18] - '0') * 10 + name[19] - '0';
                    n++;
                }
            }
            if (n > 2) {
                do {
                    swapped = 0;
                    for (i = 1; i < n - 1; i++) {
                        u32 k = i + 1;
                        if (c->level[k] < c->level[i] ||
                            (c->level[k] == c->level[i] &&
                             (c->hours[k] < c->hours[i] ||
                              (c->hours[k] == c->hours[i] && c->minutes[k] < c->minutes[i])))) {
                            swap(&c->level[i], &c->level[k]);
                            swap(&c->index[i], &c->index[k]);
                            swap(&c->minutes[i], &c->minutes[k]);
                            swap(&c->hours[i], &c->hours[k]);
                            swapped = 1;
                        }
                    }
                } while (swapped);
            }
            c->count = n;
            c->free = SAVES - blocks;
        } else if (r == 4) {
            c->step = STEP_START;
        }
        break;
    case STEP_SAVED:
        c->step = STEP_LIST;
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001F958);
#else
/* load that file */
void func_8001F958(s32 file) {
    D_800B3F74.load = 1;
    D_800B3F74.file = file;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/memcard", func_8001F970);
#else
char* strcpy(char* to, const char* from);
/* save */
void func_8001F970(char* name, SaveTitle* title) {
    strcpy(D_800B3F74.name, name);
    func_8001EF58(name, title);
    D_800B3F74.save = 1;
}
#endif
