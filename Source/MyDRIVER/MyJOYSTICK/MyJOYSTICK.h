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
} MyJOYSTICK_raw_state;

typedef struct {
	bool is_select;
	struct {
		int8_t x, y;
	} dir;
} MyJOYSTICK_state;


/* FUNCTIONS */

void MyJOYSTICK_init(void);

MyJOYSTICK_raw_state MyJOYSTICK_get_raw_state(void);

MyJOYSTICK_state MyJOYSTICK_get_state(void);


