#if 0
#include "MyGRAPHICS_test_suite.h"
#include "MyGRAPHICS.h"
#include <stdint.h>
#include <stddef.h>

/* Sfondo a scacchi (20x20 px) su 240x320 per verificare subito la trasparenza */
static void draw_checker_bg(uint16_t c1, uint16_t c2)
{
    const uint16_t cell = 20u;
    uint16_t x, y;
    uint8_t parity_y = 0u;

    for (y = 0u; y < MAX_Y; y += cell)
    {
        uint8_t parity_x = parity_y;
        for (x = 0u; x < MAX_X; x += cell)
        {
            uint16_t col = (parity_x == 0u) ? c1 : c2;
            UI_DrawRect(x, y, cell, cell, col);
            parity_x ^= 1u;
        }
        parity_y ^= 1u;
    }
}

/* Sprite 16x16 di prova: cornice rossa, croce verde, angoli/sfondo UI_TRANSPARENT */
static const uint16_t s_sprite_16x16[16u * 16u] = {
    UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_RED,    UI_COLOR_RED,    UI_COLOR_RED,    UI_COLOR_RED,    UI_COLOR_RED,    UI_COLOR_RED,
    UI_COLOR_RED,    UI_COLOR_RED,    UI_COLOR_RED,    UI_COLOR_RED,    UI_COLOR_RED,    UI_COLOR_RED,    UI_TRANSPARENT, UI_TRANSPARENT,

    UI_TRANSPARENT, UI_COLOR_RED,    UI_COLOR_YELLOW, UI_COLOR_YELLOW, UI_COLOR_YELLOW, UI_COLOR_YELLOW, UI_COLOR_YELLOW, UI_COLOR_YELLOW,
    UI_COLOR_YELLOW, UI_COLOR_YELLOW, UI_COLOR_YELLOW, UI_COLOR_YELLOW, UI_COLOR_YELLOW, UI_COLOR_YELLOW, UI_COLOR_RED,    UI_TRANSPARENT,

    UI_COLOR_RED,    UI_COLOR_YELLOW, UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_GREEN,  UI_TRANSPARENT, UI_TRANSPARENT, UI_TRANSPARENT,
    UI_TRANSPARENT, UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_GREEN,  UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_YELLOW, UI_COLOR_RED,

    UI_COLOR_RED,    UI_COLOR_YELLOW, UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_GREEN,  UI_TRANSPARENT, UI_TRANSPARENT, UI_TRANSPARENT,
    UI_TRANSPARENT, UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_GREEN,  UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_YELLOW, UI_COLOR_RED,

    UI_COLOR_RED,    UI_COLOR_YELLOW, UI_COLOR_GREEN,  UI_COLOR_GREEN,  UI_COLOR_GREEN,  UI_COLOR_GREEN,  UI_COLOR_GREEN,  UI_COLOR_GREEN,
    UI_COLOR_GREEN,  UI_COLOR_GREEN,  UI_COLOR_GREEN,  UI_COLOR_GREEN,  UI_COLOR_GREEN,  UI_COLOR_GREEN,  UI_COLOR_YELLOW, UI_COLOR_RED,

    UI_COLOR_RED,    UI_COLOR_YELLOW, UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_GREEN,  UI_TRANSPARENT, UI_TRANSPARENT, UI_TRANSPARENT,
    UI_TRANSPARENT, UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_GREEN,  UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_YELLOW, UI_COLOR_RED,

    UI_COLOR_RED,    UI_COLOR_YELLOW, UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_GREEN,  UI_TRANSPARENT, UI_TRANSPARENT, UI_TRANSPARENT,
    UI_TRANSPARENT, UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_GREEN,  UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_YELLOW, UI_COLOR_RED,

    UI_COLOR_RED,    UI_COLOR_YELLOW, UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_GREEN,  UI_TRANSPARENT, UI_TRANSPARENT,
    /* Nota: usiamo una funzione helper a runtime per popolare la 16x16 senza errori di battitura */
    UI_TRANSPARENT, UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_GREEN,  UI_TRANSPARENT, UI_TRANSPARENT, UI_COLOR_YELLOW, UI_COLOR_RED
};

/* Helper per costruire uno sprite 16x16 pulito e deterministico in RAM */
static void build_test_sprite(uint16_t *dst, uint16_t w, uint16_t h)
{
    uint16_t r, c;
    for (r = 0u; r < h; r++)
    {
        for (c = 0u; c < w; c++)
        {
            /* Angoli esterni trasparenti */
            if ((r < 2u && c < 2u) ||
                (r < 2u && c >= w - 2u) ||
                (r >= h - 2u && c < 2u) ||
                (r >= h - 2u && c >= w - 2u))
            {
                dst[r * w + c] = UI_TRANSPARENT;
            }
            /* Bordo esterno rosso */
            else if (r == 0u || r == h - 1u || c == 0u || c == w - 1u)
            {
                dst[r * w + c] = UI_COLOR_RED;
            }
            /* Diagonale ciano */
            else if (r == c)
            {
                dst[r * w + c] = UI_COLOR_CYAN;
            }
            /* Croce centrale gialla con buchi trasparenti alternati */
            else if (r == h / 2u || c == w / 2u)
            {
                dst[r * w + c] = ((r + c) & 1u) ? UI_COLOR_YELLOW : UI_TRANSPARENT;
            }
            /* Interno blu */
            else
            {
                dst[r * w + c] = UI_COLOR_BLUE;
            }
        }
    }
}

/* 1. Tutte le 4 permutazioni di UI_TRANSPARENT su UI_TextWrap e UI_TextBound */
void UI_Test_Permutations_Text(void)
{
    draw_checker_bg(UI_COLOR_BLACK, UI_COLOR_CYAN);

    /* P1: color != T, bkColor != T (opaco pieno) */
    UI_TextWrap(8u, 8u, "P1:FG+BG OPAQUE", UI_COLOR_WHITE, UI_COLOR_BLUE);
    UI_TextBound(8u, 32u, 224u, 20u, "P1B:BOUND OPAQUE", UI_COLOR_YELLOW, UI_COLOR_RED, UI_CHAR_CLIP_WHOLE);

    /* P2: color != T, bkColor == T (solo glifo trasparente sullo sfondo) */
    UI_TextWrap(8u, 64u, "P2:FG ONLY(BG=T)", UI_COLOR_WHITE, UI_TRANSPARENT);
    UI_TextBound(8u, 88u, 224u, 20u, "P2B:BOUND BG=T", UI_COLOR_GREEN, UI_TRANSPARENT, UI_CHAR_CLIP_WHOLE);

    /* P3: color == T, bkColor != T (sfondo pieno, glifo 'buco' trasparente) */
    UI_TextWrap(8u, 120u, "P3:BG ONLY(FG=T)", UI_TRANSPARENT, UI_COLOR_RED);
    UI_TextBound(8u, 144u, 224u, 20u, "P3B:BOUND FG=T", UI_TRANSPARENT, UI_COLOR_BLUE, UI_CHAR_CLIP_WHOLE);

    /* P4: color == T, bkColor == T (nessuna scrittura) */
    UI_TextWrap(8u, 176u, "P4:BOTH TRANSPARENT", UI_TRANSPARENT, UI_TRANSPARENT);
    UI_TextBound(8u, 200u, 224u, 20u, "P4B:BOUND BOTH T", UI_TRANSPARENT, UI_TRANSPARENT, UI_CHAR_CLIP_WHOLE);

    /* Verifica che anche dopo UI_TextWrap / UI_TextBound la finestra resti sana */
    UI_TextWrap(8u, 240u, "POST-TEXT CHECK OK", UI_COLOR_WHITE, UI_COLOR_BLACK);
}

/* 2. Tutte le 4 permutazioni di UI_TRANSPARENT su UI_DrawFilledRectBorder */
void UI_Test_Permutations_RectBorder(void)
{
    draw_checker_bg(UI_COLOR_BLACK, UI_COLOR_WHITE);

    /* P1: fill != T, border != T */
    UI_DrawFilledRectBorder(12u, 12u, 96u, 64u, 3u, UI_COLOR_GREEN, UI_COLOR_RED);
    UI_TextWrap(16u, 36u, "F:G B:R", UI_COLOR_BLACK, UI_TRANSPARENT);

    /* P2: fill != T, border == T */
    UI_DrawFilledRectBorder(128u, 12u, 96u, 64u, 3u, UI_COLOR_BLUE, UI_TRANSPARENT);
    UI_TextWrap(132u, 36u, "F:B B:T", UI_COLOR_WHITE, UI_TRANSPARENT);

    /* P3: fill == T, border != T */
    UI_DrawFilledRectBorder(12u, 96u, 96u, 64u, 3u, UI_TRANSPARENT, UI_COLOR_YELLOW);
    UI_TextWrap(16u, 120u, "F:T B:Y", UI_COLOR_WHITE, UI_TRANSPARENT);

    /* P4: fill == T, border == T */
    UI_DrawFilledRectBorder(128u, 96u, 96u, 64u, 3u, UI_TRANSPARENT, UI_TRANSPARENT);
    UI_TextWrap(132u, 120u, "F:T B:T", UI_COLOR_RED, UI_TRANSPARENT);

    /* Bordo 1px vs bordo spesso vicino al bordo destro/basso (ma dentro 240x320) */
    UI_DrawFilledRectBorder(12u, 180u, 212u, 48u, 1u, UI_COLOR_CYAN, UI_COLOR_BLACK);
    UI_DrawFilledRectBorder(12u, 240u, 212u, 64u, 24u, UI_COLOR_RED, UI_COLOR_GREEN);
}

static uint16_t buf[16u * 16u];
/* 3. Test Sprite con pixel UI_TRANSPARENT e sequenze di pixel opachi */
void UI_Test_Permutations_Sprite(void)
{
    UI_Sprite spr;

    draw_checker_bg(UI_COLOR_BLACK, UI_COLOR_GREEN);
    build_test_sprite(buf, 16u, 16u);

    spr.w = 16u;
    spr.h = 16u;
    spr.buffer_ptr = buf;

    /* Sprite su sfondo a scacchi: verifica trasparenza + stream opaco */
    UI_DrawSprite(16u, 20u, &spr);
    UI_DrawSprite(48u, 20u, &spr);
    UI_DrawSprite(80u, 20u, &spr);

    /* Sprite sovrapposti parzialmente (sovrapposizione di aree trasparenti e opache) */
    UI_DrawSprite(120u, 20u, &spr);
    UI_DrawSprite(128u, 28u, &spr);

    /* Sprite vicino al bordo inferiore-destro senza uscire (240 - 20 = 220, 320 - 20 = 300) */
    UI_DrawSprite(220u, 300u, &spr);

    /* Puntatore NULL o dimensioni 0: non deve crashare né sporcare */
    UI_DrawSprite(40u, 100u, NULL);
    {
        UI_Sprite empty = { 0u, 16u, buf };
        UI_DrawSprite(40u, 120u, &empty);
    }

    UI_TextWrap(16u, 160u, "SPRITE TRANS OK", UI_COLOR_WHITE, UI_COLOR_BLACK);
}

/* 4. Allineamenti UI_TextBox e modalità di clipping UI_CharClipMode */
void UI_Test_Alignment_And_ClipModes(void)
{
    UI_Clear(UI_COLOR_BLACK);

    /* Allineamenti orizzontali e verticali in box da 220x48 */
    UI_TextBox(10u, 8u,  220u, 44u, "LEFT TOP",   UI_COLOR_WHITE, UI_COLOR_BLUE,  UI_ALIGN_LEFT,   UI_VALIGN_TOP);
    UI_TextBox(10u, 58u,  220u, 44u, "CENTER MID", UI_COLOR_BLACK, UI_COLOR_YELLOW,UI_ALIGN_CENTER, UI_VALIGN_MIDDLE);
    UI_TextBox(10u, 108u, 220u, 44u, "RIGHT BOT",  UI_COLOR_WHITE, UI_COLOR_RED,   UI_ALIGN_RIGHT,  UI_VALIGN_BOTTOM);

    /* UI_CHAR_CLIP_WHOLE: taglia interi glifi 8x16 che non entrano */
    UI_DrawFilledRectBorder(10u, 166u, 100u, 24u, 1u, UI_TRANSPARENT, UI_COLOR_CYAN);
    UI_TextBound(12u, 170u, 96u, 16u, "ABCDEFGHIJKLMNOP", UI_COLOR_WHITE, UI_COLOR_BLACK, UI_CHAR_CLIP_WHOLE);

    /* UI_CHAR_CLIP_PIXEL: taglia anche a metà carattere su X e su Y */
    UI_DrawFilledRectBorder(120u, 166u, 100u, 22u, 1u, UI_TRANSPARENT, UI_COLOR_GREEN);
    UI_TextBound(122u, 170u, 96u, 12u, "ABCDEFGHIJKLMNOP", UI_COLOR_YELLOW, UI_COLOR_BLACK, UI_CHAR_CLIP_PIXEL);

    /* Box troppo basso (10 px < 16 px): CLIP_WHOLE non disegna, CLIP_PIXEL disegna 10 righe */
    UI_TextBound(10u, 210u, 220u, 10u, "WHOLE HIDDEN", UI_COLOR_RED, UI_COLOR_WHITE, UI_CHAR_CLIP_WHOLE);
    UI_TextBound(10u, 230u, 220u, 10u, "PIXEL 10PX",   UI_COLOR_GREEN, UI_COLOR_BLUE, UI_CHAR_CLIP_PIXEL);
}

/* 5. Casi limite (0x0, 1x1, bordo esatto 239/319) e verifica stato finestra */
void UI_Test_EdgeCases_And_Stress(void)
{
    UI_Clear(UI_COLOR_BLACK);

    /* Dimensioni zero e rettangoli 1x1 agli angoli estremi (max x=239, max y=319) */
    UI_DrawFilledRectBorder(0u, 0u, 0u, 10u, 1u, UI_COLOR_RED, UI_COLOR_WHITE);
    UI_DrawFilledRectBorder(0u, 0u, 10u, 0u, 1u, UI_COLOR_RED, UI_COLOR_WHITE);
    UI_DrawFilledRectBorder(0u, 0u, 10u, 10u, 0u, UI_COLOR_RED, UI_COLOR_WHITE);

    /* 4 angoli estremi con blocco 1x1 */
    UI_DrawFilledRectBorder(0u,   0u,   1u, 1u, 1u, UI_COLOR_RED,    UI_COLOR_RED);
    UI_DrawFilledRectBorder(239u, 0u,   1u, 1u, 1u, UI_COLOR_GREEN,  UI_COLOR_GREEN);
    UI_DrawFilledRectBorder(0u,   319u, 1u, 1u, 1u, UI_COLOR_BLUE,   UI_COLOR_BLUE);
    UI_DrawFilledRectBorder(239u, 319u, 1u, 1u, 1u, UI_COLOR_YELLOW, UI_COLOR_YELLOW);

    /* Test wrap automatico di UI_TextWrap su 240x320 */
    UI_TextWrap(0u, 20u, "0123456789ABCDEF0123456789ABCDEFNEXTLINE", UI_COLOR_WHITE, UI_COLOR_BLUE);

    /* Verifica che funzioni legacy (LCD_SetPoint / GUI_PutChar) funzionino su tutto il display */
    UI_DrawPoint(120u, 160u, UI_COLOR_RED);
    UI_PutChar(16u, 280u, 'Z', UI_COLOR_CYAN, UI_COLOR_BLACK);
}

void UI_RunTestSuite(void)
{
    UI_Test_Permutations_Text();
    UI_Test_Permutations_RectBorder();
    UI_Test_Permutations_Sprite();
    UI_Test_Alignment_And_ClipModes();
    UI_Test_EdgeCases_And_Stress();
}
#endif