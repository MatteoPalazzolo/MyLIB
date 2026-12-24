#pragma once
#include <stdint.h>
#include <stddef.h>
#include <GLCD.h>

#define DISP_ORIENTATION  0  /* angle 0 or 90 */ 

#if  ( DISP_ORIENTATION == 90 ) || ( DISP_ORIENTATION == 270 )

#define  MAX_X  320
#define  MAX_Y  240   

#elif  ( DISP_ORIENTATION == 0 ) || ( DISP_ORIENTATION == 180 )

#define  MAX_X  240
#define  MAX_Y  320   

#endif

#define RGB565CONVERT(red, green, blue)\
		(uint16_t)( (( red   >> 3 ) << 11 ) | \
		(( green >> 2 ) << 5  ) | \
		( blue  >> 3 ))

#define HEX2RGB565(hex) \
    RGB565CONVERT((uint8_t)(((hex) >> 16) & 0xFF), \
                  (uint8_t)(((hex) >> 8)  & 0xFF), \
                  (uint8_t)((hex)         & 0xFF))
				  
#define RGB_HEX(hex) HEX2RGB565(hex)

/* Colori primari e comuni (RGB565 via RGB_HEX) */
#define MYGRAPHICS_COLOR_BLACK       RGB_HEX(0x000000u)
#define MYGRAPHICS_COLOR_WHITE       RGB_HEX(0xFFFFFFu)
#define MYGRAPHICS_COLOR_RED         RGB_HEX(0xFF0000u)
#define MYGRAPHICS_COLOR_GREEN       RGB_HEX(0x00FF00u)
#define MYGRAPHICS_COLOR_BLUE        RGB_HEX(0x0000FFu)
#define MYGRAPHICS_COLOR_YELLOW      RGB_HEX(0xFFFF00u)
#define MYGRAPHICS_COLOR_CYAN        RGB_HEX(0x00FFFFu)
#define MYGRAPHICS_COLOR_MAGENTA     RGB_HEX(0xFF00FFu)

/* Colore sentinella per trasparenza (sprite e testo/sfondo) */
#define MYGRAPHICS_TRANSPARENT       RGB_HEX(0xFF00FFu)

typedef uint16_t MyGRAPHICS_color_t;
typedef uint16_t MyGRAPHICS_palette_t[16];

typedef enum {
	MYGRAPHICS_FONT_SYSTEM = 0,
	MYGRAPHICS_FONT_GOTHIC,
} MyGRAPHICS_font_t;

typedef enum {
    MYGRAPHICS_ALIGN_H_LEFT = 0,
    MYGRAPHICS_ALIGN_H_CENTER,
    MYGRAPHICS_ALIGN_H_RIGHT
} MyGRAPHICS_align_h_t;

typedef enum {
    MYGRAPHICS_ALIGN_V_TOP = 0,
    MYGRAPHICS_ALIGN_V_MIDDLE,
    MYGRAPHICS_ALIGN_V_BOTTOM
} MyGRAPHICS_align_v_t;

typedef enum {
    MYGRAPHICS_CHAR_CLIP_PIXEL = 0, /* Taglia al singolo pixel sui bordi del box (ideale per scroll) */
    MYGRAPHICS_CHAR_CLIP_WHOLE       /* Disegna il carattere solo se entra per intero (8x16) nel box */
} MyGRAPHICS_char_clip_mode_t;

/* Testo semplice da (x, y) con supporto a MYGRAPHICS_TRANSPARENT su color e bkColor */
void MyGRAPHICS_draw_text_wrap(int32_t x, int32_t y, const char *str,
             uint16_t color, uint16_t bkColor);

/* Testo con limite rettangolare (box_x, box_y, box_w, box_h):
 * evita l'a capo automatico e clippa/ferma sui bordi del box (e dello schermo) */
void MyGRAPHICS_draw_text_bound(int32_t box_x, int32_t box_y, uint16_t box_w, uint16_t box_h,
                  const char *str, uint16_t color, uint16_t bkColor, MyGRAPHICS_char_clip_mode_t clip_mode);

/* Testo allineato dentro (box_x, box_y, box_w, box_h), con opzione
 * di riempire o meno lo sfondo del box prima del testo */
void MyGRAPHICS_draw_text_box(int32_t box_x, int32_t box_y, uint16_t box_w, uint16_t box_h,
                const char *str, uint16_t color, uint16_t bkColor,
                MyGRAPHICS_align_h_t align_h, MyGRAPHICS_align_v_t align_v);

void MyGRAPHICS_draw_filled_rect_border(int32_t x, int32_t y, uint16_t w, uint16_t h,
                          uint16_t thickness, uint16_t fillColor, uint16_t borderColor);



/* WRAPPER */

void MyGRAPHICS_init(void);

void MyGRAPHICS_draw_point(int32_t x, int32_t y, uint16_t color);

void MyGRAPHICS_draw_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t color);

void MyGRAPHICS_draw_rect(int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color);

void MyGRAPHICS_draw_sprite(int32_t x, int32_t y, uint16_t w, uint16_t h, const uint16_t *buffer_ptr);

void MyGRAPHICS_put_char(int32_t x, int32_t y, char ascii, uint16_t charColor, uint16_t bkColor);

void MyGRAPHICS_clear_screen(uint16_t color);
