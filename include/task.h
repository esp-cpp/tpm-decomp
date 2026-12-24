#ifndef TASK_H
#define TASK_H

#include "common.h"

/* ---- tasks: the game's parts ("Player", "Enemy", "Shot", "Dialog"...), each a function that gets messages ---- */
typedef s32 (*TaskFunc)(s32 message, s32 a, s32 b);
typedef struct Task {
    /* 0x00 */ struct Task* next;
    /* 0x04 */ struct Task* prev;
    /* 0x08 */ struct Task* id;   /* (itself: what the others know it by) */
    /* 0x0C */ s32 flags;         /* 1: it did not refuse MSG_INIT (nobody asks) */
    /* 0x10 */ TaskFunc func;
    /* 0x14 */ char name[16];
} Task; /* size = 0x24 */
extern Task* D_8007A134; /* the first */
extern Task* D_8007A138; /* and the last */
extern s32 D_8007A13C;   /* there are tasks */
/* what it answers */
enum { TASK_DONE, TASK_FAILED, TASK_IGNORES };
/* messages; a and b are 0 if nothing is said */
enum {
    MSG_INIT = 1,      /* to a new task, */
    MSG_BOOT = 3,      /* to all when all are there */
    MSG_QUIT = 4,      /* (never sent) */
    MSG_LEVEL = 5,     /* a level begins, */
    MSG_LEVEL_END = 6, /* is over, */
    MSG_AGAIN = 7,     /* and begins again */
    MSG_PAUSE = 8,     /* (never sent, */
    MSG_GO_ON = 9,     /* neither) */
    MSG_SAVE = 10,     /* a: the task */
    MSG_LOAD = 11,     /* a: what sort of data it is */
    MSG_DRAW = 13,     /* b: the frame's time */
    MSG_FRAME = 14,    /* the same */
    MSG_NEW_GAME = 23,
    MSG_LOADED = 24
};
Task* func_800306A0(TaskFunc func, char* name);
s32 func_800307C4(Task* id);
s32 func_80030870(Task* id, s32 what);
s32 func_800308C8(Task* id, s32 message);
s32 func_80030974(Task* id, s32 message, s32 b);
Task* func_80030A2C(Task* id);
s32 func_80030A70(Task* id, char* to, s32 size);
Task* func_80030AC0(char* name, s32 n);

/* ---- what runs each frame, before the tasks' MSG_FRAME: the shots, the enemies, the player ---- */
typedef struct Process {
    /* 0x0 */ void (*func)(void);
    /* 0x4 */ void (*touched)(void); /* one of its bodies touches another (D_800B77C4...) */
    /* 0x8 */ s32 started;
} Process; /* size = 0xC */
#define PROCESSES 3
extern Process D_800B77A0[PROCESSES];
extern s32 D_800B7798;      /* how many there are */
extern u32 D_800B7794;      /* which one it is, */
extern Process* D_800B7790; /* the one that runs */
Process* func_80030D04(void (*func)(void));
void func_80030DA4(void);

#endif
