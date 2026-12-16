#include <stdio.h>
#include "LPC17xx.h"                    /* external LPC17xx definitions */
#include "MyLIB.h"
#include "MyLAYOUT.h"
#include "TouchPanel/TouchPanel.h"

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

extern char morse_decode(uint8_t code, uint8_t length);
extern void UI_RunTestSuite(void);

static uint8_t current_cell_index = 0;
static char 	 current_cell_string[16] = "";
static uint8_t current_cell_string_len = 0;

static char 	 nextChar = '.';
static uint8_t bin_repr = 0b00000;
static uint8_t len = 0;

#define HEADER_HEIGHT 45
#define FOOTER_HEIGHT 35

#define CELL_BORDER_THICKNESS 2U

#define CELL_WIDTH (MAX_X / 3)
#define CELL_HEIGHT ((MAX_Y - HEADER_HEIGHT - FOOTER_HEIGHT) / 3)

void draw_cell(char c) {
	ITM_SendChar('c');
	uint16_t col = current_cell_index % 3;
	uint16_t row = current_cell_index / 3;
	uint16_t x = col * CELL_WIDTH;
	uint16_t y = 45 + row * CELL_HEIGHT;
  UI_DrawFilledRectBorder(x, y, CELL_WIDTH, CELL_HEIGHT, CELL_BORDER_THICKNESS, CELL_FILL_COLOR, CELL_LINE_COLOR);
	UI_TextBox(x, y, CELL_WIDTH, CELL_HEIGHT, current_cell_string, UI_COLOR_BLACK, UI_TRANSPARENT, UI_ALIGN_CENTER, UI_VALIGN_MIDDLE);
	if (c) {
		char str[2];
		str[0] = c;
		str[1] = 0;
		UI_TextBox(x, y, CELL_WIDTH, CELL_HEIGHT, str, UI_COLOR_BLACK, UI_TRANSPARENT, UI_ALIGN_CENTER, UI_VALIGN_MIDDLE);
	}
}

// 240 x 320 
void draw_ui_base(void) {
	
	LCD_DrawRect(    0,        	 0,   MAX_X,              45,  BG_COLOR);
	UI_TextBox(0, 0, MAX_X, 45, "MORSE CODE DECODER", TX_COLOR, UI_TRANSPARENT, UI_ALIGN_CENTER, UI_VALIGN_MIDDLE);
	
	LCD_DrawRect(    0,        	 46,   MAX_X,  (MAX_Y-45-34-1) - 1,  RGB_HEX(0xFFFFFF));
	
	LCD_DrawLine(    0,    45+80*0,   MAX_X - 1,     45+80*0,  LN_COLOR);
	LCD_DrawLine(    0,    45+80*1,   MAX_X - 1,     45+80*1,  LN_COLOR);
	LCD_DrawLine(    0,    45+80*2,   MAX_X - 1,     45+80*2,  LN_COLOR);
	LCD_DrawLine(    0,    45+80*3,   MAX_X - 1,     45+80*3,  LN_COLOR);
	
	LCD_DrawLine( 80*1,         46,    80*1,   46 + (MAX_Y-45-34-1) - 1,  LN_COLOR);
	LCD_DrawLine( 80*2,         46,    80*2,   46 + (MAX_Y-45-34-1) - 1,  LN_COLOR);

	LCD_DrawRect(    0,   MAX_Y-34,   MAX_X,              34,  BG_COLOR);
	UI_TextBox(0, MAX_Y-34, MAX_X, 34, "KEY 1 : INPUT | INT0 : CLEAR", TX_COLOR, UI_TRANSPARENT, UI_ALIGN_CENTER, UI_VALIGN_MIDDLE);
	
}


static void on_button_click(void) {
	
	// start timer for char commit
	MyTIMER_start(MyTIMER_T0);
	
	// reset timer for world commit	
	MyTIMER_stop (MyTIMER_T1);
	MyTIMER_reset(MyTIMER_T1);
	
}

// commit char
static void commit_char(void) {
	
	// reset timer for char commit
	MyTIMER_stop (MyTIMER_T0);
	MyTIMER_reset(MyTIMER_T0);
	
	// avoid byte overflow, no valid letter above len 5 
	if (len < 5) {
		switch (nextChar) {
			case '.' :
				len++;
				break;
			case '\0': 
				break;
			case '-' : 
				bin_repr |= 1U << len++;
				break;
		}
		
		ITM_SendChar(nextChar);
	
		if (nextChar == '.' || nextChar == '-') {
			// MyLED_out(0b00000000 | (1U<<len)-1);
			current_cell_string[current_cell_string_len] = nextChar;
			current_cell_string[current_cell_string_len+1] = ' ';
			current_cell_string[current_cell_string_len+2] = '\0';
			current_cell_string_len += 2;
			draw_cell('\0');
		}
	}
	

	
	// char reset
	nextChar = '.';
	
	// start timer for world commit
	MyTIMER_start(MyTIMER_T1);
	
}

static void on_t0_150ms(void) {
	nextChar = '\0';
	// MyLED_out(0b10000000 | (1U<<len)-1);
}

static void on_t0_300ms(void) {
	nextChar = '-';
	// MyLED_out(0b11000000 | (1U<<len)-1);
}

static void commit_world(void) {
	char c = morse_decode(bin_repr,len);
	bin_repr = 0;
	len = 0;
	
	draw_cell(c);
	
	if (current_cell_index <= 8)
		current_cell_index++;
	else
		current_cell_index=0;
	
  current_cell_string_len = 0;
	for (uint8_t i = 0; i<16; i++)
		current_cell_string[i] = '\0';
	
	draw_cell('\0');
	
}

int main (void) {
  	
	SystemInit();  												// System Initialization (i.e., PLL)
  
	LCD_Initialization();
	
	// TP_Init();
	// TouchPanel_Calibrate();
	// LCD_Clear_HH(UI_COLOR_BLACK, UI_COLOR_BLUE);
	
	// GUI_TextWrap(0,  10, (uint8_t *) " CAN1 --> CAN 2 ", RGB565CONVERT(0xFF,0x00,0x00), Black);			
	// GUI_TextWrap(0, 160, (uint8_t *) " CAN2 --> CAN 1 ", Red, White);			
	// GUI_TextWrap(150, 280, (uint8_t *) " touch here : 1 sec to clear ", Black, Red);
	
	// MyLED_init();
	// printf("i guess bro\n");
	
	MyBUTTON_init(MyBUTTON_KEY1, 0 /*MyBUTTON_KEY1*/);
	MyBUTTON_bind(MyBUTTON_KEY1, MyBUTTON_ONCLICK  , on_button_click);
	MyBUTTON_bind(MyBUTTON_KEY1, MyBUTTON_ONRELEASE, commit_char);
	
	// MyRIT_init();
	// MyRIT_bind(do_led,    30,  0);
	// MyRIT_bind(do_do_led, 30, 15);
	// MyRIT_enable();
	
	MyTIMER_init(MyTIMER_T0 | MyTIMER_T1);
	MyTIMER_set_timers_by_resolution(MyTIMER_T0 | MyTIMER_T1, 1000 /*1ms*/); 
	MyTIMER_set_match(MyTIMER_T0, MyTIMER_MR0,  150 /*150ms*/, MyTIMER_MODE_INT, on_t0_150ms);
	MyTIMER_set_match(MyTIMER_T0, MyTIMER_MR1,  300 /*300ms*/, MyTIMER_MODE_INT | MyTIMER_MODE_RESET | MyTIMER_MODE_STOP, on_t0_300ms);
	MyTIMER_set_match(MyTIMER_T1, MyTIMER_MR0, 2000 /*  2s */, MyTIMER_MODE_INT | MyTIMER_MODE_RESET | MyTIMER_MODE_STOP, commit_world);
	
	draw_ui_base();
	// UI_RunTestSuite();

	//////////////////////////////////////////////////////////////////////////////
	
	// LPC_SC->PCON |= 0x1;									/* power-down	mode										*/
	// LPC_SC->PCON &= ~(0x2);								
	// SCB->SCR |= 0x2;											/* set SLEEPONEXIT */
	
  while (1)	
  {
		__ASM("wfi");
  }
	
}
