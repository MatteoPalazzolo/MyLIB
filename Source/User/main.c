#include "LPC17xx.h"
#include <stdio.h>
#include <assert.h>
#include "MyTIMER_test_suite.h"
#include "MySYSTICK_test_suite.h"

int fputc(int ch, FILE *f) {
    (void)f;
    return ITM_SendChar(ch);
}

void __aeabi_assert(const char *expr, const char *file, int line) {
    printf("Assert fallita: %s in %s:%d\n", expr, file, line);
    __BKPT(0);
    while (1) {
    }
}

#include "MyLIB.h"
#include "MyENGINE.h"
#include "MyCOLLISIONS_test_suite.h"
#include "assets_songs.h"

#ifdef SIMULATOR
extern uint8_t ScaleFlag; // <- ScaleFlag needs to visible in order for the emulator to find the symbol (can be placed also inside system_LPC17xx.h but since it is RO, it needs more work)
#endif

/*----------------------------------------------------------------------------
  Main Program
 *----------------------------------------------------------------------------*/

int main (void) {
	SystemInit();

	MySYSTICK_run_test_suite();
}

