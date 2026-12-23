#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"


/* not yet named */
void func_80060F58(void);
void func_8001ED34(void);
void func_80010204(void);
void EnterCriticalSection(void);
void ExitCriticalSection(void);
void func_800616CC(int);
void func_80061840(int);
void InitGeom(void);
void func_80067F14(void);
void func_80067174(void);
void func_80011ED4(void);
void func_8001109C(void);
void func_80011CA4(void);
void func_800141A4(void);
void func_80023CB0(void);
void func_800237BC(void);
extern u8* D_80088A1C[3];
extern u8 D_800BBCE4[];
void func_8001164C(int, int, int, int);

void func_80023680(void) {
}

void func_80023688(void) {
}

void func_80023690(void) {
}

void func_80023698(void) {
}

void func_800236A0(void) {
}

void func_800236A8(void) {
}

void func_800236B0(void) {
}

void func_800236B8(void) {
}

void func_800236C0(void) {
}

void func_800236C8(void) {
}

void func_800236D0(void) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", main);
#else
/* NON_MATCHING: one instruction: the original loads the 4th argument of
 * func_8001164C as a fresh constant (li $a3, 1) where GCC 2.8.1 copies $a2. */
void main(void) {
    func_80060F58();
    func_8001ED34();
    func_80010204();
    EnterCriticalSection();
    func_800616CC(0);
    func_80061840(0);
    InitGeom();
    func_80067F14();
    func_80067174();
    ExitCriticalSection();
    File_Init();
    func_80011ED4();
    func_8001109C();
    func_8001164C(320, 240, 1, 1);
    func_80011CA4();
    func_800141A4();
    D_80088A1C[0] = D_800BBCE4;
    D_80088A1C[1] = D_80088A1C[0] + 0x1B800;
    D_80088A1C[2] = D_80088A1C[1] + 0x1B800;
    func_80023CB0();
    func_800237BC();
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/main", func_800237BC);

INCLUDE_ASM("asm/us/nonmatchings/main", func_80023B30);

INCLUDE_ASM("asm/us/nonmatchings/main", func_80023C7C);

INCLUDE_ASM("asm/us/nonmatchings/main", func_80023CB0);

void func_80023DE0(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/main", func_80023DE8);

INCLUDE_ASM("asm/us/nonmatchings/main", func_8002401C);

INCLUDE_ASM("asm/us/nonmatchings/main", func_80024108);

INCLUDE_ASM("asm/us/nonmatchings/main", func_800241D0);

INCLUDE_ASM("asm/us/nonmatchings/main", func_80024734);

INCLUDE_ASM("asm/us/nonmatchings/main", func_800247D0);

INCLUDE_ASM("asm/us/nonmatchings/main", func_80024850);

INCLUDE_ASM("asm/us/nonmatchings/main", func_80024918);
