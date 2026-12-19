#include <stdio.h>
#include "LPC17xx.h"                    /* external LPC17xx definitions */
#include "MyLIB.h"
#include "MyGRAPHICS.h"
#include "MyTOUCH.h"
#include "MyRENDERING_test_suite.h"
#include "MyTIME.h"
#include "MySYSTICK.h"

#ifdef SIMULATOR
extern uint8_t ScaleFlag; // <- ScaleFlag needs to visible in order for the emulator to find the symbol (can be placed also inside system_LPC17xx.h but since it is RO, it needs more work)
#endif

#define BG_COLOR RGB_HEX(0x1b5da8)
#define TX_COLOR RGB_HEX(0xe0f7ff)
#define LN_COLOR RGB_HEX(0xcccccc)
#define CELL_LINE_COLOR RGB_HEX(0x0e6ba8)
#define CELL_FILL_COLOR RGB_HEX(0xd2f3fa)

#if !defined(__MICROLIB)
    #define printf(...) ((void)0)
#endif

/* Reindirizza l'output della printf */
//int fputc(int ch, FILE *f) {
    /* Opzione 1: invio tramite canale di debug SWO/ITM */
    // return ITM_SendChar(ch);
//}

/*----------------------------------------------------------------------------
  Main Program
 *----------------------------------------------------------------------------*/

static void sync_handler(void) {
	ITM_SendChar('S');
}
static void interrupt_handler(void) {
	ITM_SendChar('I');
}

int main (void) {
  	
	SystemInit();  												// System Initialization (i.e., PLL)
	MySYSTICK_init(MYSYSTICK_MS_TIMESCALE);
	
	
	MyTIME_vtimer_t sync_vtimer = MyTIME_create_vtimer(
		MYTIME_SYNC,
		true,
		2,
		sync_handler
	);
	MyTIME_vtimer_t interrupt_vtimer = MyTIME_create_vtimer(
		MYTIME_INTERRUPT,
		true,
		2,
		interrupt_handler
	);
	
	MyTIME_start_vtimer(sync_vtimer);
	MyTIME_start_vtimer(interrupt_vtimer);
	
	while (1) {
		MyTIME_sync_handler();
	}
}

