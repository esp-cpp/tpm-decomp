#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_8003067C);
#else
#include "task.h"
/* 0: the first call, 1: there are tasks already */
s32 func_8003067C(void) {
    s32 again = 1;
    if (D_8007A13C == 0) {
        D_8007A13C = 1;
        again = 0;
    }
    return again;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_800306A0);
#else
char* strncpy(char* to, const char* from, u32 n);
s32 strncmp(const char* a, const char* b, u32 n);
/* a new task, behind the others */
Task* func_800306A0(TaskFunc func, char* name) {
    Task* t = func_80011CFC(sizeof(Task));
    Task* id = NULL;
    if (t != NULL) {
        t->id = t;
        t->func = func;
        t->flags &= ~(2 | 4 | 8);
        strncpy(t->name, name, sizeof(t->name));
        t->next = NULL;
        t->prev = D_8007A138;
        if (D_8007A138 != NULL) {
            D_8007A138->next = t;
        }
        D_8007A138 = t;
        if (D_8007A134 == NULL) {
            D_8007A134 = t;
        }
        switch ((*t->func)(MSG_INIT, 0, 0)) {
        case TASK_FAILED:
            t->flags &= ~1;
            break;
        case TASK_DONE:
        case TASK_IGNORES:
            t->flags |= 1;
            break;
        }
        id = t->id;
    }
    return id;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_800307C4);
#else
/* a task (NULL: each) saves what it has to */
s32 func_800307C4(Task* id) {
    s32 r = TASK_DONE;
    if (id != NULL) {
        Task* t = func_80030A2C(id);
        if (t != NULL) {
            r = (*t->func)(MSG_SAVE, (s32)id, 0);
        }
    } else {
        Task* t;
        for (t = D_8007A134; t != NULL; t = t->next) {
            (*t->func)(MSG_SAVE, (s32)t->id, 0);
        }
    }
    return r;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030870);
#else
/* and gets it back */
s32 func_80030870(Task* id, s32 what) {
    s32 r = TASK_DONE;
    if (id != NULL) {
        Task* t = func_80030A2C(id);
        if (t != NULL) {
            r = (*t->func)(MSG_LOAD, what, 0);
        }
    }
    return r;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_800308C8);
#else
/* a message to a task, or (NULL) to all, the last one first */
s32 func_800308C8(Task* id, s32 message) {
    s32 r = TASK_FAILED;
    if (id != NULL) {
        Task* t = func_80030A2C(id);
        if (t != NULL) {
            r = (*t->func)(message, 0, 0);
        }
    } else {
        Task* t;
        for (t = D_8007A138; t != NULL; t = t->prev) {
            (*t->func)(message, 0, 0);
        }
        r = TASK_DONE;
    }
    return r;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030974);
#else
/* the same with a number */
s32 func_80030974(Task* id, s32 message, s32 b) {
    s32 r = TASK_FAILED;
    if (id != NULL) {
        Task* t = func_80030A2C(id);
        if (t != NULL) {
            r = (*t->func)(message, 0, b);
        }
    } else {
        Task* t;
        for (t = D_8007A138; t != NULL; t = t->prev) {
            (*t->func)(message, 0, b);
        }
        r = TASK_DONE;
    }
    return r;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030A2C);
#else
Task* func_80030A2C(Task* id) {
    Task* t;
    for (t = D_8007A134; t != NULL; t = t->next) {
        if (t->id == id) {
            return t;
        }
    }
    return NULL;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030A70);
#else
/* a task's name; 1: there is no such task */
s32 func_80030A70(Task* id, char* to, s32 size) {
    Task* t = func_80030A2C(id);
    if (t == NULL) {
        return 1;
    }
    strncpy(to, t->name, size);
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030AC0);
#else
/* the task whose name starts like that */
Task* func_80030AC0(char* name, s32 n) {
    Task* t;
    for (t = D_8007A134; t != NULL; t = t->next) {
        if (strncmp(name, t->name, n) == 0) {
            return t->id;
        }
    }
    return NULL;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030B38);
#else
#define MENU_MUSIC 145
extern s32 D_8009AE88; /* the piece of music that is to play (music.h) */
extern u8 D_80077B35;  /* music on (options) */
void func_800131C8(void);
void func_80013314(void);
s32 func_8001337C(s32 id);
/* the music as the options want it: the menus' own (menu), or what there was */
void func_80030B38(s32 menu) {
    if (menu) {
        if (D_8009AE88 != MENU_MUSIC) {
            func_8001337C(MENU_MUSIC);
        }
        if (D_80077B35 != 0) {
            return;
        }
    }
    if (D_80077B35 == 0) {
        func_800131C8();
    } else {
        func_80013314();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030BB0);
#else
extern s32 D_800B6AD8;  /* what becomes of the level (main.c); 4: a saved game was loaded */
extern s32 D_8008640C;
s32 func_8001D910(s32 page);
s32 func_8001D79C(void);
/* the menus (menu3.c), each until it is over: the title, with the level it is to start with */
void func_80030BB0(void) {
    D_800B6AD4 = func_8001D910(0);
    if (D_800B6AD4 & 0x10) {
        D_800B6AD4 &= ~0x10;
        D_800B6AD8 = 4;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030BFC);
#else
s32 func_80030BFC(void) {
    D_8008640C = 0xFFFF;
    return func_8001D79C();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030C24);
#else
void func_80030C24(void) {
    func_8001D910(12);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030C44);
#else
s32 func_80030C44(void) {
    return func_8001D910(10);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030C64);
#else
/* the menu in a level */
s32 func_80030C64(void) {
    return func_8001D910(5);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030C84);
#else
void func_80030C84(void) {
    func_8001D910(9);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030CA4);
#else
extern s32 D_800B779C;
/* the task "Taskman": the processes */
s32 func_80030CA4(s32 message, s32 a, s32 b) {
    if (message == MSG_INIT) {
        D_800B7798 = 0;
        D_800B779C = -1;
        D_800B7794 = 0;
        D_800B7790 = NULL;
        func_8008470C(D_800B77A0, 0, sizeof(D_800B77A0));
        return TASK_DONE;
    }
    return TASK_IGNORES;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030D04);
#else
/* a new process; -1: no room */
Process* func_80030D04(void (*func)(void)) {
    u32 i;
    for (i = 0; i < PROCESSES; i++) {
        if (D_800B77A0[i].func == NULL) {
            break;
        }
    }
    if (i < PROCESSES) {
        Process* p = &D_800B77A0[i];
        func_8008470C(p, 0, sizeof(Process));
        p->func = func;
        D_800B7798++;
        return p;
    }
    return (Process*)-1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030DA4);
#else
extern s32 D_800B773C; /* frames */
void func_80030DA4(void) {
    if (D_800B7798 != 0) {
        for (D_800B7794 = 0; D_800B7794 < PROCESSES; D_800B7794++) {
            Process* p = &D_800B77A0[D_800B7794];
            if (p->func != NULL) {
                D_800B7790 = p;
                (*p->func)();
            }
        }
        func_80030974(NULL, MSG_FRAME, D_800B7780);
        D_800B773C++;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030E60);
#else
void func_80030E60(void) {
    func_80030DA4();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030E80);
#else
/* The enemies and all who walk about (actor1.c to actor6.c) */
typedef struct {
    /* 0x000 */ u8 unk0[3];
    /* 0x003 */ s8 state;
    /* 0x004 */ u8 unk4[10];
    /* 0x00E */ s16 stateBefore; /* (func_80030FA8) */
    /* 0x010 */ u8 unk10[0x11C];
} Actor; /* size = 0x12C */
SIZE(Actor, 0x12C);
#define ACTORS 40
struct List;
extern struct List* D_8007A144; /* those that are there */
extern s32 D_8007A148;          /* what their process returns */
extern Process* D_800B77F8;     /* it */
extern s32 D_800B7804;          /* they stand still */
extern s32 D_800B7818, D_800B820C;
/* four numbers that can be something else for a while (func_80040A90): what they are, until when, what they were */
extern s32 D_800B81F8[4], D_800B8214[4], D_800B8224[4];
s32 func_8003102C(void);
s32 func_800310B8(void);
s32 func_80031100(void);
s32 func_800311A0(s32 task);
s32 func_80031658(s32 what);
s32 func_80031CF4(void);
void func_80031E2C(void);
void func_8003251C(void);
s32 func_80032548(void);
s32 func_80032600(void);
void func_80038790(Actor* actor, s32 why);
struct List* func_8004E390(s32 size, s32 most);
void func_8004E424(struct List* list);
void* func_8004E4F8(struct List* list);
void* func_8004E50C(struct List* list);
/* the task "Enemy" */
s32 func_80030E80(s32 message, s32 a, s32 b) {
    s32 r = TASK_IGNORES;
    switch (message) {
    case MSG_BOOT:
        r = func_8003102C();
        break;
    case MSG_QUIT:
        r = func_800310B8();
        break;
    case MSG_NEW_GAME:
        func_8003251C();
        break;
    case MSG_LEVEL_END:
        r = func_80031100();
        break;
    case MSG_LEVEL:
        D_800B7804 = 0;
        D_800B7818 = 0;
        D_800B820C = 0;
        r = func_80032548();
        break;
    case MSG_AGAIN:
        r = func_80032600();
        break;
    case MSG_PAUSE:
        D_800B7804 = 1;
        break;
    case MSG_GO_ON:
        D_800B7804 = 0;
        break;
    case MSG_SAVE:
        r = func_800311A0(a);
        break;
    case MSG_LOAD:
        r = func_80031658(a);
        break;
    case MSG_LOADED:
        r = func_80031CF4();
        break;
    }
    return r;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030F8C);
#else
extern s32 D_8007A1C0; /* so many frames yet Activate counts for who stands there (func_8004164C): nothing else took it */
extern s32 D_8007A1C4; /* (func_8004164C as well) */
void func_80030F8C(void) {
    D_8007A1C0 = 3;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030F9C);
#else
void func_80030F9C(s32 a) {
    D_8007A1C4 = a;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030FA8);
#else
void func_80030FA8(Actor* actor) {
    actor->stateBefore = actor->state;
    actor->state = 3;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030FC4);
#else
/* and as it was before */
void func_80030FC4(Actor* actor) {
    actor->state = actor->stateBefore;
    actor->stateBefore = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030FD4);
#else
void func_80030FD4(Actor* actor) {
    actor->state = 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80030FE0);
#else
/* who has come from the level's nth spawn */
Actor* func_80030FE0(s32 n) {
    if (n < 0 || n >= D_8009A9A0->spawnCount) {
        return NULL;
    }
    return D_8009A9A0->spawns[n]->actor;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_8003102C);
#else
s32 func_8003102C(void) {
    D_800B77F8 = func_80030D04(FN(80031E2C));
    D_8007A144 = func_8004E390(sizeof(Actor), ACTORS);
    D_8007A148 = 0;
    func_8008470C(D_800B81F8, 0, sizeof(D_800B81F8));
    func_8008470C(D_800B8214, 0, sizeof(D_800B8214));
    func_8008470C(D_800B8224, 0, sizeof(D_800B8224));
    func_8003251C();
    return TASK_DONE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_800310B8);
#else
s32 func_800310B8(void) {
    if (D_8007A144 != NULL) {
        func_8004E424(D_8007A144);
    }
    D_8007A144 = NULL;
    D_8007A148 = -1;
    return TASK_DONE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/task", func_80031100);
#else
/* all of them go */
s32 func_80031100(void) {
    Actor* actor;
    if (D_8007A144 == NULL) {
        return TASK_FAILED;
    }
    func_8004E4F8(D_8007A144);
    while ((actor = func_8004E50C(D_8007A144)) != NULL) {
        func_80038790(actor, 4);
    }
    func_8008470C(D_800B81F8, 0, sizeof(D_800B81F8));
    func_8008470C(D_800B8214, 0, sizeof(D_800B8214));
    func_8008470C(D_800B8224, 0, sizeof(D_800B8224));
    return TASK_DONE;
}
#endif
