#include "MyGRAPHICS.h"
#include "LPC17xx.h"
#include "MyTIMER.h"
#include "stdbool.h"
#include "stdio.h"
static uint32_t count = 0u;
static bool on = true;
void results(MyTIMER_handle_t *t0,MyTIMER_match_id_t interrupt_id){
	bool on = false;
	printf("the whole screen was been refrashed %u times",count);
}
void UI_Test_Clear1Sec(void)	
{
    bool on = true;
    
    uint16_t colors[4] = { UI_COLOR_BLUE, UI_COLOR_RED , UI_COLOR_CYAN,UI_COLOR_BLACK};
		
//timer start
		void LCD_Initialization(void);
		MyTIMER_handle_t *t0 = MyTIMER_get_handle(TIMER_0);
		MyTIMER_init_timescale(t0, SECONDS, FORTH);
		MyTIMER_init_match(t0, INTERRUPT_0, 1, GENERATE_INTERRUPT | STOP_AFTER);
		MyTIMER_set_match_callback(t0, INTERRUPT_0, results);
		MyTIMER_start(t0);
		
		while(on){
			UI_Clear(colors[count %4]);
        count++;	
		}
}