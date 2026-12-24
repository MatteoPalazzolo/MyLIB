#include "LPC17xx.h"
#include "MyCOMMON.h"
#include <stdbool.h>
#include <stdint.h>

/* TYPEDEFS */

typedef struct {
	bool is_select;
	bool is_down;
	bool is_left;
	bool is_right;
	bool is_up;
} MyJOYSTICK_raw_state_t;

typedef struct {
	bool is_select;
	struct {
		int8_t x, y;
	} dir;
} MyJOYSTICK_state_t;


/* FUNCTIONS */

void MyJOYSTICK_init(void);

MyJOYSTICK_raw_state_t MyJOYSTICK_get_raw_state(void);

MyJOYSTICK_state_t MyJOYSTICK_get_state(void);


