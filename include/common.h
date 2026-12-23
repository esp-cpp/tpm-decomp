#ifndef COMMON_H
#define COMMON_H

#include "include_asm.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

#define ABS(X) ((X) < 0 ? -(X) : (X))

#ifndef NULL
#define NULL ((void*)0)
#endif

#endif
