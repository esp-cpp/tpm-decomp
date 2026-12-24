#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "shot.h"
#include "player.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_8004479C);
#else
/* how long the attack and the jump button are held, and were */
void func_8004479C(void) {
    Player* p = D_8007A7A8;
    if (D_80086814 & ACTION_ATTACK) {
        p->unk150 = 0;
        p->attackHeld = 0;
        p->attackHolds += p->time;
    } else {
        p->strikeAt.x = 0;
        p->strikeAt.y = 0;
        p->strikeAt.z = 0;
        if (p->attackHolds != 0) {
            p->attackHeld = p->attackHolds;
            p->attackIdle = 0;
        }
        p->attackHolds = 0;
        p->attackIdle += D_800B7780;
    }
    if (D_80086814 & ACTION_JUMP) {
        p->jumpHolds += D_800B7780;
        p->jumpHeld = 0;
    } else {
        p->jumpHeld = p->jumpHolds;
        p->jumpHolds = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80044888);
#else
void func_8004E30C(s32 force);
void func_80044B4C(void);
void func_80044C44(void);
/* a Jedi's: the Force comes back in 4 seconds; the lightsaber */
void func_80044888(void) {
    Player* p = D_8007A7A8;
    if (IS_JEDI(p)) {
        if (p->force < 4096) {
            p->force += p->time * 4096 / 0x4000;
            if (p->force > 4096) {
                p->force = 4096;
            }
            func_8004E30C((s8)(p->force * 100 >> 12));
        }
        func_80044B4C();
        func_80044C44();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80044948);
#else
s32 func_8002B840(Body* b, u32 bone, s32 angle); /* a bone is turned up or down */
/* he aims up or down, and not any more a while later */
void func_80044948(void) {
    Player* p = D_8007A7A8;
    if (p->aimTime > 0) {
        p->aimTime -= 102;
    } else {
        p->aimTo = 0;
    }
    if (p->aim != p->aimTo) {
        if (p->aim < p->aimTo) {
            p->aim += p->time * 0x28000 >> 12;
            if (p->aim > p->aimTo) {
                p->aim = p->aimTo;
            }
        } else if (p->aim > p->aimTo) {
            p->aim -= p->time * 0x28000 >> 12;
            if (p->aim < p->aimTo) {
                p->aim = p->aimTo;
            }
        }
        func_8002B840(p->body, p->backBone, p->aim);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80044A50);
#else
/* These do nothing (main.c). They must have drawn the blade, and the light it leaves behind it. */
void func_800236B0(Body* b, s32 bone, Blade* blade);
void func_800236B8(Body* b, s32 bone, Blade* blade);
void func_800236C0(Body* b);
void func_80044CB4(s32 out);
/* the lightsaber at the start: it is off */
void func_80044A50(void) {
    Player* p = D_8007A7A8;
    func_800236C0(p->body);
    p->body->part = p->bladeBone;
    func_800236B8(p->body, p->bladeBone, &p->blade);
    p->bladeWay[0].x = p->blade.tip[0].x - p->blade.foot[0].x;
    p->bladeWay[0].y = p->blade.tip[0].y - p->blade.foot[0].y;
    p->bladeWay[0].z = p->blade.tip[0].z - p->blade.foot[0].z;
    p->bladeWay[1].x = p->blade.tip[1].x - p->blade.foot[1].x;
    p->bladeWay[1].y = p->blade.tip[1].y - p->blade.foot[1].y;
    p->bladeWay[1].z = p->blade.tip[1].z - p->blade.foot[1].z;
    p->bladeOut = 0;
    func_80044CB4(0);
}
#endif

void func_80044B44(void) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80044B4C);
#else
/* the blade comes out in half a second, or goes in (faster) before he takes something else */
void func_80044B4C(void) {
    Player* p = D_8007A7A8;
    if (p->weapon == WEAPON_SABER && p->bladeOut != 4096) {
        p->bladeOut += (u32)(p->time * 0x2000) >> 12;
        if (p->bladeOut > 4096) {
            p->bladeOut = 4096;
        }
        func_80044CB4(p->bladeOut);
    }
    if (p->nextWeapon != WEAPON_SABER && p->bladeOut != 0) {
        p->bladeOut -= p->time * 0xA000 >> 12;
        if (p->bladeOut < 0) {
            p->bladeOut = 0;
        }
        func_80044CB4(p->bladeOut);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80044C44);
#else
s32 func_8002B5F0(Body* b, s32 bone, SVec* at);                 /* where a bone is */
void func_8002D1D8(SVec* at, u32 color, s32 bright, s32 time); /* a light in the world */
/* the light it gives: blue, or green */
void func_80044C44(void) {
    Player* p = D_8007A7A8;
    SVec at;
    if (p->weapon == WEAPON_SABER) {
        func_8002B5F0(p->body, p->bladeBone, &at);
        func_8002D1D8(&at, p->who == OBI_WAN ? 0x80 : 0x4000, p->bladeLight, 0);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80044CB4);
#else
/* the blade, so far out (0..4096) */
void func_80044CB4(s32 out) {
    Player* p = D_8007A7A8;
    Blade now = p->blade;
    now.tip[0].x = now.foot[0].x + (out * p->bladeWay[0].x >> 12);
    now.tip[0].y = now.foot[0].y + (out * p->bladeWay[0].y >> 12);
    now.tip[0].z = now.foot[0].z + (out * p->bladeWay[0].z >> 12);
    now.tip[1].x = now.foot[1].x + (out * p->bladeWay[1].x >> 12);
    now.tip[1].y = now.foot[1].y + (out * p->bladeWay[1].y >> 12);
    now.tip[1].z = now.foot[1].z + (out * p->bladeWay[1].z >> 12);
    p->bladeLight = out;
    p->unk1D0 = out * 384 >> 12;
    func_800236B0(p->body, p->bladeBone, &now);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80044E04);
#else
s32 func_8002ABD8(Body* b, s32 kind); /* the bone of a kind */
s32 func_8002AD18(Body* b, u32 bone); /* what hangs on a bone is hidden, */
s32 func_8002ADA4(Body* b, u32 bone); /* and this is to be seen */
/* what he has in his hand is to be seen, and nothing else (after a saved game was loaded) */
void func_80044E04(void) {
    Player* p = D_8007A7A8;
    func_8002AD18(p->body, p->handBone);
    if (p->weapon != 0) {
        func_8002ADA4(p->body, func_8002ABD8(p->body, D_8007A258[p->weapon].bone));
    }
    if (IS_JEDI(p)) {
        func_80044CB4(p->bladeOut);
        func_80044B44();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80044EB8);
#else
s32 func_80010BAC(s32 axis);                    /* how far the stick is to the left, up: -4064..4096 */
s32 func_8002B7B4(Body* b, u32 bone, s32 angle); /* a bone is turned to a side */
#define STICK_X 1
#define STICK_Y 2
#define STICK_NEAR 409  /* less than that is nothing, */
#define STICK_FAR 3277  /* and as much more all he can */
/* The stick: he goes, and turns. The longer it is all the way to a side the faster he turns, and he looks there. */
void func_80044EB8(void) {
    Player* p = D_8007A7A8;
    s32 x, y;
    p->stick = 0;
    p->gain = 0;
    y = func_80010BAC(STICK_Y);
    if (y != 0) {
        p->gain = y * (p->frames * 153 >> 12) >> 12;
        if (y > 0) {
            p->stick |= STICK_FORWARD;
        } else if (y < 0) {
            p->stick |= STICK_BACK;
        }
    }
    x = func_80010BAC(STICK_X);
    if (x < -STICK_NEAR || x > STICK_NEAR) {
        x = x >= 0 ? x - STICK_NEAR : x + STICK_NEAR;
        if (x < -STICK_FAR || x > STICK_FAR) {
            if (p->turnSpeed < 455) {
                p->turnSpeed += 22;
            }
            if (x != p->lastX) {
                p->turns = 0;
            }
            if (x > 0) {
                p->stick |= STICK_LEFT;
                p->leftTime += D_800B7780;
                p->rightTime = 0;
            } else if (x < 0) {
                p->stick |= STICK_RIGHT;
                p->rightTime += D_800B7780;
                p->leftTime = 0;
            }
            p->turns += x * p->turnSpeed >> 12;
        } else {
            p->leftTime = 0;
            p->rightTime = 0;
            p->turns = x * 1706 >> 12;
            p->turnSpeed = ABS(p->turns);
        }
        p->lastX = x;
    } else {
        p->leftTime = 0;
        p->rightTime = 0;
        p->turnSpeed = 113;
        p->turns = 0;
    }
    if (p->turns < -1706) {
        p->turns = -1706;
    }
    if (p->turns > 1706) {
        p->turns = 1706;
    }
    func_8002B7B4(p->body, p->backBone, p->turns * 341 >> 12);
    func_8002B7B4(p->body, p->headBone, p->turns * 409 >> 12);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800451BC);
#else
AnimTrack* func_8002A510(Body* b, s32 second); /* the track its animation is on (second: that of `action`) */
/* the same when he swims: he gets faster at the beginning of a stroke, the more the later */
void func_800451BC(void) {
    Player* p = D_8007A7A8;
    s32 x, y;
    p->gain = 0;
    p->stick = 0;
    y = func_80010BAC(STICK_Y);
    if (y != 0) {
        s32 key = func_8002A510(p->body, 0)->time / 2 >> 12;
        if (key < 70) {
            p->gain = p->frames * 5 * (key / 4) >> 12;
            p->gain = p->gain * y >> 12;
        }
        if (y > 0) {
            p->stick |= STICK_FORWARD;
        } else if (y < 0) {
            p->stick |= STICK_BACK;
        }
    }
    x = func_80010BAC(STICK_X);
    if (x < -STICK_NEAR || x > STICK_NEAR) {
        x = x >= 0 ? x - STICK_NEAR : x + STICK_NEAR;
        if (x < -STICK_FAR || x > STICK_FAR) {
            if (x > 0) {
                p->stick |= STICK_RIGHT;
            } else if (x < 0) {
                p->stick |= STICK_LEFT;
            }
            p->turns += x * 91 >> 12;
        } else {
            p->turns = x * 1706 >> 12;
        }
    } else {
        p->turns = 0;
    }
    if (p->turns < -455) {
        p->turns = -455;
    }
    if (p->turns > 455) {
        p->turns = 455;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800453F0);
#else
s32 func_80045BB8(s32 speed, s32 gain, s32 most, s32 mostBack, s32 less);
s32 func_80045CAC(s32 speed, s32 less);
s32 func_8006031C(s32 x, s32 y, s32 z, SVec* to); /* the same direction, 4096 long; how long it was */
/* his way in this frame: his own (slower in a turn), what a blow has left, what the ground does */
void func_800453F0(void) {
    Player* p = D_8007A7A8;
    s32 less = 0xAA000 / p->frames;
    s32 sine, cosine;
    if (p->state == STATE_SWIM && (p->anim < 64 || p->anim > 65)) {
        less /= 8;
    }
    if (p->gain != 0) {
        p->speed = func_80045BB8(p->speed, p->gain, p->most, p->mostBack, less);
    } else {
        p->speed = func_80045CAC(p->speed, less);
    }
    p->around += p->turns * p->time >> 12;
    p->around &= 0xFFF;
    sine = func_80084ADC(p->around);
    cosine = func_80084AD8(p->around);
    p->ahead.x = -sine;
    p->ahead.y = cosine;
    if (p->state == STATE_SIDLE) {
        p->step.x = p->jump.x * p->time >> 12;
        p->step.y = p->jump.y * p->time >> 12;
    } else {
        s32 share, speed;
        if (ABS(p->turns) < 455) {
            share = 4096;
        } else if (ABS(p->turns) < 910) {
            share = 3891;
        } else if (ABS(p->turns) < 1137) {
            share = 3686;
        } else {
            share = 3522;
        }
        speed = p->speed * share >> 12;
        p->step.x = (p->time * speed >> 12) * -sine >> 12;
        p->step.y = (p->time * speed >> 12) * cosine >> 12;
    }
    if (p->pushed.x != 0) {
        p->step.x += p->time * p->pushed.x >> 12;
        p->pushed.x = func_80045CAC(p->pushed.x, less);
    }
    if (p->pushed.y != 0) {
        p->step.y += p->time * p->pushed.y >> 12;
        p->pushed.y = func_80045CAC(p->pushed.y, less);
    }
    p->step.x += p->carried.x;
    p->step.y += p->carried.y;
    p->to.x = p->at.x + p->step.x;
    p->to.y = p->at.y + p->step.y;
    p->to.z = p->at.z + p->step.z;
    p->way.x = p->step.x;
    p->way.y = p->step.y;
    p->way.z = p->step.z;
    func_8006031C(p->way.x, p->way.y, p->way.z, &p->way);
    p->carried.z = 0;
    p->carried.y = 0;
    p->carried.x = 0;
    p->moves = 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_8004586C);
#else
/* how fast he can be */
void func_8004586C(s32 most, s32 mostBack) {
    Player* p = D_8007A7A8;
    p->most = most;
    p->mostBack = mostBack;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80045888);
#else
void func_80048A78(void);
/* the ground is steep: it takes him with it, or he slides down */
void func_80045888(void) {
    Player* p = D_8007A7A8;
    FaceHit* under = &p->hero.under;
    if (under->face != 0 && (FACE_FLAGS(under->face) & FACE_SLIDES)) {
        SVec normal;
        s32 much;
        normal.x = under->normal.x;
        normal.y = under->normal.y;
        normal.z = under->normal.z;
        much = (p->at.z * 2 + under->distance) & 0xFF;
        if (much > 128) {
            func_80048A78();
        } else {
            s32 x = (normal.x * 7 >> 4) * much >> 8;
            s32 y = (normal.y * 7 >> 4) * much >> 8;
            if (much > 12) {
                p->carried.x = x * p->time >> 12;
                p->carried.y = y * p->time >> 12;
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800459A4);
#else
s32 func_800299E8(s32 k, s32 v, s32 to); /* V on its way to TO: k / 4096 of what is still between them stays */
/* the ground moves: he goes with it, soon as fast */
void func_800459A4(void) {
    Player* p = D_8007A7A8;
    FaceHit* under = &p->hero.under;
    if (under->face != 0 && (FACE_FLAGS(under->face) & FACE_BELT)) {
        Face* face = ADDR24(under->face);
        s32 angle = face->direction << 4;
        s32 speed = face->speed << 8;
        s32 sine = func_80084ADC(angle);
        s32 cosine = func_80084AD8(angle);
        s32 x, y;
        speed = p->time * speed >> 12;
        x = -sine * speed >> 12;
        y = cosine * speed >> 12;
        p->belt.x = func_800299E8(819, p->belt.x, x);
        p->belt.y = func_800299E8(819, p->belt.y, y);
        p->carried.x = p->time * p->belt.x >> 12;
        p->carried.y = p->time * p->belt.y >> 12;
    } else {
        p->belt.z = 0;
        p->belt.y = 0;
        p->belt.x = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80045AF4);
#else
/* how fast he can be, on its way there: by that much at a time */
void func_80045AF4(s32 most, s32 mostBack, s32 by) {
    Player* p = D_8007A7A8;
    if (most == p->most && mostBack == p->mostBack) {
        return;
    }
    if (most < p->most) {
        p->most -= by;
        if (p->most < most) {
            p->most = most;
        }
    } else if (most > p->most) {
        p->most += by;
        if (p->most > most) {
            p->most = most;
        }
    }
    if (mostBack < p->mostBack) {
        p->mostBack -= by;
        if (p->mostBack < mostBack) {
            p->mostBack = mostBack;
        }
    } else if (mostBack > p->mostBack) {
        p->mostBack += by;
        if (p->mostBack > mostBack) {
            p->mostBack = mostBack;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80045BB8);
#else
/* a speed and what it gains in a frame, not more than he can. The other way he stops sooner; if it is too much already
 * it gets less. */
s32 func_80045BB8(s32 speed, s32 gain, s32 most, s32 mostBack, s32 less) {
    if ((speed > 0 && gain < 0) || (speed < 0 && gain > 0)) {
        speed = func_80045CAC(speed, less);
    }
    if (speed > 0) {
        if (speed > most) {
            return func_80045CAC(speed, less / 4);
        }
        speed += gain;
        if (speed > most) {
            return most;
        }
    } else if (speed < 0) {
        if (speed < -mostBack) {
            return func_80045CAC(speed, less / 4);
        }
        speed += gain;
        if (speed < -mostBack) {
            return -mostBack;
        }
    } else {
        speed += gain;
    }
    return speed;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80045CAC);
#else
/* a speed gets less, down to 0 */
s32 func_80045CAC(s32 speed, s32 less) {
    if (speed > 0) {
        speed -= less;
        if (speed < 0) {
            return 0;
        }
    } else if (speed < 0) {
        speed += less;
        if (speed > 0) {
            return 0;
        }
    }
    return speed;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80045CE8);
#else
#define FIND_ANY 0   /* (func_8002A574's `how`: however far away, */
#define FIND_NEAR 1  /* up to `range`, */
#define FIND_AIMED 3 /* what is meant for `from`, */
#define FIND_4 4     /* who strikes; range: its square) */
#define BODY_ENEMY 2
#define BODY_GUN 4
/* the nearest body that is `what`, not further than `width` from the direction `angle` */
Body* func_8002A574(Body* from, s32 what, s32 angle, s32 width, s32 range, s32 how);
void func_80030F8C(void); /* the button was pressed for nothing else: for three frames the others can see that */
s32 func_80047F90(void);
void func_800473C0(void);
s32 func_800481D0(void);
void func_80049608(void);   /* he pushes a crate */
void func_80049910(void);   /* he jumps, */
void func_80049A8C(void);   /* as a Jedi does, */
void func_8004AB14(s32 anim); /* or aside */
void func_8004B0BC(Body* gun);
/* the buttons to jump, step aside, and to use what is there: a gun, a button, a crate */
void func_80045CE8(void) {
    Player* p = D_8007A7A8;
    if (p->falls != FALLS_TOO_FAR) {
        if (D_80086814 & ACTION_SIDESTEP) {
            s32 x = func_80010BAC(STICK_X);
            if (x != 0) {
                func_8004AB14(x > 0 ? 18 : 19);
            }
        }
        if (D_80086814 & ACTION_JUMP) {
            if (IS_JEDI(p)) {
                func_80049A8C();
            } else {
                func_80049910();
            }
        }
        if (D_80086814 & ACTION_USE) {
            if (p->gunWait <= 0) {
                Body* gun = func_8002A574(p->body, BODY_GUN, p->around, 227, 128, FIND_NEAR);
                if (gun != NULL) {
                    func_8004B0BC(gun);
                    return;
                }
            }
            if (func_80047F90()) {
                func_800473C0();
            } else if (func_800481D0()) {
                func_80049608();
            } else {
                func_80030F8C();
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80045E50);
#else
extern struct { s32 health, force, weapon, firstWeapon, ammo[13]; } *D_800B2F10; /* what he has (hud.c's Status) */
void func_80046054(s32 how, s32 weapon);
void func_800462E4(void);
void func_80046458(void);
void func_8004726C(void);
s32 func_80048CCC(void); /* he strikes with the lightsaber */
void func_8004913C(void); /* Panaka does, without a weapon */
#define TAKE_FIRST 0
#define TAKE_THIS 2
#define TAKE_NEXT 3
#define TAKE_LAST 4
/* the buttons for the weapons */
void func_80045E50(void) {
    Player* p = D_8007A7A8;
    if (p->falls != FALLS_TOO_FAR) {
        if (D_80086814 & ACTION_LAST_WEAPON) {
            func_80046054(TAKE_LAST, 0);
        }
        if (D_80086814 & ACTION_NEXT_WEAPON) {
            func_80046054(TAKE_NEXT, 0);
        }
        if ((D_80086374 & ACTION_ATTACK) && p->state == STATE_STAND && p->weapon == WEAPON_SABER) {
            func_80048CCC();
        }
        if (D_80086814 & ACTION_ATTACK) {
            switch (p->weapon) {
            case 0:
                if (p->who == PANAKA) {
                    if (p->state == STATE_STAND) {
                        func_8004913C();
                    }
                } else {
                    s32 first = D_8007A748[p->who].weapon;
                    if (D_800B2F10->ammo[first] > 0) {
                        p->nextWeapon = first;
                        func_800462E4();
                    }
                }
                break;
            case WEAPON_SABER:
                if (p->state == STATE_STAND) {
                    func_80048CCC();
                }
                break;
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 9:
            case 10:
            case 11:
                if (p->wait <= 0) {
                    func_80046458();
                }
                break;
            case 8:
                break;
            }
        }
        if (IS_JEDI(p) && (D_80086814 & ACTION_FORCE)) {
            func_8004726C();
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80046054);
#else
s32 func_8002A1A0(Body* b, s32 n, s32 how); /* another animation at the same time, on a track of its own (ANIM_) */
void func_8002ECE8(s32 id, s32 flags);      /* a sound */
#define ANIM_AT_ONCE 2
#define ANIM_BLENDS 4
#define SOUND_SABER_OFF 0x8137
#define SOUND_SABER_ON 0x8138
/* he takes another weapon: the first he had, the next or the last one he has something for, or this one (nothing if he
 * has it already) */
void func_80046054(s32 how, s32 weapon) {
    Player* p = D_8007A7A8;
    s32 anim;
    if (p->action != NULL) {
        return;
    }
    if (how == TAKE_FIRST) {
        weapon = D_8007A748[p->who].weapon;
        if (D_800B2F10->ammo[weapon] < 0) {
            return;
        }
    } else if (how == TAKE_NEXT) {
        weapon = p->weapon;
        do {
            weapon++;
            if (weapon > 12) {
                weapon = 0;
            }
        } while (D_800B2F10->ammo[weapon] == 0 && weapon != 0);
    } else if (how == TAKE_LAST) {
        weapon = p->weapon;
        do {
            weapon--;
            if (weapon < 0) {
                weapon = 12;
            }
        } while (D_800B2F10->ammo[weapon] == 0 && weapon != 0);
    }
    if (p->weapon == weapon) {
        if (weapon == 0) {
            return;
        }
        weapon = 0;
    }
    p->nextWeapon = weapon;
    if (p->nextWeapon == WEAPON_SABER) {
        anim = 32;
    } else if (p->weapon == 0) {
        anim = 34;
    } else if (p->nextWeapon == 0) {
        anim = 35;
    } else {
        anim = 33;
    }
    func_8002A1A0(p->body, anim, ANIM_AT_ONCE);
    if (p->weapon == WEAPON_SABER) {
        func_8002ECE8(SOUND_SABER_OFF, 0x200);
    } else if (p->nextWeapon == WEAPON_SABER) {
        func_8002ECE8(SOUND_SABER_ON, 0x200);
    }
    p->action = FN(8004626C);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80046244);
#else
/* he has it at once */
void func_80046244(s32 weapon) {
    D_8007A7A8->nextWeapon = weapon;
    func_800462E4();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_8004626C);
#else
/* (action) "Change Weapon" */
void func_8004626C(void) {
    Player* p = D_8007A7A8;
    if (func_8002A510(p->body, 1)->marks & MARK_PASSED) {
        func_8002A510(p->body, 1)->marks &= ~MARK_PASSED;
        func_800462E4();
        p->action = NULL;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800462E4);
#else
void func_8004E238(s32 more);          /* more health; it is shown */
s32 func_8002B6F8(Body* b, s32 n);     /* another animation, at half the key the one before was at */
/* the next weapon is in his hand: it is to be seen, and he stands or walks as one does with it */
void func_800462E4(void) {
    Player* p = D_8007A7A8;
    PlayerAnims* anims;
    u32 i;
    p->weapon = p->nextWeapon;
    func_8004E238(0);
    func_8002AD18(p->body, p->handBone);
    if (p->weapon != 0) {
        func_8002ADA4(p->body, func_8002ABD8(p->body, D_8007A258[p->weapon].bone));
    }
    anims = D_8007A258[p->weapon].anims;
    switch (p->weapon) {
    case 2:
    case 3:
    case 4:
    case 9:
    case 10:
    case 11:
        func_8002ECE8(0x8139, 0x200);
        break;
    case 5:
    case 6:
    case 7:
        func_8002ECE8(0x813A, 0x200);
        break;
    case 8:
        break;
    }
    if (anims != p->anims) {
        for (i = 0; i < 6; i++) {
            if (p->body->anim == ((s32*)p->anims)[i]) {
                func_8002B6F8(p->body, ((s32*)anims)[i]);
                break;
            }
        }
        p->anims = anims;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80046458);
#else
void func_80046500(s32 how);
/* he shoots */
void func_80046458(void) {
    Player* p = D_8007A7A8;
    if (p->action == NULL) {
        if (D_8007A258[p->weapon].aims != 0) {
            func_80046500(D_8007A258[p->weapon].aims);
        }
        func_8002A1A0(p->body, D_8007A258[p->weapon].shoots, ANIM_AT_ONCE);
        p->action = FN(8004673C);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80046500);
#else
s32 ratan2(s32 y, s32 x);
s32 func_80028858(s32 from, s32 to); /* how far an angle is from another: -2048..2048 */
/* he aims at the enemy that is nearest in front of him, if he is not too far up or down: with 2 to the side, too */
void func_80046500(s32 how) {
    Player* p = D_8007A7A8;
    Body* enemy = func_8002A574(p->body, BODY_ENEMY, p->around, 182, FAR_AWAY, FIND_ANY);
    if (enemy != NULL) {
        SVec at, from;
        s32 x, y, z, angle;
        at.x = enemy->x;
        at.y = enemy->y;
        at.z = enemy->z;
        x = at.x - p->at.x;
        y = at.y - p->at.y;
        z = at.z - p->at.z - 140 + enemy->height / 2;
        /* (about how far it is) */
        x = ABS(x);
        y = ABS(y);
        if (x < y) {
            s32 less = x;
            x = y;
            y = less;
        }
        angle = func_80028858(ratan2(z, x + (y * 13 >> 5)), p->angles.x);
        if (ABS(angle) < 568) {
            p->aimTo = -angle;
            p->aimTime = 4096;
            if (how == 2) {
                func_8002B5F0(p->body, func_8002ABD8(p->body, D_8007A258[p->weapon].bone), &from);
                angle = -func_80028858(ratan2(from.x - at.x, at.y - from.y), p->around);
                if (ABS(angle) < 45) {
                    p->aimAside = angle;
                    func_8002B7B4(p->body, p->backBone, p->aimAside);
                }
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_8004673C);
#else
extern struct { s32 shots; } D_800B88A0; /* what is counted (menu2.c's Statistics) */
void func_8004E2DC(s32 weapon, s32 less);
/* (action) "Fire Weapon": the shot, when the animation is so far */
void func_8004673C(void) {
    Player* p = D_8007A7A8;
    if (func_8002A510(p->body, 1)->marks & MARK_PASSED) {
        SVec at;
        func_8002A510(p->body, 1)->marks &= ~MARK_PASSED;
        p->wait = D_8007A258[p->weapon].wait;
        func_8002B5F0(p->body, func_8002ABD8(p->body, D_8007A258[p->weapon].bone), &at);
        if (p->weapon == 2 || p->weapon == 20) {
            p->wait += (rand() & 0xFFF) * 819 >> 12;
        }
        D_800B88A0.shots++;
        func_80024D1C(D_8007A258[p->weapon].shot, &at, p->aim, (p->around + p->aimAside) & 0xFFF, 1);
        if (p->aimAside != 0) {
            func_8002B7B4(p->body, p->backBone, 0);
            p->aimAside = 0;
        }
        p->action = NULL;
        if (p->weapon != 9) {
            func_8004E2DC(p->weapon, 1);
            if (D_800B2F10->ammo[p->weapon] <= 0) {
                func_80046054(TAKE_NEXT, 0);
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80046950);
#else
/* Do two lines cross, from a to b and from c to d (seen from above)? 0: no; 1: yes, there (on the second one, `cross`);
 * 2: they are parallel (cross: b) */
s32 func_80046950(SVec* a, SVec* b, SVec* c, SVec* d, SVec* cross) {
    SVec one, two, apart;
    s32 size, at;
    one.x = b->x - a->x;
    one.y = b->y - a->y;
    one.z = b->z - a->z;
    two.x = c->x - d->x;
    two.y = c->y - d->y;
    two.z = c->z - d->z;
    apart.x = a->x - c->x;
    apart.y = a->y - c->y;
    apart.z = a->z - c->z;
    size = (one.y * two.x >> 12) - (one.x * two.y >> 12);
    if (size == 0) {
        if (cross != NULL) {
            cross->x = b->x;
            cross->y = b->y;
            cross->z = b->z;
        }
        return 2;
    }
    at = (((two.y * apart.x >> 12) - (two.x * apart.y >> 12)) << 12) / size;
    if (at < 0 || at > 4096) {
        return 0;
    }
    at = (((one.x * apart.y >> 12) - (one.y * apart.x >> 12)) << 12) / size;
    if (at < 0 || at > 4096) {
        return 0;
    }
    if (cross != NULL) {
        one.x = d->x - c->x;
        one.y = d->y - c->y;
        one.z = d->z - c->z;
        cross->x = c->x + (one.x * at >> 12);
        cross->y = c->y + (one.y * at >> 12);
        cross->z = c->z + (one.z * at >> 12);
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80046BCC);
#else
s32 SquareRoot0(s32 n);
void func_800236C8(Body* b); /* (does nothing) */
void func_8004B63C(void);    /* the blade does not hit any more */
#define BODY_BLADE 28        /* (Body.partWhat: it stops shots) */
/* A shot comes: he holds the blade where it will be. 1: he does; 0: none comes, an enemy is too near, or he cannot */
s32 func_80046BCC(void) {
    Player* p = D_8007A7A8;
    Body* shot;
    SVec at, end, left, right, cross, way;
    s32 angle, x, y, chance, anim;
    s32 side = 0;
    if (p->action != NULL || p->state == STATE_JEDI_JUMP || p->shield > 0) {
        return 0;
    }
    if (func_8002A574(p->body, BODY_ENEMY, p->around, 0x400, 0x100, FIND_NEAR) != NULL) {
        return 0;
    }
    shot = func_8002A574(p->body, BODY_SHOT, p->around, 0x400, 0x500, FIND_NEAR);
    if (shot == NULL) {
        shot = func_8002A574(p->body, 0, p->around, 0x400, 0xF00, FIND_AIMED);
        if (shot == NULL) {
            return 0;
        }
    }
    at.x = shot->x;
    at.y = shot->y;
    at.z = shot->z;
    angle = -func_80028858(ratan2(p->at.x - at.x, at.y - p->at.y), p->around);
    p->body->part = p->bladeBone;
    p->body->reach = 64;
    p->body->partWhat = BODY_BLADE;
    func_800236C8(p->body);
    func_8002B7B4(p->body, p->backBone, 0);
    p->speed = 0;
    /* Where does its way cross a line to his left and right? (`end.z` is not set; nobody uses it, as they are never
     * parallel.) */
    way.x = func_80084ADC(shot->angles.y);
    way.y = func_80084AD8(shot->angles.y);
    way.x = -way.x;
    x = way.x * 15 >> 3;
    y = way.y * 15 >> 3;
    end.x = at.x + x;
    end.y = at.y + y;
    left.x = p->at.x + y;
    left.y = p->at.y - x;
    left.z = 0;
    right.x = p->at.x - y;
    right.y = p->at.y + x;
    right.z = 0;
    if (func_80046950(&at, &end, &left, &right, &cross) != 0) {
        s32 off = SquareRoot0((left.x - cross.x) * (left.x - cross.x) + (left.y - cross.y) * (left.y - cross.y) +
                              (left.z - cross.z) * (left.z - cross.z)) - 0x1E00;
        if (ABS(off) > 20) {
            side = off < 0 ? 1 : -1;
            if (ABS(off) > 65) {
                side *= 2;
            }
        }
    }
    if (ABS(angle) > 0x400) {
        return 0;
    }
    if (angle > 341) {
        func_8002B7B4(p->body, p->backBone, angle - 227);
    } else if (angle < -341) {
        func_8002B7B4(p->body, p->backBone, angle + 227);
    }
    anim = 96;
    chance = rand() & 0xFFF;
    switch (side) {
    case 0:
        anim = chance <= 0x800 ? 98 : 103;
        break;
    case 1:
        anim = chance <= 0x800 ? 97 : 102;
        break;
    case -1:
        anim = chance <= 0x800 ? 99 : 104;
        break;
    case 2:
        anim = chance <= 0x800 ? 96 : 101;
        break;
    case -2:
        anim = chance <= 0x800 ? 100 : 105;
        break;
    }
    p->blocked = 0;
    func_8002A1A0(p->body, anim, ANIM_BLENDS);
    p->action = FN(8004703C);
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_8004703C);
#else
/* (action) "Block Shot": until the animation is over, or the shot has come */
void func_8004703C(void) {
    Player* p = D_8007A7A8;
    if ((func_8002A510(p->body, 1)->marks & MARK_ENDED) || p->blocked) {
        func_8002B7B4(p->body, p->backBone, 0);
        func_8004B63C();
        p->action = NULL;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800470C4);
#else
/* somebody strikes at him, right beside him (the distance is a square there): the same with his blade. 1: he does it */
s32 func_800470C4(void) {
    Player* p = D_8007A7A8;
    Body* enemy;
    s32 anim;
    if (p->action != NULL) {
        return 0;
    }
    enemy = func_8002A574(p->body, 0, p->around, 0x400, 0x180, FIND_4);
    if (enemy == NULL) {
        return 0;
    }
    switch (enemy->unk3C) {
    case 1:
        anim = 94;
        break;
    case 2:
        anim = 93;
        break;
    case 3:
        anim = 95;
        break;
    default:
        return 0;
    }
    func_8002A1A0(p->body, anim, ANIM_BLENDS);
    p->body->part = p->bladeBone;
    p->body->reach = 64;
    p->body->partWhat = BODY_BLADE;
    func_800236C8(p->body);
    p->action = FN(800471FC);
    p->hits = 0;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800471FC);
#else
/* (action) "Block Attack" */
void func_800471FC(void) {
    Player* p = D_8007A7A8;
    if ((func_8002A510(p->body, 1)->marks & MARK_ENDED) || p->blocked) {
        func_8004B63C();
        p->action = NULL;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_8004726C);
#else
/* he pushes with the Force, all that he has */
void func_8004726C(void) {
    Player* p = D_8007A7A8;
    if (p->action == NULL) {
        p->pushForce = p->force;
        p->force = 0;
        func_8002A1A0(p->body, 113, ANIM_BLENDS);
        p->action = FN(800472D0);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800472D0);
#else
void func_80026F9C(Shot* s, s32 size); /* (SHOT_FORCE) */
/* (action) "Force Push" */
void func_800472D0(void) {
    Player* p = D_8007A7A8;
    if (func_8002A510(p->body, 1)->marks & MARK_PASSED) {
        SVec at;
        func_8002B5F0(p->body, p->pushBone, &at);
        func_80026F9C(func_80024D1C(SHOT_FORCE, &at, 0, p->angles.y, 1), p->pushForce);
        func_8002A510(p->body, 1)->marks &= ~MARK_PASSED;
    }
    if (func_8002A510(p->body, 1)->marks & MARK_ENDED) {
        p->pushForce = 0;
        p->action = NULL;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800473C0);
#else
/* he pushes a button */
void func_800473C0(void) {
    Player* p = D_8007A7A8;
    if (p->action == NULL) {
        func_8002A1A0(p->body, 36, ANIM_BLENDS);
        p->action = FN(80047410);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80047410);
#else
void func_8002D470(s32 list); /* blocks of the level's are told */
/* (action) "Push Button" */
void func_80047410(void) {
    Player* p = D_8007A7A8;
    if (func_8002A510(p->body, 1)->marks & MARK_ENDED) {
        p->action = NULL;
    } else if (func_8002A510(p->body, 1)->marks & MARK_PASSED) {
        func_8002D470(p->button);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_8004749C);
#else
/* the attack button in a Jedi's jump, or fall: he strikes with the lightsaber */
void func_8004749C(void) {
    Player* p = D_8007A7A8;
    if (p->action == NULL && IS_JEDI(p) && p->weapon == WEAPON_SABER && (D_80086814 & ACTION_ATTACK)) {
        p->action = FN(80047508);
        p->airStrike = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80047508);
#else
s32 func_8004930C(void);                          /* does what he strikes with hit the level? */
void func_800494B8(s32 strike);                   /* a strike (D_8007A378) */
void func_8002B884(Body* b, s32 time, s32 fades); /* `action`'s animation is over */
/* (action) "Midair Attack". airStrike 0: it is not known yet: 1: he strikes, if the button was not held for long; 2: he
 * lifts the blade as long as it is held, to strike when he is down (func_80049DA8) */
void func_80047508(void) {
    Player* p = D_8007A7A8;
    switch (p->airStrike) {
    case 0:
        if ((u32)p->attackIdle < 614) {
            func_800494B8(24);
            p->airStrike = 1;
        } else if ((u32)p->attackHolds >= 820) {
            func_8002A1A0(p->body, 86, ANIM_BLENDS);
            p->airStrike = 2;
        }
        break;
    case 1:
        if (func_8002A510(p->body, 1)->marks & MARK_ENDED) {
            func_8004B63C();
            p->action = NULL;
            p->airStrike = 0;
        } else {
            func_8004930C();
        }
        break;
    case 2:
        if ((u32)p->attackIdle < 614 || (p->state != STATE_JEDI_JUMP && p->state != STATE_FALL)) {
            func_8002B884(p->body, 0, 0);
            p->action = NULL;
            p->airStrike = 0;
        }
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_8004764C);
#else
/* he is there: his place and angles are his body's (the last of a frame's functions) */
void func_8004764C(void) {
    Player* p = D_8007A7A8;
    if (p->moves) {
        p->at.x = p->to.x;
        p->at.y = p->to.y;
        p->at.z = p->to.z;
    }
    p->body->lastX = p->body->x;
    p->body->lastY = p->body->y;
    p->body->lastZ = p->body->z;
    p->body->x = p->at.x;
    p->body->y = p->at.y;
    p->body->z = p->at.z;
    p->body->lastAngles.x = p->body->angles.x;
    p->body->lastAngles.y = p->body->angles.y;
    p->body->lastAngles.z = p->body->angles.z;
    p->body->angles.x = p->angles.x;
    p->body->angles.y = p->angles.y;
    p->body->angles.z = p->angles.z;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800477A0);
#else
s32 func_80048038(void);
void func_80048674(void); /* he swims, */
void func_80049D00(void); /* he falls */
/* his height: that of the ground. He falls if there is none, and swims if the water is deep. */
void func_800477A0(void) {
    Player* p = D_8007A7A8;
    FaceHit* under = &p->hero.under;
    if ((under->face != 0 && (FACE_FLAGS(under->face) & FACE_FALL)) || under->distance == FAR_AWAY ||
        under->size > 64) {
        p->up = 0;
        func_80049D00();
        return;
    }
    p->to.z += under->distance;
    p->hero.lit = func_80048038();
    if (p->hero.lit != 0) {
        func_80048674();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80047864);
#else
s32 func_8002BF64(Body* b, SVec* to); /* does it walk into others? */
void func_800478D0(void);
/* others are in the way: he goes where they push him, if no wall is there */
void func_80047864(void) {
    Player* p = D_8007A7A8;
    if (p->moves) {
        p->body->bumps = 1;
        if (func_8002BF64(p->body, &p->to)) {
            func_800478D0();
        }
    }
    p->unk278 = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800478D0);
#else
/* The way from one place to another, `up` over the ground: the first face it comes nearer to than `radius` and that is
 * one of `kinds`; 0: none */
s32 func_80057418(SVec* from, SVec* to, s32 up, s32 radius, s32 kinds, s32 e, s32 f);
void func_800573D8(SVec* unused, SVec* normal);                  /* that face's; */
s32 func_800573FC(void);                                         /* whose it is: the crate's number; */
s32 func_80057A48(SVec* from, SVec* to, s32 unused, s32 unused2); /* and the way along it (0: there is none) */
/* a jump of a fixed length: its animation, how fast up, forward */
void func_8004A4F8(s32 anim, s32 up, s32 gravity, s32 speed, s32 around);
/* walls: he goes along them, or jumps back from some */
void func_800478D0(void) {
    Player* p = D_8007A7A8;
    SVec before, way, normal;
    s32 wall;
    before.x = p->at.x;
    before.y = p->at.y;
    before.z = p->at.z;
    p->atWall = 0;
    if (!p->moves) {
        return;
    }
    if ((p->at.x - p->to.x) * (p->at.x - p->to.x) + (p->at.y - p->to.y) * (p->at.y - p->to.y) == 0) {
        return;
    }
    p->at.z = p->to.z;
    way.x = p->to.x - p->at.x;
    way.y = p->to.y - p->at.y;
    way.z = p->to.z - p->at.z;
    func_8006031C(way.x, way.y, 0, &way);
    wall = func_80057418(&p->at, &p->to, 128, 65, 3, 2, 1);
    if (wall != 0) {
        s32 jumps = 0;
        if (FACE_FLAGS(wall) & FACE_JUMP) {
            s32 straight;
            func_800573D8(&normal, &normal);
            straight = (p->ahead.x * normal.x >> 12) + (p->ahead.y * normal.y >> 12);
            if (ABS(straight) > 3686) {
                s32 around = p->around;
                if (p->stick & STICK_BACK) {
                    around += 0x800;
                }
                func_8004586C(0x200, 0x100);
                func_8004A4F8(20, 0x500, 0x1400, 230, around);
                jumps = 1;
            }
        }
        if (!jumps && func_80057A48(&p->at, &p->to, 0, 0) && func_80057418(&p->at, &p->to, 128, 65, 3, 2, 1)) {
            p->moves = 0;
            p->atWall = 1;
            p->at.x = before.x;
            p->at.y = before.y;
            p->at.z = before.z;
        }
    }
    if (!p->moves) {
        p->speed = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80047BA0);
#else
void func_8002D58C(SVec* at, FaceHit* hit);   /* what is under a place, or above */
s32 func_8005765C(SVec* at, s32 unused);      /* how far up is the lowest ceiling over it? 0: none, or far up */
/* the same in the air: he goes nowhere where he could not stand, or where the ceiling is low */
void func_80047BA0(void) {
    Player* p = D_8007A7A8;
    Hero there;
    s32 up;
    if (!p->moves || p->falls == FALLS_TOO_FAR || (p->step.x == 0 && p->step.y == 0)) {
        return;
    }
    there = p->hero;
    func_8002D58C(&p->to, &there.under);
    if (there.under.face != 0 && (FACE_FLAGS(there.under.face) & FACE_NO_WAY)) {
        p->moves = 0;
        return;
    }
    up = func_8005765C(&p->to, 0);
    if (up != 0 && up < 0x300 && p->lowJump == 0) {
        p->moves = 0;
        return;
    }
    if ((p->at.x - p->to.x) * (p->at.x - p->to.x) + (p->at.y - p->to.y) * (p->at.y - p->to.y) +
            (p->at.z - p->to.z) * (p->at.z - p->to.z) != 0 &&
        func_80057418(&p->at, &p->to, 51, 65, 3, 2, 1) && func_80057A48(&p->at, &p->to, 0, 0) &&
        func_80057418(&p->at, &p->to, 51, 65, 3, 2, 1)) {
        p->moves = 0;
    }
    if (!p->moves) {
        p->speed = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80047DCC);
#else
extern s32 D_8007A6F8[4]; /* so far from the edge each of them hangs */
/* the first edge on the way from `at` to `to`, up to `up` higher or lower, where one gets who looks so (or `off` off
 * that), and the place on it: its angle. FAR_AWAY: there is none */
s32 func_80057738(SVec* at, SVec* to, SVec* edge, s32 radius, s32 up, s32 around, s32 off);
void func_8004A6B8(void);                                   /* he hangs */
void func_8004B594(SVec* to, SVec* from, s32 far, s32 around); /* a place so far away */
/* he falls: is there an edge he gets hold of? (not where the ground is near) */
void func_80047DCC(void) {
    Player* p = D_8007A7A8;
    SVec up, edge;
    s32 around;
    if (p->action != NULL || p->falls == FALLS_TOO_FAR) {
        return;
    }
    func_8004B594(&up, &p->at, 128, p->around);
    up.z += 179;
    around = func_80057738(&p->at, &up, &edge, 128, 51, p->around, 341);
    if (around != FAR_AWAY && p->hero.under.size > (p->who == QUEEN ? 204 : 256)) {
        s32 sine, cosine;
        func_8004A6B8();
        p->moves = 0;
        p->at.x = edge.x;
        p->at.y = edge.y;
        p->at.z = edge.z;
        p->around = around;
        sine = func_80084ADC(p->around);
        cosine = func_80084AD8(p->around);
        p->at.x -= D_8007A6F8[p->who] * -sine >> 12;
        p->at.y -= D_8007A6F8[p->who] * cosine >> 12;
        p->at.z -= 243;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80047F90);
#else
/* is he before something he can use? If that is a button, what it does is kept */
s32 func_80047F90(void) {
    Player* p = D_8007A7A8;
    SVec to;
    s32 wall;
    func_8004B594(&to, &p->at, 38, p->around);
    wall = func_80057418(&p->at, &to, 128, 64, 0x100, 2, 1);
    if (wall == 0) {
        return 0;
    }
    if (FACE_FLAGS(wall) & FACE_BUTTON) {
        p->button = ((Face*)ADDR24(wall))->blocks;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80048038);
#else
extern s32 D_800B6AC8; /* how high the water is at the player */
/* is he in the water, and it is deep? */
s32 func_80048038(void) {
    Player* p = D_8007A7A8;
    FaceHit* under = &p->hero.under;
    if (under->face != 0 && (FACE_FLAGS(under->face) & FACE_WATER)) {
        return D_800B6AC8 - p->at.z >= 128;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800480AC);
#else
/* does he swim to where he can get out of the water: the ground is a bit higher there, and nothing in the way? */
s32 func_800480AC(void) {
    Player* p = D_8007A7A8;
    if (p->stick & STICK_FORWARD) {
        Hero there = p->hero;
        SVec to;
        func_8004B594(&to, &p->at, 102, p->around);
        func_8002D58C(&to, &there.under);
        if (there.under.face != 0 && (FACE_FLAGS(there.under.face) & (FACE_WATER | 8 | FACE_NO_STAND))) {
            return 0;
        }
        if (there.under.distance < 64) {
            return 0;
        }
        if (there.under.distance <= 256) {
            return func_80057418(&p->at, &to, there.under.distance + 128, 65, 3, 2, 1) == 0;
        }
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_800481D0);
#else
/* is he before a crate? */
s32 func_800481D0(void) {
    Player* p = D_8007A7A8;
    SVec to;
    func_8004B594(&to, &p->at, 76, p->around);
    if (func_80057418(&p->at, &to, 128, 12, FACE_CRATE, 2, 1) == 0) {
        return 0;
    }
    p->crate = func_800573FC();
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor5", func_80048258);
#else
void func_8002D400(u32* ground);                                       /* that he is there may do something */
void func_80028E78(u32* ground, SVec* at, s32 around, s32 turns); /* what the camera looks at */
/* the level and the camera are told where he is */
void func_80048258(void) {
    Player* p = D_8007A7A8;
    *(Hero*)D_8009A9A0->unk168 = p->hero;
    if (p->cameraStays == 1) {
        func_80028E78(&p->hero.under.face, &p->cameraAt, p->around, p->turns);
    } else {
        if (p->state != STATE_PUSH_BLOCK && p->state != STATE_SWIM) {
            func_8002D400(&p->hero.under.face);
        }
        p->angles.y = p->around;
        func_80028E78(&p->hero.under.face, &p->at, p->around, p->turns);
    }
}
#endif
