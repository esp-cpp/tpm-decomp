#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_800129B8);
#else
void func_80011E94(s32 volume); /* (all of the sound as loud as it can be; it does not look at the volume) */
/* 0 and 1 are the same in the end: the sound is on */
void func_800129B8(s32 off) {
    switch (off) {
    case 0:
        func_80011E94(14592);
        break;
    case 1:
        func_80011E94(0);
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_800129F4);
#else
char* strcpy(char* to, const char* from);
s32 sprintf(char* to, const char* format, ...);
s32 func_800119B8(char* name, void* to, s32* size, s32 wait); /* reads a file */
void func_80012CC4(char* name, u32* buffer);
void func_800130C0(char* name, u16* buffer);
void func_80022BA0(void* picture, s32 x, s32 y); /* to VRAM */
void func_80012034(s32 level, char* name, void* buffer); /* the sounds */
void func_80028DA8(Level* level);
void func_80012DCC(void);
void func_80012EE0(void);
void func_80012F54(void);
void func_8001300C(void);
void func_80013040(void);
void func_80013060(void);
void func_80013080(void);
void func_800130A0(void);
void func_80013138(void);
extern char D_80099118[];  /* the level's name */
extern s32 D_80077ADC;     /* the level whose pictures are in VRAM */
extern u8 D_80077938;      /* there is a bar that shows how far it is: */
extern s32 D_80077B4C;     /* the part of it that the next file is, */
extern s32 D_80077B50;     /* and all before */
extern char D_8007E24C[];  /* vram\TPAGE1.BTP */
extern char D_8007E270[];  /* levels\%s.LVL */
extern char D_8007E290[];  /* vram\%s.VRM */
extern char D_8007E2B0[];  /* vram\%s.VRJ */
extern u8 D_800BBCE4[];    /* files go here; the level stays */
extern u8 D_801FF800[];    /* the end of what can be used (the stack is after it) */
extern u8* D_80088A1C[3];  /* the packets' two buffers, and the end */
extern s32 D_8009A9A8;     /* a buffer's size, */
extern s32 D_8009912C;     /* where its second part starts */
extern s32 D_800B6F94, D_80059AC4;
/* for each level */
typedef struct {
    /* 0x0 */ s16 unk0, unk2; /* -> D_800B6F94, D_80059AC4 */
    /* 0x4 */ s32 packets; /* the most a buffer gets */
    /* 0x8 */ s32 part;    /* how much of one is the first part, / 128 */
} LevelSetup; /* size = 0xC */
SIZE(LevelSetup, 0xC);
extern LevelSetup D_80077A58[];
/* what is an offset in the file becomes an address */
#define RELOCATE(P) ((P) = (void*)((u32)(P) + (u32)D_8009A9A0))
#define NEXT_PART(PART) (D_80077B50 += D_80077B4C, D_80077B4C = (PART))
/* a level: its pictures, sounds, and itself; the memory after it is for the packets */
void func_800129F4(char* name) {
    char path[256];
    s32 size = 0;
    s32 level = D_800B6AD4;
    s32 room, most;
    u8* end;
    strcpy(D_80099118, name);
    D_80077938 = 1;
    D_80077B4C = 12;
    D_80077B50 = 0;
    if (D_80077ADC != level) {
        func_80012CC4(name, (u32*)D_800BBCE4);
    }
    func_800119B8(D_8007E24C, D_800BBCE4, &size, 1);
    func_80022BA0(D_800BBCE4, 512, 256);
    size = 0;
    NEXT_PART(12);
    if (D_80077ADC != level) {
        func_800130C0(name, (u16*)D_800BBCE4);
        D_80077ADC = level;
    }
    NEXT_PART(12);
    func_80012034(level, name, D_800BBCE4);
    NEXT_PART(36);
    sprintf(path, D_8007E270, D_80099118);
    D_8009A9A0 = (Level*)D_800BBCE4;
    func_800119B8(path, D_800BBCE4, &size, 1);
    D_80077938 = 0;
    RELOCATE(D_8009A9A0->modelPoints);
    RELOCATE(D_8009A9A0->modelFaces);
    func_80012DCC();
    func_80012EE0();
    func_80012F54();
    func_8001300C();
    func_80013060();
    func_80013080();
    func_800130A0();
    func_80013040();
    func_80013138();
    size = (size + 3) & ~3;
    end = (u8*)D_8009A9A0 + size;
    D_80059AC4 = D_80077A58[level].unk2;
    D_800B6F94 = D_80077A58[level].unk0;
    room = (D_801FF800 - end) / 2;
    most = D_80077A58[level].packets;
    if (most < room) {
        room = most;
    }
    room &= ~3;
    D_8009A9A8 = room;
    D_80088A1C[0] = end;
    D_80088A1C[1] = end + room + 4;
    D_80088A1C[2] = D_80088A1C[1] + room;
    D_8009912C = (room * D_80077A58[level].part >> 9) * 4;
    func_80028DA8(D_8009A9A0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_80012CC4);
#else
void* memcpy(void* to, const void* from, u32 n);
void func_80061934(s32 mode);               /* DrawSync */
void func_80061B48(Rect* rect, void* data); /* LoadImage */
extern u32 D_80099130[][2]; /* where pictures are in VRAM (the hand-written code knows) */
/* a level's pictures: that table, and 64 x 256 words of VRAM at a time */
void func_80012CC4(char* name, u32* buffer) {
    char path[256];
    Rect rect;
    s32 size = 0;
    s32 i, count;
    rect.x = 320;
    rect.y = 0;
    rect.w = 64;
    rect.h = 256;
    sprintf(path, D_8007E290, name);
    func_800119B8(path, buffer, &size, 1);
    size = *buffer++;
    memcpy(D_80099130, buffer, size);
    buffer += size >> 2;
    count = *buffer++;
    for (i = 0; i < count; i++) {
        rect.x = *(u16*)buffer++;
        rect.y = *(u16*)buffer++;
        func_80061B48(&rect, buffer);
        buffer += 64 * 256 / 2;
        func_80061934(0);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_80012DCC);
#else
/* what there is of an actor's kind, in the level's file */
typedef struct {
    /* 0x00 */ s32 unk0[14];
    /* 0x38 */ s16 unk38;
    /* 0x3A */ s16 animCount;
    /* 0x3C */ AnimSounds* anims;
    /* 0x40 */ Model model;
} ActorKind;
AT(ActorKind, anims, 0x3C);
AT(ActorKind, model, 0x40);
void func_80012DCC(void) {
    s32 i, k;
    RELOCATE(D_8009A9A0->unk1C);
    for (i = 0; i < D_8009A9A0->unk18; i++) {
        ActorKind* kind;
        AnimSounds* sounds;
        RELOCATE(D_8009A9A0->unk1C[i]);
        kind = D_8009A9A0->unk1C[i];
        RELOCATE(kind->model.bones);
        RELOCATE(kind->model.parts);
        RELOCATE(kind->anims);
        sounds = kind->anims;
        for (k = 0; k < kind->animCount; k++) {
            RELOCATE(sounds[k].sounds);
            RELOCATE(sounds[k].anim);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_80012EE0);
#else
void func_80012EE0(void) {
    s32 i;
    RELOCATE(D_8009A9A0->spawns);
    for (i = 0; i < D_8009A9A0->spawnCount; i++) {
        RELOCATE(D_8009A9A0->spawns[i]);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_80012F54);
#else
void func_80012F54(void) {
    s32 i;
    RELOCATE(D_8009A9A0->unk24);
    for (i = 0; i < D_8009A9A0->unk20; i++) {
        struct { s32 unk0; void* unk4; void* unk8; }* it;
        RELOCATE(D_8009A9A0->unk24[i]);
        it = D_8009A9A0->unk24[i];
        RELOCATE(it->unk8);
        if (it->unk4 != NULL) {
            RELOCATE(it->unk4);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_8001300C);
#else
void func_8001300C(void) {
    RELOCATE(D_8009A9A0->unkC);
    RELOCATE(D_8009A9A0->unk10);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_80013040);
#else
void func_80013040(void) {
    RELOCATE(D_8009A9A0->triggers);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_80013060);
#else
void func_80013060(void) {
    RELOCATE(D_8009A9A0->soundIds);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_80013080);
#else
void func_80013080(void) {
    RELOCATE(D_8009A9A0->emitters);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_800130A0);
#else
void func_800130A0(void) {
    RELOCATE(D_8009A9A0->sounds);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_800130C0);
#else
/* the level's pictures that change: as high as VRAM's upper half, from its column 320 on */
void func_800130C0(char* name, u16* buffer) {
    char path[256];
    Rect rect;
    s32 size = 0;
    sprintf(path, D_8007E2B0, D_80099118);
    func_800119B8(path, buffer, &size, 1);
    rect.x = 320;
    rect.y = 0;
    rect.w = buffer[0];
    rect.h = 256;
    func_80061B48(&rect, buffer + 2);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_80013138);
#else
/* the world, which hand-written code draws and walks on: the places of its parts, from the header's end */
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ u8 unk4, unk5[3];
    /* 0x08 */ s32 unk8, unkC, unk10, unk14, unk18;
} World; /* size = 0x1C */
SIZE(World, 0x1C);
extern s32 D_8009A9AC;
extern u8 *D_8009A998, *D_8009A990, *D_8009A994, *D_80099128, *D_8009A99C, *D_8009A9A4;
void func_80013138(void) {
    World* world;
    u8* parts;
    RELOCATE(D_8009A9A0->unk14);
    world = D_8009A9A0->unk14;
    parts = (u8*)(world + 1);
    D_8009A998 = parts;
    D_8009A9AC = world->unk4;
    D_8009A990 = parts + world->unk8;
    D_8009A994 = parts + world->unkC;
    D_80099128 = parts + world->unk10;
    D_8009A99C = parts + world->unk14;
    D_8009A9A4 = parts + world->unk18;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/load", func_800131C8);
#else
extern struct {
    /* 0x00 */ s32 state; /* 4: fades out */
    /* 0x04 */ s32 unk4[6];
} D_8009A9C0[2]; /* the music's two streams (music.c) */
extern s32 D_80077AE4, D_80077AF8, D_80077B14;
/* the music fades out, and there is no other */
void func_800131C8(void) {
    D_80077AE4 = 1;
    D_80077B14 &= ~1;
    D_8009A9C0[D_80077AF8].state |= 4;
}
#endif
