#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002D400);
#else
/* Up to four numbers, a byte each: a bit is set for them in a table of the level's. */
extern u32* D_8009A9A4;
void func_8002D400(u32* what) {
    if (what != NULL) {
        u32* p = ADDR24(what[0]);
        if ((what[0] & 0xFFFFFF) != 0 && (p[0] & 0x40000)) {
            s32 list = p[2];
            s32 i;
            for (i = 0; i < 4; i++) {
                s32 n = list & 0xFF;
                list >>= 8;
                if (n == 0) {
                    break;
                }
                D_8009A9A4[n - 1] |= 0x4000;
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002D470);
#else
void func_8002D470(s32 list) {
    s32 i;
    for (i = 0; i < 4; i++) {
        s32 n = list & 0xFF;
        list >>= 8;
        if (n == 0) {
            break;
        }
        D_8009A9A4[n - 1] |= 0x4000;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002D4B4);
#else
/* What has become of the level's blocks, in saved games (hand-written: func_80054D44 packs it, how far; func_80054E7C) */
u8* func_80054D44(void* to);
void func_80054E7C(void* from);
struct Task;
s32 func_80051DA4(struct Task* task, s32 size, s32 version);
s32 func_80051E0C(void* data, s32 size);
s32 func_80051E84(void* to, s32 size);
#define BLOCKS_VERSION 0x100
s32 func_8002D4B4(struct Task* task) {
    u32 packed[128];
    s16 size = func_80054D44(packed) - (u8*)packed;
    func_80051DA4(task, size, BLOCKS_VERSION);
    func_80051E0C(&size, sizeof(size));
    func_80051E0C(packed, size);
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002D524);
#else
s32 func_8002D524(s32 version) {
    u32 packed[128];
    s16 size;
    if (version != BLOCKS_VERSION) {
        return 1;
    }
    if (func_80051E84(&size, sizeof(size)) != sizeof(size)) {
        return 1;
    }
    if (func_80051E84(packed, size) != size) {
        return 1;
    }
    func_80054E7C(packed);
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002D58C);
#else
/* What a point stands on or is near: the level's faces near it, the nearest is kept. */
void func_8005FE28(SVec* at, s32 radius, s32 how, SVec* to, s32 margin); /* the faces of a part of the level, */
void* func_8005F880(s32 a, s32 b, s32 c);           /* one after the other */
void func_80057398(void* face, FaceHit* hit);
s32 func_8002D748(void* face, SVec* at);
void func_8002D58C(SVec* at, FaceHit* hit) {
    void* face;
    hit->face = 0;
    hit->distance = FAR_AWAY;
    hit->size = FAR_AWAY;
    hit->nearest = FAR_AWAY;
    hit->below = FAR_AWAY;
    func_8005FE28(at, 0, 0, NULL, 0);
    while ((face = func_8005F880(9, 0, 0)) != NULL) {
        s32 d = func_8002D748(face, at);
        s32 size = ABS(d);
        if (d < 0 && size < ABS(hit->below)) {
            hit->below = d;
        }
        if (size < ABS(hit->nearest) && d < 0x100) {
            hit->nearest = d;
        }
        if ((hit->size > 64 && size < hit->size && d < 0x100) || (d < 64 && hit->distance < d)) {
            func_80057398(face, hit);
            hit->distance = d;
            hit->size = size;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002D748);
#else
s32 func_8005A09C(SVec* at, void* face); /* is the point over the face? */
s32 func_8005A1B0(void);                 /* and how far from it */
s32 func_8002D748(void* face, SVec* at) {
    if (func_8005A09C(at, face) == 0) {
        return FAR_AWAY;
    }
    return func_8005A1B0();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002D788);
#else
s32 func_80057418(SVec* a, SVec* b, s32 c, s32 d, s32 e, s32 f, s32 g);
/* is there a face between the two (0: no), FAR_AWAY if they are too far apart */
static s32 are_near(SVec* a, SVec* b) {
    s16 dx = a->x - b->x;
    s16 dy = a->y - b->y;
    s16 dz = a->z - b->z;
    return ABS(dx) < 0x4000 && ABS(dy) < 0x4000 && ABS(dz) < 0x4000;
}
s32 func_8002D788(SVec* a, SVec* b) {
    if (!are_near(a, b)) {
        return FAR_AWAY;
    }
    return func_80057418(a, b, 0, 1, 0, 3, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002D878);
#else
s32 func_8002D878(SVec* a, SVec* b) {
    if (!are_near(a, b)) {
        return FAR_AWAY;
    }
    return func_80057418(a, b, 0, 1, 18, 3, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002D96C);
#else
#define VOICE_VOLUME_MOST 14417
s32 func_8002D96C(s32 volume) {
    u32 v = (u32)(volume * D_80077B3C) >> 2;
    return v > VOICE_VOLUME_MOST ? VOICE_VOLUME_MOST : v;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002D99C);
#else
/* the sound's number in the bank (0x8000: by the level's list) */
s32 func_8002D99C(s32 id) {
    if (id & 0x8000) {
        return D_8009A9A0->soundIds[id & 0x7FFF];
    }
    return id;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002D9D8);
#else
s32 func_8002DAA4(void);
s32 func_8002DAF8(void);
s32 func_8002DB34(void);
s32 func_8002DB98(void);
s32 func_8002DBD8(void);
void func_80012778(void);
void func_8001C808(void);
/* the sound's part of what the main loop tells everybody */
s32 func_8002D9D8(s32 what) {
    s32 r = 2;
    switch (what) {
    case 1:
        r = func_8002DAA4();
        break;
    case 2:
        r = func_8002DAF8();
        break;
    case 5:
        r = func_8002DB34();
        break;
    case 6:
        r = func_8002DB98();
        break;
    case 8:
    case 9:
        r = 0;
        break;
    case 13:
        r = 0;
        if (D_8007A0F4 == 1) {
            r = func_8002DBD8();
        }
        func_80012778();
        func_8001C808();
        break;
    }
    return r;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DAA4);
#else
extern s32 D_8007A0E4;
void func_8002DCC8(void);
s32 func_8002DAA4(void) {
    if (D_8007A0F4 == 1) {
        return 1;
    }
    D_8007A0E4 = -1;
    func_8002DCC8();
    D_8007A0F4 = 1;
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DAF8);
#else
void func_8002E460(void);
s32 func_8002DAF8(void) {
    if (D_8007A0F4 != 0) {
        func_8002E460();
        D_8007A0F4 = 0;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DB34);
#else
extern s32 D_8007A0EC; /* a level's sounds are to be heard */
s32 func_8002DC30(void);
void func_8002DC74(s16* at);
void func_800129B8(s32 a);
s32 func_8002DB34(void) {
    if (D_8007A0F4 != 0) {
        func_8002DCC8();
        if (func_8002DC30() == 0) {
            func_8002DC74(D_8007A08C->at);
            func_800129B8(0);
            return 0;
        }
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DB98);
#else
s32 func_8002DB98(void) {
    if (D_8007A0F4 != 0) {
        func_8002E460();
        D_8007A0EC = 0;
        return 0;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DBD8);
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

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DC30);
#else
s32 func_8002DC30(void) {
    if (D_8007A0F4 != 0) {
        func_8002E460();
        D_8007A0EC = 1;
        return 0;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DC74);
#else
/* sounds are heard from there */
void func_8002DC74(s16* at) {
    D_800B7024.source = at;
    D_800B7024.unkC = D_8007A08C->unk1C;
    if (at != NULL) {
        D_800B7024.x = at[0];
        D_800B7024.y = at[1];
        D_800B7024.z = at[2];
    } else {
        D_800B7024.x = 0;
        D_800B7024.y = 0;
        D_800B7024.z = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DCC8);
#else
void func_8001290C(void);
#define VOICES 24
#define FIRST_VOICE 6 /* (those before it are the music's) */
void func_8002DCC8(void) {
    s32 i;
    func_8001290C();
    for (i = FIRST_VOICE; i < VOICES; i++) {
        SndChannel* ch = &D_800B70C0[i];
        func_8002E3C8(i);
        ch->unk0 = 0;
        ch->id = 0;
        ch->flags = SND_FREE;
        ch->voice = i;
        ch->volume = 0;
        ch->unk14 = 0;
        ch->range = 0;
        ch->distance = 0;
        ch->x = 0;
        ch->y = 0;
        ch->z = 0;
        ch->unk28 = 0;
        ch->owner = NULL;
        ch->source = NULL;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DE24);
#else
void func_8002DFD0(s32 sound, s16* owner);
s32 func_8002E0E0(SoundDef* def, s16* at);
/* one of the level's sounds; the owner gets its channel */
void func_8002DE24(s32 sound, s16* owner, s16* at, s32 what) {
    if (sound > 0 && sound < D_8009A9A0->soundCount) {
        SoundDef* def = &D_8009A9A0->sounds[sound];
        if (def->flags & (SND_SPEECH | SND_MUSIC)) {
            func_8002DFD0(sound, owner);
        } else {
            s32 voice = func_8002E0E0(def, at);
            if (voice >= FIRST_VOICE) {
                if (what == 16) {
                    D_800B70C0[voice].flags |= 0x100000;
                }
                D_800B70C0[voice].owner = owner;
                if (owner != NULL) {
                    *owner = voice;
                }
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DF5C);
#else
void func_8002DF5C(s32 sound, s16* owner, s16* at) {
    if (D_8009A9A0->sounds[sound].flags & 1) {
        at = NULL;
    }
    func_8002DE24(sound, owner, at, 16);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DFB0);
#else
void func_8002DFB0(s32 sound, s16* owner, s16* at) {
    func_8002DE24(sound, owner, at, 1);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002DFD0);
#else
extern s32 D_8007A0D4, D_8007A0D8; /* the last piece of music: its track, its number */
extern s32 D_8007A0DC, D_8007A0E0; /* and of speech */
extern u8 D_80077B35;              /* music and speech on (options) */
void func_80013408(s32 id);
void func_8001337C(s32 id);
void func_8002DFD0(s32 sound, s16* owner) {
    if (sound > 0 && sound < D_8009A9A0->soundCount) {
        SoundDef* def = &D_8009A9A0->sounds[sound];
        if (def->flags & SND_SPEECH) {
            if (D_8007A0DC != def->track && D_80077B35 != 0) {
                D_8007A0DC = def->track;
                D_8007A0E0 = def->id;
                *owner = 1;
                func_80013408(def->id);
            }
        } else if (def->flags & SND_MUSIC) {
            if (D_80077B35 == 0) {
                *owner = -1;
            } else if (D_8007A0D4 != def->track) {
                D_8007A0D4 = def->track;
                D_8007A0D8 = def->id;
                *owner = 1;
                func_8001337C(def->id);
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E0E0);
#else
s32 func_8002E9EC(s32 voice, SoundDef* def);
s32 func_8002D96C(s32 volume);
s32 func_8002D99C(s32 id);
s32 func_80012418(s32 id, s32 volume, s32 c, s32 d, s32 voice);
/* a sound begins, on a channel that is free: which one; -1: none, or it is too far away */
s32 func_8002E0E0(SoundDef* def, s16* at) {
    s32 fixed = 0;
    s32 found = -1;
    s32 id = def->id;
    s32 i;
    if (D_8007A0F4 == 0) {
        return -1;
    }
    if (at != NULL) {
        s32 dx = at[0] - D_800B7024.x;
        s32 dy = at[1] - D_800B7024.y;
        s32 dz = at[2] - D_800B7024.z;
        if (def->range * def->range < dx * dx + dy * dy + dz * dz) {
            return -1;
        }
    }
    if (id == -1) {
        return -1;
    }
    id = func_8002D99C(id);
    if (def->flags & SND_ONCE) {
        for (i = FIRST_VOICE; i < VOICES; i++) {
            if (D_800B70C0[i].id == id) {
                return -1;
            }
        }
    }
    if ((def->flags & (SND_FADES | SND_FIXED)) == SND_FIXED) {
        fixed = 1;
    }
    for (i = FIRST_VOICE; i < VOICES; i++) {
        SndChannel* ch = &D_800B70C0[i];
        if (func_8002E984(i) == 2 && ch->id != -1) {
            func_8002E42C(ch);
        }
        if (ch->flags & SND_FREE) {
            s32 volume;
            ch->id = id;
            ch->source = at;
            at = OR_RAM(at);
            ch->x = at[0];
            ch->y = at[1];
            ch->z = at[2];
            if (func_8002E9EC(i, def) == 0) {
                return -1;
            }
            volume = 0;
            if (!(ch->flags & SND_FADES)) {
                volume = func_8002D96C(ch->volume);
            }
            i = func_80012418(def->id, volume, 0, 0, i);
            if (i == VOICES) {
                return -1;
            }
            func_8002E718(i, 1);
            found = i;
            break;
        }
    }
    if (fixed == 1) {
        D_800B70C0[found].flags |= SND_FIXED;
    }
    return found;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E3C8);
#else
void func_800128B4(s32 voice);
/* silence */
void func_8002E3C8(s32 voice) {
    if ((u32)voice < VOICES) {
        SndChannel* ch = &D_800B70C0[voice];
        func_800128B4(voice);
        if (ch->id != 0) {
            func_8002E42C(ch);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E42C);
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

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E460);
#else
void func_8002E460(void) {
    s32 i;
    func_8001290C();
    for (i = FIRST_VOICE; i < VOICES; i++) {
        func_8002E3C8(i);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E49C);
#else
/* for the next sound that is made up (SND_OWN_VOLUME): 0 how loud, 3 how far it is heard */
extern s32 D_8007A0C0, D_8007A0C4, D_8007A0C8, D_8007A0CC;
void func_8002E49C(s32 what, s32 value) {
    switch (what) {
    case 0:
        D_8007A0C0 = value;
        break;
    case 1:
        D_8007A0C4 = value;
        break;
    case 2:
        D_8007A0C8 = value;
        break;
    case 3:
        D_8007A0CC = value;
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E4F0);
#else
extern SoundDef D_8007A0B0; /* a made up sound's first values */
s32 func_8002E4F0(s32 unused, s32 id, s16* owner, s16* at, s32 flags) {
    if (!(flags & SND_SPEECH) && !(flags & SND_MUSIC)) {
        SoundDef def;
        s32 voice;
        if (D_8007A0F4 == 0) {
            return -1;
        }
        def = D_8007A0B0;
        def.flags = flags;
        if (flags & SND_OWN_VOLUME) {
            def.volume = D_8007A0C0;
            def.range = D_8007A0CC;
        }
        def.id = id & 0xFFFF;
        voice = func_8002E0E0(&def, at);
        if (owner != NULL) {
            *owner = voice;
        }
        if (voice >= 0) {
            D_800B70C0[voice].owner = owner;
            return voice;
        }
    }
    return -1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E5E0);
#else
void func_8002E5E0(void* sound, s16* owner, s16* at) {
    if (D_8007A0F4 != 0) {
        s32 voice = func_8002E0E0(sound, at);
        if (owner != NULL) {
            *owner = voice;
        }
        if (voice >= 0) {
            D_800B70C0[voice].owner = owner;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E658);
#else
void func_8002E658(void) {
    D_800B7024.x = D_800B7024.source[0];
    D_800B7024.y = D_800B7024.source[1];
    D_800B7024.z = D_800B7024.source[2];
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E68C);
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
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E718);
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

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E88C);
#else
void func_8002EA54(s32 voice);
/* how loud a sound is by its distance; one whose voice is done gets marked for func_8002E42C */
void func_8002E88C(s32 voice, s16* at, s16* listener) {
    if (D_800B70C0[voice].flags & 2) {
        SpuVolume volume;
        u32 loud = D_800B70C0[voice].range - D_800B70C0[voice].distance;
        if (loud > D_800B70C0[voice].range) {
            loud = 0;
        } else {
            loud = (loud << 14) / D_800B70C0[voice].range;
        }
        loud = loud * D_80077B3C >> 8;
        if (loud > 14417) {
            loud = 14417;
        }
        volume.left = loud;
        volume.right = loud;
        func_800126A8(voice, &volume);
    }
    switch (func_8002E984(voice)) {
    case 4:
    case 8:
        break;
    default:
        func_8002EA54(voice);
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E984);
#else
/* what a channel is at: 2 its voice is done, 4 it plays, 8 it plays on and on */
s32 func_8002E984(s32 voice) {
    if (!func_8001289C(voice)) {
        return 2;
    }
    return (D_800B70C0[voice].flags & SND_LOOPS) ? 8 : 4;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002E9EC);
#else
/* the channel gets the sound's values */
s32 func_8002E9EC(s32 voice, SoundDef* def) {
    SndChannel* ch = &D_800B70C0[voice];
    ch->unk0 = voice;
    ch->flags = def->flags & ~4 & ~SND_FREE;
    ch->id = def->id;
    ch->volume = def->volume;
    ch->range = def->range;
    ch->distance = 0;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002EA54);
#else
void func_8002EA54(s32 voice) {
    SndChannel* ch = &D_800B70C0[voice];
    ch->unk0 = voice;
    ch->flags |= 0x20000;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002EA8C);
#else
void func_8002DE24(s32 sound, s16* owner, s16* at, s32 what);
/* the level's own sounds: each now and then, if its place is not too far away */
void func_8002EA8C(void) {
    SVec here;
    Emitter* e = D_8009A9A0->emitters;
    s32 count = D_8009A9A0->emitterCount;
    s32 i;
    here.x = D_800B7024.x;
    here.y = D_800B7024.y;
    here.z = D_800B7024.z;
    for (i = 0; i < count; i++, e++) {
        s32 now, dx, dy, dz;
        SoundDef* s;
        if (!e->on) {
            continue;
        }
        now = D_8009A9A0->time;
        if (now < e->next) {
            continue;
        }
        e->next = now + e->every;
        if (e->random != 0) {
            e->next += ((rand() & 0xFFF) * e->random) >> 12;
        }
        s = &D_8009A9A0->sounds[e->sound];
        if (e->channel >= 0) {
            continue;
        }
        dx = (s16)(here.x - e->x);
        dy = (s16)(here.y - e->y);
        dz = (s16)(here.z - e->z);
        if (s->range < (dx < 0 ? -dx : dx) || s->range < (dz < 0 ? -dz : dz) || s->range < (dy < 0 ? -dy : dy)) {
            continue;
        }
        dx = e->x - D_800B7024.x;
        dy = e->y - D_800B7024.y;
        dz = e->z - D_800B7024.z;
        if ((u32)(dx * dx + dy * dy + dz * dz) < (u32)(s->range * s->range)) {
            s->flags |= 2;
            func_8002DE24(e->sound, &e->channel, &e->x, 2);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002ECE8);
#else
void func_8002ECE8(s32 id, s32 flags) {
    if (D_8007A0F4 != 0) {
        func_8002E4F0(-1, func_8002D99C(id) & 0xFFFF, NULL, NULL, flags);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002ED40);
#else
/* one of the level's sounds, or of the bank, that loud, from nowhere */
s32 func_8002ED40(s32 id, s32 volume, s32 flags) {
    s32 voice;
    if (D_8007A0F4 == 0) {
        return -1;
    }
    func_8002E49C(0, volume);
    voice = func_8002E4F0(-1, id & 0xFFFF, NULL, NULL, flags | SND_OWN_VOLUME);
    func_8002E49C(0, 204);
    return voice;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002EDB8);
#else
/* a place's sound is on, or off again */
void func_8002EDB8(Emitter* e) {
    if (e != NULL && !e->on && D_8009A9A0 != NULL) {
        e->on = 1;
        e->next = D_8009A9A0->time;
        if (e->random != 0) {
            e->next += ((rand() & 0xFFF) * e->random) >> 12;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002EE3C);
#else
void func_8002EE3C(Emitter* e) {
    if (e != NULL) {
        e->on = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002EE50);
#else
void func_8002EDB8(Emitter* e);
void func_8002EE3C(Emitter* e);
void func_8002EE50(s32 n, s32 on) {
    if (D_8009A9A0 != NULL && D_8009A9A0->emitters != NULL && n >= 0 && n < D_8009A9A0->emitterCount) {
        if (on) {
            func_8002EDB8(&D_8009A9A0->emitters[n]);
        } else {
            func_8002EE3C(&D_8009A9A0->emitters[n]);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002EEC4);
#else
s32 func_8002EEC4(s32 sound) {
    if (sound > 0 && sound < D_8009A9A0->soundCount) {
        return (D_8009A9A0->sounds[sound].flags & 16) != 0;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002EF0C);
#else
extern SpuVolume D_800B705C[VOICES - FIRST_VOICE];
/* silent for a while (a menu), and as loud as before */
void func_8002EF0C(void) {
    SpuVolume none;
    u32 i;
    none.left = 0;
    none.right = 0;
    for (i = FIRST_VOICE; i < VOICES; i++) {
        func_8001271C(i, &D_800B705C[i - FIRST_VOICE]);
        func_800126A8(i, &none);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/sound", func_8002EF70);
#else
void func_8002EF70(void) {
    u32 i;
    for (i = FIRST_VOICE; i < VOICES; i++) {
        func_800126A8(i, &D_800B705C[i - FIRST_VOICE]);
    }
}
#endif
