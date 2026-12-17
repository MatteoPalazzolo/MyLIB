#include "LPC17xx.h"
#include "MyJOYSTICK.h"
#include <stdbool.h>
#include <stdint.h>

void MyJOYSTICK_init(void) {
	/* joystick up functionality */
	LPC_PINCON->PINSEL3 &= ~(0b11<<26);	//PIN mode GPIO (00b value per P1.29)
	LPC_GPIO1->FIODIR   &= ~(0b01<<29);	//P1.29 Input (joysticks on PORT1 defined as Input) 
	
	/* joystick down functionality */
	LPC_PINCON->PINSEL3 &= ~(0b11<<20);	//PIN mode GPIO (00b value per P1.26)
	LPC_GPIO1->FIODIR   &= ~(0b01<<26);	//P1.26 Input (joysticks on PORT1 defined as Input) 
}

/* DOCS (Active on LOW)
P1.25 Select
P1.26 Down
P1.27 Left
P1.28 Right 
P1.29 Up
*/

typedef struct {
	bool is_select;
	bool is_down;
	bool is_left;
	bool is_right;
	bool is_up;
} MyJOYSTICK_raw_state;

typedef struct {
	bool is_select;
	struct {
		int8_t x;
		int8_t y;
	} dir;
} MyJOYSTICK_state;

MyJOYSTICK_raw_state MyJOYSTICK_get_raw_state(void) {
	return (MyJOYSTICK_raw_state){
		.is_select 	= !(LPC_GPIO1->FIOPIN & (0b1<<25)),
		.is_down 	= !(LPC_GPIO1->FIOPIN & (0b1<<26)),
		.is_left 	= !(LPC_GPIO1->FIOPIN & (0b1<<27)),
		.is_right 	= !(LPC_GPIO1->FIOPIN & (0b1<<28)),
		.is_up 		= !(LPC_GPIO1->FIOPIN & (0b1<<29)),
	};
}

MyJOYSTICK_state MyJOYSTICK_get_state(void) {
	MyJOYSTICK_raw_state s = MyJOYSTICK_get_raw_state();
	return (MyJOYSTICK_state){
		.is_select 	= s.is_select,
		.dir = {
			.x = s.is_right - s.is_left,
			.y = s.is_up - s.is_down 
		}
	};
}
