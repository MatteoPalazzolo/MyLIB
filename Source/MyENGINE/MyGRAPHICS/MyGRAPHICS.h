#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "MyLCD.h"

/* Helper da formati di colori normali a questo */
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

#define MYGRAPHICS_MAX_TARGETS 8
typedef struct ctx_target *MyGRAPHICS_target_t;

/* lifecycle */
MyGRAPHICS_target_t MyGRAPHICS_acquire_screen_target(void);
MyGRAPHICS_target_t MyGRAPHICS_create_surface_target(uint16_t *buffer, uint16_t width, uint16_t height, int32_t stride);
void MyGRAPHICS_release_target(MyGRAPHICS_target_t target); // valido per entrabe

