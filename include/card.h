#ifndef CARD_H
#define CARD_H

#include "common.h"
#include "game.h"

/* The memory card (memcard.c) */
#define SAVES 15 /* (a card has so many blocks, a saved game needs one) */
typedef struct {
    /* 0x00 */ char name[20]; /* the game's: [14] a letter that is free, [15] 'A' and the level, then its time */
    /* 0x14 */ s32 attr;
    /* 0x18 */ s32 size;
    /* 0x1C */ void* next;
    /* 0x20 */ s32 head;
    /* 0x24 */ char system[4];
} CardFile; /* size = 0x28, (libmcrd's DIRENTRY) */
SIZE(CardFile, 0x28);
typedef struct {
    /* 0x000 */ u8 unk0;
    /* 0x001 */ u8 step;     /* STEP_ */
    /* 0x002 */ u8 task;     /* what the card does: TASK_ */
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
#define CARD_OK 1 /* (and nothing else: it is there, and does nothing) */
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

#endif
