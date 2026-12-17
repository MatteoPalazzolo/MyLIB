#pragma once
#include "GLCD.h"
#include <stdint.h>

#define RGB_HEX(hex) HEX2RGB565(hex)

/* Colori primari e comuni (RGB565 via RGB_HEX) */
#define UI_COLOR_BLACK       RGB_HEX(0x000000u)
#define UI_COLOR_WHITE       RGB_HEX(0xFFFFFFu)
#define UI_COLOR_RED         RGB_HEX(0xFF0000u)
#define UI_COLOR_GREEN       RGB_HEX(0x00FF00u)
#define UI_COLOR_BLUE        RGB_HEX(0x0000FFu)

#define UI_COLOR_YELLOW      RGB_HEX(0xFFFF00u)
#define UI_COLOR_CYAN        RGB_HEX(0x00FFFFu)
#define UI_COLOR_MAGENTA     RGB_HEX(0xFF00FFu)

/* Colore sentinella per trasparenza (sprite e testo/sfondo) */
#define UI_TRANSPARENT       RGB_HEX(0xFF00FFu)

typedef enum {
    UI_ALIGN_LEFT = 0,
    UI_ALIGN_CENTER,
    UI_ALIGN_RIGHT
} UI_AlignH;

typedef enum {
    UI_VALIGN_TOP = 0,
    UI_VALIGN_MIDDLE,
    UI_VALIGN_BOTTOM
} UI_AlignV;

typedef enum {
    UI_CHAR_CLIP_PIXEL = 0, /* Taglia al singolo pixel sui bordi del box (ideale per scroll) */
    UI_CHAR_CLIP_WHOLE       /* Disegna il carattere solo se entra per intero (8x16) nel box */
} UI_CharClipMode;

typedef struct
{
    uint16_t w;
    uint16_t h;
    const uint16_t *buffer_ptr;
} UI_Sprite;

/* Testo semplice da (x, y) con supporto a UI_TRANSPARENT su color e bkColor */
void UI_TextWrap(uint16_t x, uint16_t y, const char *str,
             uint16_t color, uint16_t bkColor);

/* Testo con limite rettangolare (box_x, box_y, box_w, box_h):
 * evita l'a capo automatico e clippa/ferma sui bordi del box */
void UI_TextBound(uint16_t box_x, uint16_t box_y, uint16_t box_w, uint16_t box_h,
                  const char *str, uint16_t color, uint16_t bkColor, UI_CharClipMode clip_mode);

/* Testo allineato dentro (box_x, box_y, box_w, box_h), con opzione
 * di riempire o meno lo sfondo del box prima del testo */
void UI_TextBox(uint16_t box_x, uint16_t box_y, uint16_t box_w, uint16_t box_h,
                const char *str, uint16_t color, uint16_t bkColor,
                UI_AlignH align_h, UI_AlignV align_v);

void UI_DrawFilledRectBorder(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                          uint16_t thickness, uint16_t fillColor, uint16_t borderColor);

void UI_DrawSprite(uint16_t x, uint16_t y, const UI_Sprite *spriteptr);