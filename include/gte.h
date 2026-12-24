#ifndef GTE_COMMANDS
#define GTE_COMMANDS

/* The geometry processor (the GTE), for C that runs in place of hand-written code: its registers by the numbers mtc2,
 * mfc2 (GTE_SET, GTE_GET), ctc2 and cfc2 (GTE_CSET, GTE_CGET) have for them, as whole words; its commands by their
 * names. All of it is inline (recomp/runtime/rt_gte.h): a move is a load or a store, a command a call.
 * A command does not set FLAG here: for one whose FLAG is read, GTE_FLAG_ is before the name. */
#include "common.h"

#ifdef NON_MATCHING
#include "rt_gte.h"

#define GTE_SET(REG, V) rt_gte_write((REG), (u32)(V))
#define GTE_GET(REG) ((s32)rt_gte_read(REG))
#define GTE_CSET(REG, V) rt_gte_cwrite((REG), (u32)(V))
#define GTE_CGET(REG) ((s32)rt_gte_cread(REG))

/* data registers */
enum {
    GTE_VXY0, GTE_VZ0, GTE_VXY1, GTE_VZ1, GTE_VXY2, GTE_VZ2, GTE_RGBC, GTE_OTZ,
    GTE_IR0, GTE_IR1, GTE_IR2, GTE_IR3, GTE_SXY0, GTE_SXY1, GTE_SXY2, GTE_SXYP, /* (SXYP: moves the others on) */
    GTE_SZ0, GTE_SZ1, GTE_SZ2, GTE_SZ3, GTE_RGB0, GTE_RGB1, GTE_RGB2, GTE_RES1,
    GTE_MAC0, GTE_MAC1, GTE_MAC2, GTE_MAC3, GTE_IRGB, GTE_ORGB, GTE_LZCS, GTE_LZCR
};
/* control registers: three matrices of five words (R: the rotation, L: the lights, LC: their colors), three vectors */
enum {
    GTE_R11R12, GTE_R13R21, GTE_R22R23, GTE_R31R32, GTE_R33, GTE_TRX, GTE_TRY, GTE_TRZ,
    GTE_L11L12, GTE_L13L21, GTE_L22L23, GTE_L31L32, GTE_L33, GTE_RBK, GTE_GBK, GTE_BBK,
    GTE_LR1LR2, GTE_LR3LG1, GTE_LG2LG3, GTE_LB1LB2, GTE_LB3, GTE_RFC, GTE_GFC, GTE_BFC,
    GTE_OFX, GTE_OFY, GTE_H, GTE_DQA, GTE_DQB, GTE_ZSF3, GTE_ZSF4, GTE_FLAG
};

/* commands (0x: the word after `cop2`, as tools/show.py --asm has it; sf 0: the result is not shifted by 12) */
#define GTE_RTPS() rt_gte_n_0180001()   /* V0 to the screen */
#define GTE_RTPT() rt_gte_n_0280030()   /* V0 to V2 */
#define GTE_NCLIP() rt_gte_n_1400006()  /* MAC0: twice the area of SXY0 to SXY2 */
#define GTE_AVSZ3() rt_gte_n_158002D()  /* OTZ: the mean depth of three */
#define GTE_AVSZ4() rt_gte_n_168002E()  /* and of four */
#define GTE_DPCS() rt_gte_n_0780010()   /* RGBC towards the far color, by IR0 */
#define GTE_DPCT() rt_gte_n_0F8002A()   /* RGB0 to RGB2 */
#define GTE_DCPL() rt_gte_n_0680029()   /* RGBC times IR, towards the far color */
#define GTE_INTPL() rt_gte_n_0980011()  /* IR towards the far color, by IR0 */
#define GTE_SQR() rt_gte_n_0A80428()    /* IR times itself */
#define GTE_SQR0() rt_gte_n_0A00428()
#define GTE_OP() rt_gte_n_178000C()     /* the rotation's diagonal and IR: the outer product */
#define GTE_OP0() rt_gte_n_170000C()
#define GTE_GPF() rt_gte_n_198003D()    /* IR0 times IR */
#define GTE_GPF0() rt_gte_n_190003D()
#define GTE_GPL() rt_gte_n_1A8003E()    /* and MAC to that */
#define GTE_MVMVA(WORD) rt_gte_n_##WORD() /* a matrix times a vector, and another vector to it: 0486012 and so on */
/* no commands: they leave the registers as they are */
#define GTE_SCREEN(X, Y, Z) rt_gte_project((X), (Y), (Z)) /* where that is on the screen, seen from the camera (GTE_SXY2) */
#define GTE_ZEROS(V) rt_gte_lzc(V)                        /* GTE_LZCR of it */
#define GTE_FLAG_CMD(WORD) rt_gte_w_##WORD() /* any of them, with FLAG */
#endif

#endif
