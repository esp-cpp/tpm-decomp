#ifndef TALK_H
#define TALK_H

#include "common.h"
#include "game.h"

/* A talk: what somebody says, and up to nine answers to choose from (actor6.c begins and ends it, hud.c shows it). */
typedef struct {
    /* 0x0 */ s32 taken;  /* it has been said */
    /* 0x4 */ s32 color;  /* ANSWER_ */
    /* 0x8 */ s32 lines;
    /* 0xC */ s32 text;
} Answer; /* size = 0x10 */
#define ANSWERS 9
#define ANSWER_PLAIN 0
#define ANSWER_1 1          /* the one that can be chosen now, */
#define ANSWER_2 2          /* or was, */
#define ANSWER_NONE 3       /* (no answer: what the other one has said) */
typedef struct {
    /* 0x00 */ void* with;
    /* 0x04 */ s32 on;
    /* 0x08 */ s32 wait;    /* so many frames it is not shown */
    /* 0x0C */ s32 count;
    /* 0x10 */ s32 at;      /* the answer the buttons are at */
    /* 0x14 */ s32 chosen;  /* -1: none yet */
    /* 0x18 */ s32 blink;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 time;    /* since it was chosen */
    /* 0x24 */ s32 end;     /* (the level's time) */
    /* 0x28 */ s32 answersAt; /* then the answers come, */
    /* 0x2C */ s32 answersNow; /* or sooner */
    /* 0x30 */ s32 down;    /* the button is still down */
    /* 0x34 */ s32 color;   /* ANSWER_, of the one the buttons are at */
    /* 0x38 */ s32 lines;   /* of all together */
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s32 asks;    /* there are answers */
    /* 0x44 */ s32 speech, answerSpeech; /* what is to be heard */
    /* 0x4C */ s32 said;
    /* 0x50 */ s32 unk50[3];
    /* 0x5C */ s32 text;
    /* 0x60 */ Answer answers[ANSWERS];
} Talk; /* size = 0xF0 */
AT(Talk, blink, 0x18);
AT(Talk, asks, 0x40);
AT(Talk, text, 0x5C);
SIZE(Talk, 0xF0);
extern Talk D_800B84F4;
/* what is said in a level */
typedef struct {
    /* 0x0 */ s16 speech;
    /* 0x2 */ u16 text; /* from the texts' start on: how many lines it has, and it; '@' first: another color */
} TalkText;
#define TALK_TEXTS ((TalkText*)D_8009A9A0->unkC)
#define TALK_TEXT(I) ((u8*)D_8009A9A0->unk10 + TALK_TEXTS[I].text)
extern s32 D_8007AAD0; /* how important the talk is, 0: there is none */
extern s32 D_8007774C; /* who has the input: */
#define INPUT_TALK 4

#endif
