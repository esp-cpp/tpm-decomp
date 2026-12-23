#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80011E94);
#else
/* The sound effects: two banks of sounds, in FILE.000: "STATIC", which stays (the menu's sounds are in it), and the
 * level's. A bank's samples are in the SPU's memory, after the buffers of what streams from the disc (music.h), its
 * list of sounds is here. Voices 0 to 4 are the streams', the others are for effects. */
#define SPU_COMMON_VOLUME 3
#define SPU_COMMON_CD_VOLUME 0xC0
/* the SPU's volumes: its own, the CD's */
void func_80011E94(s32 volume) { /* (which it does not use) */
    SpuCommonAttr attr;
    attr.mask = SPU_COMMON_VOLUME | SPU_COMMON_CD_VOLUME;
    attr.volume.left = 0x3FFF;
    attr.volume.right = 0x3FFF;
    attr.cd.volume.left = 0x7FFF;
    attr.cd.volume.right = 0x7FFF;
    SpuSetCommonAttr(&attr);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80011ED4);
#else
/* a sound of a bank */
typedef struct {
    /* 0x00 */ u8 unk0[10];
    /* 0x0A */ u8 center; /* the note at which the sample is 44100 Hz */
    /* 0x0B */ u8 unkB[3];
    /* 0x0E */ u8 note;   /* the one it is played at */
    /* 0x0F */ u8 unkF[3];
    /* 0x12 */ u16 adsr1, adsr2;
    /* 0x16 */ s16 sample;
} SoundTone; /* size = 0x18 */
SIZE(SoundTone, 0x18);
AT(SoundTone, adsr1, 0x12);
typedef struct {
    /* 0x00 */ u32 addr; /* its samples in the SPU's memory */
    /* 0x04 */ u32 unk4; /* (as many bytes as there are) */
    /* 0x08 */ u32 end;
    /* 0x0C */ s32 firstSample; /* in D_80098D10 */
    /* 0x10 */ SoundTone* sounds;
    /* 0x14 */ u32 count;
    /* 0x18 */ u32 sampleBytes;
    /* 0x1C */ u32 sampleCount;
    /* 0x20 */ u32 unk20; /* (as many bytes, too) */
    /* 0x24 */ s32 soundBytes;
} SoundBank; /* size = 0x28 */
SIZE(SoundBank, 0x28);
/* the file: the sounds, then the samples: how long each is (in 8 bytes), and they themselves */
typedef struct {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ SoundTone sounds[1];
} BankFile;
typedef struct {
    /* 0x0 */ s32 count;
    /* 0x4 */ s32 bytes;
    /* 0x8 */ u16 sizes[1];
} BankSamples;
typedef struct {
    /* 0x00 */ u32 mask;
    /* 0x04 */ s32 mode;
    /* 0x08 */ SpuVolume depth;
    /* 0x0C */ s32 delay, feedback;
} SpuReverbAttr; /* size = 0x14 */
#define SPU_REVERB_MODE 1
#define BANKS_AT 0x2410 /* the first bank's place in the SPU's memory */
extern SoundBank D_80098CC0; /* the one that stays */
extern SoundBank D_80098CE8; /* the level's */
extern u8 D_80098CAC;        /* are they there? */
extern u8 D_80098CA4;
extern u16 D_80099110;       /* sounds in both */
extern u32 D_80098D10[256];  /* where each sample is in the SPU's memory (and where the last one ends) */
extern u8 D_80096AA4[];      /* the banks' sounds: SoundTone, one bank's after the other's */
extern s32 D_80099114;       /* (never read) */
extern u8 D_80098CA8;        /* (never read) */
extern u8 D_80096A8C[];      /* (SpuInitMalloc has its list there) */
extern char D_8007E224[];    /* "STATIC" */
extern BankFile D_800BBCE4;  /* where files are loaded to */
void SpuInitMalloc(s32 most, u8* list);
void SpuSetReverbModeParam(SpuReverbAttr* attr);
void SpuReserveReverbWorkArea(s32 on);
void SpuSetReverb(s32 on);
void func_80012300(void);
void func_80011F7C(char* name, BankFile* to);
void func_80011ED4(void) {
    SpuReverbAttr reverb;
    D_80099114 = 0;
    D_80099110 = 0;
    SpuInitMalloc(2, D_80096A8C);
    func_80011E94(0x3FFF);
    D_80098CAC = 0;
    D_80098CA4 = 0;
    D_80098CA8 = 0;
    D_80098CE8.unk4 = 0;
    func_80012300();
    reverb.mask = SPU_REVERB_MODE;
    reverb.mode = 0; /* (off) */
    reverb.depth.left = 2;
    reverb.depth.right = 2;
    SpuSetReverbModeParam(&reverb);
    SpuReserveReverbWorkArea(0);
    SpuSetReverb(0);
    func_80011F7C(D_8007E224, &D_800BBCE4);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80011F7C);
#else
extern char D_8007E22C[]; /* "c:\zanzibar\data\sound\%s.PCV" */
s32 sprintf(char* to, const char* format, ...);
void func_800119B8(char* name, void* to, s32* size, s32 wait); /* a file is loaded */
u32 func_8001214C(BankFile* file, s32 at, SoundBank* bank);
/* the bank that stays */
void func_80011F7C(char* name, BankFile* to) {
    char path[256];
    s32 size = 0;
    D_80098CC0.soundBytes = 0;
    D_80098CC0.addr = BANKS_AT;
    D_80098CC0.firstSample = 0;
    D_80098CC0.unk20 = 0;
    D_80098CC0.count = 0;
    D_80099110 = 0;
    sprintf(path, D_8007E22C, name);
    func_800119B8(path, to, &size, 1);
    if (size != 0 && func_8001214C(to, 0, &D_80098CC0) != 0) {
        D_80098CAC = 1;
        D_80099110 = D_80098CC0.count;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012034);
#else
extern s32 D_8007794C; /* the level whose bank is loaded */
/* a level's bank, after the one that stays */
void func_80012034(s32 level, char* name, BankFile* to) {
    char path[256];
    s32 size = 0;
    if (D_8007794C != level) {
        D_8007794C = level;
        sprintf(path, D_8007E22C, name);
        func_800119B8(path, to, &size, 1);
        if (size != 0) {
            if (D_80098CAC == 0) {
                D_80098CE8.addr = BANKS_AT;
                D_80098CE8.firstSample = 0;
                D_80099110 = 0;
            } else {
                /* (the count of sounds, though these are samples) */
                D_80098CE8.firstSample = D_80098CC0.firstSample + D_80098CC0.count + 1;
                D_80098CE8.addr = D_80098CC0.end;
                D_80099110 = D_80098CC0.count;
            }
            if (func_8001214C(to, D_80098CC0.soundBytes, &D_80098CE8) != 0) {
                D_80098CA4 = 1;
                D_80099110 += D_80098CE8.count;
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_8001214C);
#else
void* memcpy(void* to, const void* from, u32 bytes);
u32 func_80012210(SoundBank* bank, u16* sizes, void* samples);
/* a bank from its file: the list of its sounds goes to `at`, the samples to the SPU */
u32 func_8001214C(BankFile* file, s32 at, SoundBank* bank) {
    void* to = &D_80096AA4[at];
    s32 bytes = file->count * sizeof(SoundTone);
    BankSamples* samples;
    bank->count = file->count;
    memcpy(to, file->sounds, bytes);
    bank->soundBytes = bytes;
    bank->sounds = to;
    samples = (BankSamples*)&file->sounds[bank->count];
    bank->sampleCount = samples->count;
    bank->sampleBytes = samples->bytes;
    bank->unk20 = samples->bytes;
    return func_80012210(bank, samples->sizes, &samples->sizes[samples->count + (samples->count & 1)]);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012210);
#else
/* where each sample goes, and all of them there; how many there are, and one */
u32 func_80012210(SoundBank* bank, u16* sizes, void* samples) {
    u32* at = &D_80098D10[bank->firstSample];
    u32 i;
    at[0] = bank->addr;
    for (i = 1; i <= bank->sampleCount; i++) {
        at[i] = at[i - 1] + sizes[i - 1] * 8;
    }
    bank->end = at[i - 1] + sizes[i - 1] * 8; /* (one too many: what is after the sizes) */
    bank->unk4 = bank->sampleBytes;
    SpuSetTransferMode(1);
    SpuSetTransferStartAddr(bank->addr);
    SpuRead(samples, bank->sampleBytes);
    return i;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012300);
#else
extern SpuVoiceAttr D_80096A4C;
extern u32 D_80098CBC; /* D_80098CB8, a frame ago */
void func_80012940(void);
#define VOICES_ALL 0xFFFFFF
/* the voices, to begin with */
void func_80012300(void) {
    D_80098CB8 = 0;
    D_80098CBC = 0;
    D_80096A4C.voice = VOICES_ALL;
    D_80096A4C.mask = 0xFF9F; /* (all but the notes) */
    D_80096A4C.pitch = 0x1000;
    D_80096A4C.volume.left = 0;
    D_80096A4C.volume.right = 0;
    D_80096A4C.volmode.left = 0;
    D_80096A4C.volmode.right = 0;
    D_80096A4C.attackMode = 1; /* (linear) */
    D_80096A4C.sustainMode = 1;
    D_80096A4C.releaseMode = 3; /* (linear, down) */
    D_80096A4C.attack = 0;
    D_80096A4C.decay = 0;
    D_80096A4C.sustain = 0;
    D_80096A4C.release = 0;
    D_80096A4C.sustainLevel = 15;
    D_80096A4C.addr = D_80098D10[1];
    SpuSetVoiceAttr(&D_80096A4C);
    func_80012940();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_800123A0);
#else
/* the voice plays */
void func_800123A0(s32 voice) {
    u32 bit = 1 << voice;
    SpuSetKey(1, bit);
    D_80098CB8 |= bit;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_800123E0);
#else
/* a sound's number in its bank (0x8000: by the level's list) */
u32 func_800123E0(u32 id) {
    if (id & 0x8000) {
        return D_8009A9A0->soundIds[id & 0x7FFF];
    }
    return id;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012418);
#else
#define NO_VOICE 24
s32 func_800124AC(u32 sound, s32 volume, s32 pan, s32 voice);
/* a sound of the level's bank, or (fixed 1) of the one that stays, on that voice (-1: one that is free): the voice */
s32 func_80012418(u32 id, s32 volume, s32 pan, s32 fixed, s32 voice) {
    id = func_800123E0(id);
    if (id >= D_80099110) {
        return NO_VOICE;
    }
    if (fixed != 1) {
        id += D_80098CC0.count;
    }
    return func_800124AC(id, volume, pan, voice);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_800124AC);
#else
extern u8 D_80077B36; /* sound on */
void func_80012580(SpuVolume* to, s32 volume, s32 pan);
s32 func_80012864(void);
void func_800125DC(s32 voice, SpuVolume* volume, SoundBank* bank, s32 sound);
/* the same; the sounds of both banks are counted together here */
s32 func_800124AC(u32 sound, s32 volume, s32 pan, s32 voice) {
    SpuVolume v;
    SoundBank* bank;
    if (sound >= D_80099110) {
        return NO_VOICE;
    }
    bank = &D_80098CC0;
    if (sound >= bank->count) {
        sound -= bank->count;
        bank = &D_80098CE8;
    }
    if (D_80077B36 == 0) {
        volume = 0;
    }
    func_80012580(&v, volume, pan);
    if (voice == -1) {
        voice = func_80012864();
    }
    if ((u32)voice < 24) {
        func_800125DC(voice, &v, bank, sound);
        func_800123A0(voice);
    }
    return voice;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012580);
#else
/* a volume (0..0x1000) for left and right; pan: over 0 less on the left, under 0 less on the right (0x1000: nothing) */
void func_80012580(SpuVolume* to, s32 volume, s32 pan) {
    s32 left = volume * 0x3FFF >> 12;
    s32 right = left;
    pan = pan * left >> 12;
    if (pan > 0) {
        left -= pan;
    } else if (pan != 0) {
        right += pan;
    }
    if (left < 0) {
        left = 0;
    }
    if (right < 0) {
        right = 0;
    }
    to->left = left & 0x3FFF;
    to->right = right & 0x3FFF;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_800125DC);
#else
void func_80012974(SpuVoiceAttr* attr, SoundTone* sound, s32 note);
/* a voice gets a sound */
void func_800125DC(s32 voice, SpuVolume* volume, SoundBank* bank, s32 sound) {
    SoundTone* s = &bank->sounds[sound];
    D_80096A4C.voice = 1 << voice;
    D_80096A4C.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_ADDR | SPU_VOICE_ADSR1 | SPU_VOICE_ADSR2;
    D_80096A4C.addr = D_80098D10[bank->firstSample + s->sample];
    func_80012974(&D_80096A4C, s, s->note);
    D_80096A4C.adsr1 = s->adsr1;
    D_80096A4C.adsr2 = s->adsr2;
    D_80096A4C.volume.left = volume->left;
    D_80096A4C.volume.right = volume->right;
    SpuSetVoiceAttr(&D_80096A4C);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_800126A8);
#else
/* a voice's volume (none if the sound is off) */
void func_800126A8(s32 voice, SpuVolume* volume) {
    D_80096A4C.voice = 1 << voice;
    D_80096A4C.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    if (D_80077B36 == 0) {
        D_80096A4C.volume.left = 0;
        D_80096A4C.volume.right = 0;
    } else {
        D_80096A4C.volume.left = volume->left;
        D_80096A4C.volume.right = volume->right;
    }
    SpuSetVoiceAttr(&D_80096A4C);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_8001271C);
#else
void SpuGetVoiceAttr(SpuVoiceAttr* attr);
void func_8001271C(s32 voice, SpuVolume* volume) {
    D_80096A4C.voice = 1 << voice;
    D_80096A4C.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    SpuGetVoiceAttr(&D_80096A4C);
    volume->left = D_80096A4C.volume.left;
    volume->right = D_80096A4C.volume.right;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012778);
#else
void func_800127D0(u32 voices);
/* the voices, each frame */
void func_80012778(void) {
    if (D_80098CAC | D_80098CA4) {
        if (D_80098CB8 != D_80098CBC) {
            D_80098CBC = D_80098CB8;
        }
        func_800127D0(0);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_800127D0);
#else
#define SPU_ON 1 /* a key is on and there is still something to hear */
void func_80065C48(u8* status); /* (SpuGetAllKeysStatus, it seems) */
/* these voices off, and those in use that have come to their end */
void func_800127D0(u32 voices) {
    u8 status[24];
    u32 bit;
    u16 i;
    func_80065C48(status);
    for (i = 5, bit = 1 << 5; i < 24; i++, bit <<= 1) {
        if ((D_80098CB8 & bit) && status[i] != SPU_ON) {
            voices |= bit;
            D_80098CB8 &= ~bit;
        }
    }
    if (voices != 0) {
        SpuSetKey(0, voices);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012864);
#else
/* a voice that is free (24: none) */
s32 func_80012864(void) {
    s32 voice;
    u32 bit;
    for (voice = 5, bit = 1 << 5; voice < 24; voice++, bit <<= 1) {
        if (!(D_80098CB8 & bit)) {
            break;
        }
    }
    return voice;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_8001289C);
#else
/* is the voice in use? */
s32 func_8001289C(s32 voice) {
    return D_80098CB8 & (1 << voice);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_800128B4);
#else
/* the voice stops */
void func_800128B4(s32 voice) {
    u32 bit = 1 << voice;
    if (D_80098CB8 & bit) {
        SpuSetKey(0, bit);
    }
    D_80098CB8 &= ~bit;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_8001290C);
#else
/* all of them but the streams' */
void func_8001290C(void) {
    SpuSetKey(0, 0xFFFFE0);
    D_80098CB8 = 0;
    D_80098CBC = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012940);
#else
/* all of them */
void func_80012940(void) {
    SpuSetKey(0, VOICES_ALL);
    D_80098CB8 = 0;
    D_80098CBC = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012974);
#else
extern u16 D_80077958[128]; /* pitches, half a tone from one to the next; 104: 0x1000 */
void func_80012974(SpuVoiceAttr* attr, SoundTone* sound, s32 note) {
    s32 i = note - sound->center + 104;
    if (i < 0) {
        i = 0;
    }
    if (i > 127) {
        i = 127;
    }
    attr->pitch = D_80077958[i];
}
#endif
