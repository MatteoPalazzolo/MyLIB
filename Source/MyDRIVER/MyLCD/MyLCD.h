#pragma once
#include <stdint.h>

void LCD_Initialization(void);
void LCD_SetPoint(uint16_t Xpos,uint16_t Ypos,uint16_t point);
void LCD_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color); 							/* edit  */
void LCD_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color); 								/* added */
/* stride = w if the whole sprite is not clipping */
void LCD_DrawSprite(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *sprite, uint16_t stride);	/* added */
void LCD_PutChar(uint16_t Xpos, uint16_t Ypos, char ASCI, uint16_t charColor, uint16_t bkColor);				/* edit  */
