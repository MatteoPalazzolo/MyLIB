#include "MyGRAPHICS.h"
#include "AsciiLib.h"
#include "GLCD.h"
#include <stddef.h>

#define UI_CHAR_W  8u
#define UI_CHAR_H  16u


void MyGRAPHICS_init(void) {
	LCD_Initialization();
}

void MyGRAPHICS_draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color) {
	LCD_DrawLine(x0, y0, x1, y1, color);
}

void MyGRAPHICS_draw_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) {
	/* Clip su schermo: LCD_DrawRect accetta solo coordinate non negative */
	if (w <= 0 || h <= 0) return;

	int32_t x0 = (x < 0) ? 0 : x;
	int32_t y0 = (y < 0) ? 0 : y;
	int32_t x1 = (x + w > (int32_t)MAX_X) ? (int32_t)MAX_X : (x + w);
	int32_t y1 = (y + h > (int32_t)MAX_Y) ? (int32_t)MAX_Y : (y + h);

	if (x0 >= x1 || y0 >= y1) return;

	LCD_DrawRect((uint16_t)x0, (uint16_t)y0, (uint16_t)(x1 - x0), (uint16_t)(y1 - y0), color);
}			

void MyGRAPHICS_put_char(uint16_t Xpos, uint16_t Ypos, char ASCI, uint16_t charColor, uint16_t bkColor) {
	LCD_PutChar(Xpos, Ypos, ASCI, charColor, bkColor);
}

void MyGRAPHICS_draw_sprite(int32_t x, int32_t y, uint16_t w, uint16_t h, const uint16_t *buffer_ptr) {
	if (buffer_ptr == NULL) return;
	LCD_DrawSprite(x, y, w, h, buffer_ptr);
}

void MyGRAPHICS_draw_point(uint16_t Xpos,uint16_t Ypos,uint16_t point) {
	LCD_SetPoint(Xpos, Ypos, point);
}


void MyGRAPHICS_clear_screen(uint16_t color) {
	LCD_DrawRect(0, 0, MAX_X, MAX_Y, color);
}


/* Disegna un singolo glifo 8x16 clippato dentro [min_x, max_x) x [min_y, max_y)
 * e clampato su [0, MAX_X) x [0, MAX_Y), rispettando MYGRAPHICS_TRANSPARENT. */
static void ui_draw_char_clipped(int32_t x, int32_t y, char ch,
                                 uint16_t color, uint16_t bkColor,
                                 uint16_t min_x, uint16_t min_y,
                                 uint16_t max_x, uint16_t max_y)
{
    uint8_t buffer[UI_CHAR_H];
    uint16_t row, col;

    if (color == MYGRAPHICS_TRANSPARENT && bkColor == MYGRAPHICS_TRANSPARENT)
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

    /* Rigetto rapido se l'intero 8x16 � fuori dal rettangolo di clip */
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
                if (color != MYGRAPHICS_TRANSPARENT)
                {
                    LCD_SetPoint((uint16_t)px, (uint16_t)py, color);
                }
            }
            else
            {
                if (bkColor != MYGRAPHICS_TRANSPARENT)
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

/* Disegna un singolo carattere in (x, y) rispettando MYGRAPHICS_TRANSPARENT.
 * Se bkColor != MYGRAPHICS_TRANSPARENT e color != MYGRAPHICS_TRANSPARENT, usa PutChar.
 * Se bkColor == MYGRAPHICS_TRANSPARENT, disegna solo i bit '1' del glifo. */
static void ui_draw_char_raw(uint16_t x, uint16_t y, char ch,
                             uint16_t color, uint16_t bkColor)
{
    uint8_t buffer[UI_CHAR_H];
    uint16_t row, col;

    if (x >= MAX_X || y >= MAX_Y)
    {
        return;
    }

    if (color == MYGRAPHICS_TRANSPARENT && bkColor == MYGRAPHICS_TRANSPARENT)
    {
        return;
    }

    if (bkColor != MYGRAPHICS_TRANSPARENT && color != MYGRAPHICS_TRANSPARENT)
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
                if (color != MYGRAPHICS_TRANSPARENT)
                {
                    LCD_SetPoint(px, py, color);
                }
            }
            else
            {
                if (bkColor != MYGRAPHICS_TRANSPARENT)
                {
                    LCD_SetPoint(px, py, bkColor);
                }
            }
        }
    }
}

void MyGRAPHICS_draw_text_wrap(uint16_t x, uint16_t y, const char *str,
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
void MyGRAPHICS_draw_text_bound(uint16_t box_x, uint16_t box_y, uint16_t box_w, uint16_t box_h,
                  const char *str, uint16_t color, uint16_t bkColor,
                  MYGRAPHICS_char_clip_mode_t clip_mode)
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
        /* Se non c'� nemmeno 1 px verticale visibile nel box, esce */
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

void MyGRAPHICS_draw_text_box(uint16_t box_x, uint16_t box_y, uint16_t box_w, uint16_t box_h,
                const char *str, uint16_t color, uint16_t bkColor,
                MYGRAPHICS_align_h_t align_h, MYGRAPHICS_align_v_t align_v)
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

    if (bkColor != MYGRAPHICS_TRANSPARENT && eff_w > 0u && eff_h > 0u)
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
    if (align_h == MYGRAPHICS_ALIGN_H_CENTER)
    {
        start_x = (int32_t)box_x + ((int32_t)eff_w - (int32_t)text_w) / 2;
    }
    else if (align_h == MYGRAPHICS_ALIGN_H_RIGHT)
    {
        start_x = (int32_t)box_x + (int32_t)eff_w - (int32_t)text_w;
    }
    else
    {
        start_x = (int32_t)box_x;
    }

    /* Allineamento verticale all'interno del box */
    if (align_v == MYGRAPHICS_ALIGN_V_MIDDLE)
    {
        start_y = (int32_t)box_y + ((int32_t)eff_h - (int32_t)UI_CHAR_H) / 2;
    }
    else if (align_v == MYGRAPHICS_ALIGN_V_BOTTOM)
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
    MyGRAPHICS_draw_text_bound((uint16_t)start_x, (uint16_t)start_y, avail_w, UI_CHAR_H,
                 str, color, bkColor, UI_CHAR_CLIP_WHOLE);
}

static void UI_DrawRectBorder(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t thickness, uint16_t color)
{
		
#ifdef MYGRAPHICS_TRANSPARENT
		if (color == MYGRAPHICS_TRANSPARENT) return;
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

        /* Lati sinistro e destro (escludendo i 4 angoli gi� tracciati) */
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

    /* Se lo spessore copre almeno met� della larghezza o dell'altezza,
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

void MyGRAPHICS_draw_filled_rectBorder(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                             uint16_t thickness, uint16_t fillColor, uint16_t borderColor)
{
    if (w == 0u || h == 0u)
    {
        return;
    }

#ifdef MYGRAPHICS_TRANSPARENT
    if (fillColor != MYGRAPHICS_TRANSPARENT)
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
#ifdef MYGRAPHICS_TRANSPARENT
        if (borderColor != MYGRAPHICS_TRANSPARENT)
#endif
        {
            UI_DrawRectBorder(x, y, w, h, thickness, borderColor);
        }
    }
}
