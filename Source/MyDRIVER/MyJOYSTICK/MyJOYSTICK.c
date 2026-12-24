#include "LPC17xx.h"
#include "MyJOYSTICK.h"
#include <stdbool.h>
#include <stdint.h>

void MyJOYSTICK_init(void) {
	/* P1.25 - Select: GPIO (bits 19:18 in PINSEL3) + Input (bit 25 in FIODIR) */
	LPC_PINCON->PINSEL3 &= ~(0b11 << 18);
	LPC_GPIO1->FIODIR   &= ~(0b01 << 25);

	/* P1.26 - Down: GPIO (bits 21:20 in PINSEL3) + Input (bit 26 in FIODIR) */
	LPC_PINCON->PINSEL3 &= ~(0b11 << 20);
	LPC_GPIO1->FIODIR   &= ~(0b01 << 26);

	/* P1.27 - Left: GPIO (bits 23:22 in PINSEL3) + Input (bit 27 in FIODIR) */
	LPC_PINCON->PINSEL3 &= ~(0b11 << 22);
	LPC_GPIO1->FIODIR   &= ~(0b01 << 27);

	/* P1.28 - Right: GPIO (bits 25:24 in PINSEL3) + Input (bit 28 in FIODIR) */
	LPC_PINCON->PINSEL3 &= ~(0b11 << 24);
	LPC_GPIO1->FIODIR   &= ~(0b01 << 28);

	/* P1.29 - Up: GPIO (bits 27:26 in PINSEL3) + Input (bit 29 in FIODIR) */
	LPC_PINCON->PINSEL3 &= ~(0b11 << 26);
	LPC_GPIO1->FIODIR   &= ~(0b01 << 29);
}

/* DOCS (Active on LOW)
P1.25 Select
P1.26 Down
P1.27 Left
P1.28 Right 
P1.29 Up
*/

MyJOYSTICK_raw_state_t MyJOYSTICK_get_raw_state(void) {
	return (MyJOYSTICK_raw_state_t){
		.is_select 	= !(LPC_GPIO1->FIOPIN & (0b1<<25)),
		.is_down 	= !(LPC_GPIO1->FIOPIN & (0b1<<26)),
		.is_left 	= !(LPC_GPIO1->FIOPIN & (0b1<<27)),
		.is_right 	= !(LPC_GPIO1->FIOPIN & (0b1<<28)),
		.is_up 		= !(LPC_GPIO1->FIOPIN & (0b1<<29)),
	};
}

MyJOYSTICK_state_t MyJOYSTICK_get_state(void) {
	MyJOYSTICK_raw_state_t s = MyJOYSTICK_get_raw_state();
	return (MyJOYSTICK_state_t){
		.is_select 	= s.is_select,
		.dir = {
			.x = s.is_right - s.is_left,
			.y = s.is_up - s.is_down 
		}
	};
}
