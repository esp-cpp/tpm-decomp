/* Private interfaces between the runtime's pieces. */
#pragma once
/* Words that two tasks share are loaded and stored with the __atomic_ functions of GCC. For an ESP32-S3 those are calls that
 * take a lock (its compare-and-swap does not work on PSRAM, so ESP-IDF has GCC make no instructions of them), some hundred
 * cycles each, and the lists' walker does a load for each packet. Loading and storing a word is atomic by itself there,
 * and MEMW keeps the order. The others (an exchange, an addition) stay as they are: with a lock they are seldom enough,
 * and it also works together with these. */
#if defined(__XTENSA__) && defined(ESP_PLATFORM)
#define __atomic_load_n(p, order) ({ const __typeof__(*(p)) v_ = *(const volatile __typeof__(*(p))*)(p); __asm__ volatile("memw" : : : "memory"); v_; })
#define __atomic_store_n(p, v, order) do { __asm__ volatile("memw" : : : "memory"); *(volatile __typeof__(*(p))*)(p) = (v); __asm__ volatile("memw" : : : "memory"); } while (0)
#endif
#include <stdint.h>
#include <stdio.h>

#define RT_LOG(fmt, ...) printf("[rt] " fmt "\n", ##__VA_ARGS__)
extern int g_trace; /* RT_TRACE=1: log hardware traffic */
#define RT_TRACE(fmt, ...) do { if (g_trace) printf("[trace] " fmt "\n", ##__VA_ARGS__); } while (0)
void rt_fatal(const char* fmt, ...) __attribute__((noreturn));
const char* rt_name(uint32_t addr);
const char* rt_where(void); /* current guest call chain (RT_DEBUG) */

#define CPU_HZ 33868800u
extern uint64_t g_now; /* emulated CPU cycles */
void rt_idle(uint32_t cycles);

/* rt_core.c */
void rt_check_irq(void);
int rt_irq_enabled(void);
void rt_set_hook(uint32_t buf);
void rt_return_from_exception(void);

/* rt_bios.c */
void rt_bios_init(void);
void rt_bios(uint32_t table, uint32_t fn);

/* rt_hw.c: interrupt controller, DMA, timers, SPU/SIO/MDEC stand-ins */
void hw_reset(void);
void hw_free(void);
void hw_update(void);
void hw_spu_idle(void);       /* the SPU's worker is done (pause, exit, snapshot) */
void hw_spu_inline(int on);   /* mix on the game's thread (movies) */
uint32_t hw_istat(void);
uint32_t hw_imask(void);
void hw_irq(int line); /* raise I_STAT bit `line` */
void hw_vsync_poll(void); /* VSync(-1): skip a busy wait to the vblank */
void rt_keep_time(void);  /* in real time: waits until the wall clock is where g_now is */
void hw_dma_finish(int ch); /* a DMA that waited is done */
enum { IRQ_VBLANK = 0, IRQ_GPU = 1, IRQ_CDROM = 2, IRQ_DMA = 3, IRQ_TMR0 = 4,
       IRQ_TMR1 = 5, IRQ_TMR2 = 6, IRQ_SIO = 7, IRQ_SPU = 9 };

/* rt_gpu.c */
void gpu_reset(void);
int gpu_alloc(void);
void gpu_alloc_front(void);
void gpu_free(void);
void gpu_present(void);
void gpu_gp0(uint32_t w);
void gpu_gp0_words(const uint32_t* w, uint32_t n);
/* DMA2 linked lists (rt_gpu.c): handed to the walker (1) or not (0, walk
 * it); a table cleared (DMA6), which first waits for the walks of the lists
 * in it; every walk done (a drain, a pause); a DMA about to write RAM waits
 * for every walk if it writes a page walked packets were in */
int gpu_list_defer(uint32_t addr);
void gpu_list_sent(void); /* (0: ... and it is walked) */
void gpu_list_cleared(uint32_t lo, uint32_t hi);
void gpu_list_sync(void);
void gpu_list_sync_ram(uint32_t addr, uint32_t bytes); /* before a DMA writes there */
void gpu_gp1(uint32_t w);
uint32_t gpu_read(void);
uint32_t gpu_stat(void);
void gpu_vblank(void);

/* rt_cdrom.c */
void cd_reset(void);
uint8_t cd_read8(uint32_t reg);
void cd_write8(uint32_t reg, uint8_t v);
void cd_dma(uint32_t dst, uint32_t words); /* data FIFO -> guest RAM */
void cd_update(void);

/* rt_mdec.c */
uint32_t mdec_mem_bytes(int* count);
void mdec_reset(void);
void mdec_free(void);
void mdec_write(uint32_t reg, uint32_t v);
uint32_t mdec_read(uint32_t reg);
/* each 1 when done now, 0 when it waits (hw_dma_finish completes it) */
int mdec_dma_in(uint32_t addr, uint32_t words);
int mdec_dma_out(uint32_t addr, uint32_t words);
int mdec_native_begin(const uint16_t* bs, uint32_t bytes);
int mdec_native_mb(uint16_t* px, unsigned rows);

/* rt_movie.c */
void xa_reset(void);
void xa_decode_sector(const uint8_t* raw);
int rt_movies_on(void);

/* rt_hle.c */
void hle_vblank(void);
