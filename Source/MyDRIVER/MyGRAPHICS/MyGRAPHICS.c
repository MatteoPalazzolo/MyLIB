#include "MyGRAPHICS.h"
#include "AsciiLib.h"
#include "GLCD.h"
#include <stddef.h>

#define UI_CHAR_W  8u
#define UI_CHAR_H  16u


void UI_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color) {
	LCD_DrawLine(x0, y0, x1, y1, color);
}

void UI_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
	LCD_DrawRect(x, y, w, h, color);
}			

void UI_PutChar(uint16_t Xpos, uint16_t Ypos, char ASCI, uint16_t charColor, uint16_t bkColor) {
	LCD_PutChar(Xpos, Ypos, ASCI, charColor, bkColor);
}

void UI_DrawSprite(uint16_t x, uint16_t y, const UI_Sprite *spriteptr) {
	if (spriteptr == NULL) return;
	LCD_DrawSprite(x, y, spriteptr->w, spriteptr->h, spriteptr->buffer_ptr);
}

void UI_DrawPoint(uint16_t Xpos,uint16_t Ypos,uint16_t point) {
	LCD_SetPoint(Xpos, Ypos, point);
}


void UI_Clear(uint16_t color) {
	LCD_DrawRect(0, 0, MAX_X, MAX_Y, color);
}


/* Disegna un singolo glifo 8x16 clippato dentro [min_x, max_x) x [min_y, max_y)
 * e clampato su [0, MAX_X) x [0, MAX_Y), rispettando UI_TRANSPARENT. */
static void ui_draw_char_clipped(int32_t x, int32_t y, char ch,
                                 uint16_t color, uint16_t bkColor,
                                 uint16_t min_x, uint16_t min_y,
                                 uint16_t max_x, uint16_t max_y)
{
    uint8_t buffer[UI_CHAR_H];
    uint16_t row, col;

    if (color == UI_TRANSPARENT && bkColor == UI_TRANSPARENT)
    {
        return;
    }

    if (max_x > MAX_X)
    {
        max_x = MAX_X;
    }
    if (max_y > MAX_Y)
    {
        max_y = MAX_Y;
    }

    /* Rigetto rapido se l'intero 8x16 è fuori dal rettangolo di clip */
    if (x + (int32_t)UI_CHAR_W <= (int32_t)min_x || x >= (int32_t)max_x ||
        y + (int32_t)UI_CHAR_H <= (int32_t)min_y || y >= (int32_t)max_y)
    {
        return;
    }

    GetASCIICode(buffer, (uint8_t)ch);

    for (row = 0u; row < UI_CHAR_H; row++)
    {
        int32_t py = y + (int32_t)row;
        if (py < (int32_t)min_y)
        {
            continue;
        }
        if (py >= (int32_t)max_y)
        {
            break;
        }

        for (col = 0u; col < UI_CHAR_W; col++)
        {
            int32_t px = x + (int32_t)col;
            uint8_t bit_set;

            if (px < (int32_t)min_x)
            {
                continue;
            }
            if (px >= (int32_t)max_x)
            {
                break;
            }

            bit_set = (buffer[row] & (uint8_t)(0x80u >> col)) != 0u;

            if (bit_set)
            {
                if (color != UI_TRANSPARENT)
                {
                    LCD_SetPoint((uint16_t)px, (uint16_t)py, color);
                }
            }
            else
            {
                if (bkColor != UI_TRANSPARENT)
                {
                    LCD_SetPoint((uint16_t)px, (uint16_t)py, bkColor);
                }
            }
        }
    }
}

static uint16_t ui_strlen_u16(const char *str)
{
    uint16_t len = 0u;
    if (str == NULL)
    {
        return 0u;
    }
    while (str[len] != '\0')
    {
        len++;
    }
    return len;
}

/* Disegna un singolo carattere in (x, y) rispettando UI_TRANSPARENT.
 * Se bkColor != UI_TRANSPARENT e color != UI_TRANSPARENT, usa PutChar.
 * Se bkColor == UI_TRANSPARENT, disegna solo i bit '1' del glifo. */
static void ui_draw_char_raw(uint16_t x, uint16_t y, char ch,
                             uint16_t color, uint16_t bkColor)
{
    uint8_t buffer[UI_CHAR_H];
    uint16_t row, col;

    if (x >= MAX_X || y >= MAX_Y)
    {
        return;
    }

    if (color == UI_TRANSPARENT && bkColor == UI_TRANSPARENT)
    {
        return;
    }

    if (bkColor != UI_TRANSPARENT && color != UI_TRANSPARENT)
    {
        LCD_PutChar(x, y, (uint8_t)ch, color, bkColor);
        return;
    }

    GetASCIICode(buffer, (uint8_t)ch);
    for (row = 0u; row < UI_CHAR_H; row++)
    {
        uint16_t py = y + row;
        if (py >= MAX_Y)
        {
            break;
        }
        for (col = 0u; col < UI_CHAR_W; col++)
        {
            uint16_t px = x + col;
            uint8_t bit_set = (buffer[row] & (uint8_t)(0x80u >> col)) != 0u;

            if (px >= MAX_X)
            {
                break;
            }

            if (bit_set)
            {
                if (color != UI_TRANSPARENT)
                {
                    LCD_SetPoint(px, py, color);
                }
            }
            else
            {
                if (bkColor != UI_TRANSPARENT)
                {
                    LCD_SetPoint(px, py, bkColor);
                }
            }
        }
    }
}

void UI_TextWrap(uint16_t x, uint16_t y, const char *str,
             uint16_t color, uint16_t bkColor)
{
    uint16_t cur_x = x;
    uint16_t cur_y = y;

    if (str == NULL || str[0] == '\0')
    {
        return;
    }

    while (*str != '\0')
    {
        ui_draw_char_raw(cur_x, cur_y, *str, color, bkColor);

        if (cur_x + UI_CHAR_W < MAX_X)
        {
            cur_x += UI_CHAR_W;
        }
        else if (cur_y + UI_CHAR_H < MAX_Y)
        {
            cur_x = 0u;
            cur_y += UI_CHAR_H;
        }
        else
        {
            cur_x = 0u;
            cur_y = 0u;
        }

        str++;
    }
}

/* Testo con limite rettangolare (box_x, box_y, box_w, box_h):
 * - evita l'a capo automatico e clippa/ferma sui bordi del box */
void UI_TextBound(uint16_t box_x, uint16_t box_y, uint16_t box_w, uint16_t box_h,
                  const char *str, uint16_t color, uint16_t bkColor,
                  UI_CharClipMode clip_mode)
{
    uint16_t box_right;
    uint16_t box_bottom;
    uint32_t cur_x;

    if (str == NULL || str[0] == '\0' || box_w == 0u || box_h == 0u)
    {
        return;
    }

    if (box_x >= MAX_X || box_y >= MAX_Y)
    {
        return;
    }

    box_right  = ((uint32_t)box_x + box_w > MAX_X) ? MAX_X : (uint16_t)(box_x + box_w);
    box_bottom = ((uint32_t)box_y + box_h > MAX_Y) ? MAX_Y : (uint16_t)(box_y + box_h);

    if (clip_mode == UI_CHAR_CLIP_WHOLE)
    {
        /* L'altezza del glifo (16 px) deve entrare per intero nel box */
        if ((uint32_t)box_y + UI_CHAR_H > box_bottom)
        {
            return;
        }

        cur_x = box_x;
        while (*str != '\0')
        {
            if (cur_x + UI_CHAR_W > box_right)
            {
                break;
            }

            ui_draw_char_clipped((int32_t)cur_x, (int32_t)box_y, *str,
                                 color, bkColor,
                                 box_x, box_y, box_right, box_bottom);
            cur_x += UI_CHAR_W;
            str++;
        }
    }
    else /* UI_CHAR_CLIP_PIXEL */
    {
        /* Se non c'è nemmeno 1 px verticale visibile nel box, esce */
        if (box_y >= box_bottom)
        {
            return;
        }

        cur_x = box_x;
        while (*str != '\0')
        {
            if (cur_x >= box_right)
            {
                break;
            }

            ui_draw_char_clipped((int32_t)cur_x, (int32_t)box_y, *str,
                                 color, bkColor,
                                 box_x, box_y, box_right, box_bottom);
            cur_x += UI_CHAR_W;
            str++;
        }
    }
}

void UI_TextBox(uint16_t box_x, uint16_t box_y, uint16_t box_w, uint16_t box_h,
                const char *str, uint16_t color, uint16_t bkColor,
                UI_AlignH align_h, UI_AlignV align_v)
{
    uint16_t box_right;
    uint16_t box_bottom;
    uint16_t eff_w;
    uint16_t eff_h;
    uint16_t len;
    uint32_t text_w;
    int32_t start_x;
    int32_t start_y;
    uint16_t avail_w;

    if (box_w == 0u || box_h == 0u || box_x >= MAX_X || box_y >= MAX_Y)
    {
        return;
    }

    box_right  = (uint32_t)box_x + box_w > MAX_X ? MAX_X : (uint16_t)(box_x + box_w);
    box_bottom = (uint32_t)box_y + box_h > MAX_Y ? MAX_Y : (uint16_t)(box_y + box_h);
    eff_w = box_right - box_x;
    eff_h = box_bottom - box_y;

    if (bkColor != UI_TRANSPARENT && eff_w > 0u && eff_h > 0u)
    {
        LCD_DrawRect(box_x, box_y, eff_w, eff_h, bkColor);
    }

    if (str == NULL || str[0] == '\0')
    {
        return;
    }

    len = ui_strlen_u16(str);
    text_w = (uint32_t)len * UI_CHAR_W;

    /* Allineamento orizzontale all'interno del box */
    if (align_h == UI_ALIGN_CENTER)
    {
        start_x = (int32_t)box_x + ((int32_t)eff_w - (int32_t)text_w) / 2;
    }
    else if (align_h == UI_ALIGN_RIGHT)
    {
        start_x = (int32_t)box_x + (int32_t)eff_w - (int32_t)text_w;
    }
    else
    {
        start_x = (int32_t)box_x;
    }

    /* Allineamento verticale all'interno del box */
    if (align_v == UI_VALIGN_MIDDLE)
    {
        start_y = (int32_t)box_y + ((int32_t)eff_h - (int32_t)UI_CHAR_H) / 2;
    }
    else if (align_v == UI_VALIGN_BOTTOM)
    {
        start_y = (int32_t)box_y + (int32_t)eff_h - (int32_t)UI_CHAR_H;
    }
    else
    {
        start_y = (int32_t)box_y;
    }

    /* Evita che il testo parta prima del bordo sinistro o superiore del box */
    if (start_x < (int32_t)box_x)
    {
        start_x = (int32_t)box_x;
    }
    if (start_y < (int32_t)box_y)
    {
        start_y = (int32_t)box_y;
    }

    if ((uint32_t)start_x >= box_right || (uint32_t)start_y + UI_CHAR_H > box_bottom)
    {
        return;
    }

    avail_w = box_right - (uint16_t)start_x;
    UI_TextBound((uint16_t)start_x, (uint16_t)start_y, avail_w, UI_CHAR_H,
                 str, color, bkColor, UI_CHAR_CLIP_WHOLE);
}

static void UI_DrawRectBorder(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t thickness, uint16_t color)
{
		
#ifdef UI_TRANSPARENT
		if (color == UI_TRANSPARENT) return;
#endif
	
    if (w == 0 || h == 0 || thickness == 0)
    {
        return;
    }

    /* Caso rapido: bordo da 1 pixel con LCD_DrawLine */
    if (thickness == 1)
    {
        uint16_t x1 = x + w - 1;
        uint16_t y1 = y + h - 1;

        /* Lato superiore */
        LCD_DrawLine(x, y, x1, y, color);

        /* Lato inferiore (evita doppio passaggio se h == 1) */
        if (h > 1)
        {
            LCD_DrawLine(x, y1, x1, y1, color);
        }

        /* Lati sinistro e destro (escludendo i 4 angoli già tracciati) */
        if (h > 2)
        {
            LCD_DrawLine(x, y + 1, x, y1 - 1, color);
            if (w > 1)
            {
                LCD_DrawLine(x1, y + 1, x1, y1 - 1, color);
            }
        }
        return;
    }

    /* Se lo spessore copre almeno metà della larghezza o dell'altezza,
     * il rettangolo risulta pieno: disegna un unico blocco. */
    if ((uint32_t)thickness * 2 >= w || (uint32_t)thickness * 2 >= h)
    {
        LCD_DrawRect(x, y, w, h, color);
        return;
    }

    /* Lato superiore */
    LCD_DrawRect(x, y, w, thickness, color);

    /* Lato inferiore */
    LCD_DrawRect(x, y + h - thickness, w, thickness, color);

    /* Lato sinistro */
    LCD_DrawRect(x, y + thickness, thickness, h - 2 * thickness, color);

    /* Lato destro */
    LCD_DrawRect(x + w - thickness, y + thickness, thickness, h - 2 * thickness, color);
}

void UI_DrawFilledRectBorder(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                             uint16_t thickness, uint16_t fillColor, uint16_t borderColor)
{
    if (w == 0u || h == 0u)
    {
        return;
    }

#ifdef UI_TRANSPARENT
    if (fillColor != UI_TRANSPARENT)
#endif
    {
        if (thickness == 0u)
        {
            LCD_DrawRect(x, y, w, h, fillColor);
        }
        else if (w > 2u * thickness && h > 2u * thickness)
        {
            LCD_DrawRect(x + thickness, y + thickness,
                         w - 2u * thickness, h - 2u * thickness, fillColor);
        }
    }

    if (thickness > 0u)
    {
#ifdef UI_TRANSPARENT
        if (borderColor != UI_TRANSPARENT)
#endif
        {
            UI_DrawRectBorder(x, y, w, h, thickness, borderColor);
        }
    }
}

void UI_draw_sprite(UI_Sprite *sprite,
                              uint32_t x,
                              uint32_t y,
                              uint32_t x_offset,
                              uint32_t y_offset,
                              uint32_t x_size,
                              uint32_t y_size)
{
    if (sprite == NULL || sprite->buffer_ptr == NULL)
    {
        return;
    }

    if (x_offset >= (uint32_t)sprite->w || y_offset >= (uint32_t)sprite->h)
    {
        return;
    }

    const uint16_t *offset_ptr =
        &sprite->buffer_ptr[y_offset * (uint32_t)sprite->w + x_offset];

    LCD_DrawSprite((int32_t)x,
                   (int32_t)y,
                   (uint16_t)x_size,
                   (uint16_t)y_size,
                   offset_ptr);
}
