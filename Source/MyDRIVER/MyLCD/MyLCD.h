#pragma once
#include <stdint.h>

void LCD_init(void);

void LCD_draw_point (int32_t x, int32_t y, uint16_t color);
void LCD_draw_rect  (int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color); 							
void LCD_draw_sprite(int32_t x, int32_t y, uint16_t w, uint16_t h, const uint16_t *buffer, int32_t stride);

// void LCD_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color); 						
// void LCD_PutChar(uint16_t x, uint16_t y, char ASCI, uint16_t charColor, uint16_t bkColor);			


