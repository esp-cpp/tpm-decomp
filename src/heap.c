#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/heap", func_80011CA4);
#else
/* The small heap: blocks one after the other, each with its length and the last one's (in 4 bytes, 0x8000: in use). */
typedef struct {
    s16 size, before;
} HeapBlock;
#define HEAP_WORDS 14336
#define HEAP_USED 0x8000
extern HeapBlock D_80088A4C[HEAP_WORDS];
/* one free block */
void func_80011CA4(void) {
    D_80088A4C[0].size = HEAP_WORDS;
    D_80088A4C[0].before = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/heap", func_80011CB4);
#else
void* func_80011CB4(s32 size) {
    void* p = func_80011CFC(size);
    if (p != NULL) {
        func_8008470C(p, 0, size);
    }
    return p;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/heap", func_80011CFC);
#else
/* the first that is big enough; NULL: none */
void* func_80011CFC(s32 bytes) {
    s32 at = 0;
    s32 size = 0;
    s32 words = (bytes + 7) >> 2;
    s32 next;
    HeapBlock* b;
    do {
        at += size & 0x7FFF;
        if (at >= HEAP_WORDS) {
            return NULL;
        }
        b = &D_80088A4C[at];
        size = b->size;
    } while ((size & HEAP_USED) || (size & 0x7FFF) < words);
    next = at + words;
    if (size == words) {
        size |= HEAP_USED;
        b->size = size;
    } else {
        HeapBlock* rest = &D_80088A4C[next];
        size -= words;
        next += size;
        b->size = words | HEAP_USED;
        rest->before = words | HEAP_USED;
        rest->size = size;
    }
    if (next < HEAP_WORDS) {
        D_80088A4C[next].before = size;
    }
    return b + 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/heap", func_80011DC4);
#else
/* a block is free again, one with the free ones next to it (but the first one stays as it is) */
void func_80011DC4(void* p) {
    s32 at = (HeapBlock*)p - D_80088A4C - 1;
    s32 size = D_80088A4C[at].size & 0x7FFF;
    s32 next = at + size;
    s32 last;
    D_80088A4C[at].size = size;
    if (!(D_80088A4C[next].size & HEAP_USED) && next < HEAP_WORDS) {
        D_80088A4C[at].size = size + D_80088A4C[next].size;
        next += D_80088A4C[next].size;
    }
    last = at - (D_80088A4C[at].before & 0x7FFF);
    if (!(D_80088A4C[last].size & HEAP_USED) && last != 0) {
        D_80088A4C[last].size += D_80088A4C[at].size;
        at = last;
    }
    if (next < HEAP_WORDS) {
        D_80088A4C[next].before = D_80088A4C[at].size;
    }
}
#endif
