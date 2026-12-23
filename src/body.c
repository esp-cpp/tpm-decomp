#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/body", func_80029A14);
#else
extern Matrix D_800B7740; /* the camera's */
extern Skeleton* D_800B6EA8;
extern Model* D_800B6EAC;
extern Model* D_800B6EB0;
extern s32 D_80059AC4;
extern struct { s16 unk0, nearer, unk4[4]; } D_80077A58[]; /* by level: how much is added to a figure's height
                                                              * where its place in the drawing order is computed */
extern struct { u32 color; s32 unk4; } D_800792FC[];
s32 func_80058D28(s32 x, s32 y, s32 z, s32 radius); /* is it out of sight? */
void func_8002F654(Skeleton* s, Matrix* at);
void func_80059084(Skeleton* s, Matrix* at);        /* the bones' matrices */
void func_80058D98(s32* at);
u32 func_80057A24(u32 color, u32 light);
struct Hero* func_8004C144(void);
s32 func_8002ABD8(Body* b, s32 kind);
void* func_800838E4(ModelPart* part, void* packets, u32* ot, Matrix* m);
struct Hero {
    /* 0x00 */ s32 unk0[12];
    /* 0x30 */ u32 color;
    /* 0x34 */ s16 unk34[5];
    /* 0x3E */ s16 lit;
};
void func_80029A14(Skeleton* s, Matrix* at) {
    u32* const color = SCRATCH(0);
    s16* const depth = SCRATCH(4);
    u32 own = 0;
    s32 bone = 0;
    s32 i;
    ModelPart* part;
    s->drawn = 0;
    if (s->flags < 0) {
        func_8002F654(s, at);
    }
    if (func_80058D28(at->t[0] - D_800B7740.t[0], at->t[1] - D_800B7740.t[1], at->t[2] - D_800B7740.t[2],
                      ((Model*)ADDR24(s->model))->radius)) {
        s->bones->t[0] = at->t[0];
        s->bones->t[1] = at->t[1];
        s->bones->t[2] = at->t[2];
        return;
    }
    D_800B6EA8 = s;
    D_800B6EAC = ADDR24(s->model);
    D_800B6EB0 = D_800B6EAC;
    if (!(s->flags & 0x80000000)) {
        func_80059084(s, at);
        s->drawn = -1;
    }
    if (D_800B6AD4 == 4 && ((void**)D_8009A9A0->unk1C)[3] == s->body->unk4) {
        D_80059AC4 = -192;
    } else {
        D_80059AC4 = D_80077A58[D_800B6AD4].nearer;
    }
    func_80058D98(s->bones->t);
    *(s32*)SCRATCH(8) = 0;
    if (s->body->actor != NULL) {
        *color = s->body->actor->color;
    } else {
        struct Hero* hero = func_8004C144();
        u32 c = hero->color;
        if (hero->lit != 0) {
            own = c;
            c = func_80057A24(own, D_800792FC[D_800B6AD4].color);
            bone = func_8002ABD8(s->body, 1);
        }
        *color = c;
    }
    for (i = 0; i < D_800B6EAC->boneCount; i++) {
        s32 n = D_800B6EAC->bones[i].part;
        if ((own != 0 && i == bone) || n == -1 || ((D_800B6EA8->flags >> i) & 1) || ((D_800B6EA8->hidden >> i) & 1)) {
            continue;
        }
        part = &D_800B6EB0->parts[n];
        if (D_80088A2C - D_80088A08 < (part->points + part->quads * 5) * 8) {
            break;
        }
        D_80088A08 = func_800838E4(part, D_80088A08, D_80088A14 + 2, &D_800B6EA8->bones[i]);
    }
    if (own != 0) {
        part = &D_800B6EB0->parts[D_800B6EAC->bones[bone].part];
        if (D_80088A2C - D_80088A08 >= (part->points + part->quads * 5) * 8) {
            *color = own;
            *depth -= 20;
            D_80088A08 = func_800838E4(part, D_80088A08, D_80088A14 + 2, &D_800B6EA8->bones[bone]);
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/body", func_80029E64);

INCLUDE_ASM("asm/us/nonmatchings/body", func_80029F10);

INCLUDE_ASM("asm/us/nonmatchings/body", func_80029FC4);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002A1A0);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/body", func_8002A37C);
#else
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
void func_8002E5E0(void* sound, s16* owner, s16* at);
void func_8002A37C(Unk8002A37C* obj, s32 n, s32 step) {
    AnimTrack* track = &obj->unk0->anim->tracks[n];
    AnimSeq* anim = track->anim;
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

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002A510);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002A574);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002A814);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002A858);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002AA60);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002AAC8);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002AB74);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/body", func_8002ABD8);
#else
/* the model's bone of that kind (0 if there is none) */
s32 func_8002ABD8(Body* b, s32 kind) {
    Model* m = ADDR24(b->skeleton->model);
    s32 i;
    for (i = 0; i < m->boneCount; i++) {
        if (m->bones[i].kind == kind) {
            return i;
        }
    }
    return 0;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002AC38);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002AD18);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002ADA4);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002ADF0);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002AE50);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002B5F0);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002B6F8);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002B76C);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002B7B4);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002B7F8);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002B840);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002B884);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002B8FC);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002B950);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002BA78);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002BC08);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002BD9C);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002BE64);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002BF64);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002C464);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002C4E4);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002C548);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002C6DC);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002CA5C);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002CB74);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002CBE4);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002D1D8);

INCLUDE_ASM("asm/us/nonmatchings/body", func_8002D304);
