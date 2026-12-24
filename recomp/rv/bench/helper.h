/* helper.c: the drawing's helper on the bench's machine */
#include <stdint.h>
void helper_start(int percent); /* --helper */
void helper_hart(void);         /* --hart */
int helper_waited_for(void);
int helper_kicks(void);
uint64_t helper_clock(void);
void helper_vblank(void);
void helper_report(void);
