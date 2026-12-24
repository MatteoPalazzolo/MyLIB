#if 0
#include "MyGRAPHICS_test_suite.h"
#include "MyGRAPHICS.h"
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint16_t w;
    uint16_t h;
    const uint16_t *buffer_ptr;
} MyGRAPHICS_test_sprite_t;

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
            MyGRAPHICS_draw_rect(x, y, cell, cell, col);
            parity_x ^= 1u;
        }
        parity_y ^= 1u;
    }
}

/* Sprite 16x16 di prova: cornice rossa, croce verde, angoli/sfondo MYGRAPHICS_TRANSPARENT */
static const uint16_t s_sprite_16x16[16u * 16u] = {
    MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_RED,
    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT,

    MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_YELLOW,
    MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_RED,    MYGRAPHICS_TRANSPARENT,

    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT,
    MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_RED,

    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT,
    MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_RED,

    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_GREEN,
    MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_RED,

    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT,
    MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_RED,

    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT,
    MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_RED,

    MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT,
    /* Nota: usiamo una funzione helper a runtime per popolare la 16x16 senza errori di battitura */
    MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_RED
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
                dst[r * w + c] = MYGRAPHICS_TRANSPARENT;
            }
            /* Bordo esterno rosso */
            else if (r == 0u || r == h - 1u || c == 0u || c == w - 1u)
            {
                dst[r * w + c] = MYGRAPHICS_COLOR_RED;
            }
            /* Diagonale ciano */
            else if (r == c)
            {
                dst[r * w + c] = MYGRAPHICS_COLOR_CYAN;
            }
            /* Croce centrale gialla con buchi trasparenti alternati */
            else if (r == h / 2u || c == w / 2u)
            {
                dst[r * w + c] = ((r + c) & 1u) ? MYGRAPHICS_COLOR_YELLOW : MYGRAPHICS_TRANSPARENT;
            }
            /* Interno blu */
            else
            {
                dst[r * w + c] = MYGRAPHICS_COLOR_BLUE;
            }
        }
    }
}

/* 1. Tutte le 4 permutazioni di MYGRAPHICS_TRANSPARENT su MyGRAPHICS_draw_text_wrap e MyGRAPHICS_draw_text_bound */
static void test_permutations_text(void)
{
    draw_checker_bg(MYGRAPHICS_COLOR_BLACK, MYGRAPHICS_COLOR_CYAN);

    /* P1: color != T, bkColor != T (opaco pieno) */
    MyGRAPHICS_draw_text_wrap(8u, 8u, "P1:FG+BG OPAQUE", MYGRAPHICS_COLOR_WHITE, MYGRAPHICS_COLOR_BLUE);
    MyGRAPHICS_draw_text_bound(8u, 32u, 224u, 20u, "P1B:BOUND OPAQUE", MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_RED, MYGRAPHICS_CHAR_CLIP_WHOLE);

    /* P2: color != T, bkColor == T (solo glifo trasparente sullo sfondo) */
    MyGRAPHICS_draw_text_wrap(8u, 64u, "P2:FG ONLY(BG=T)", MYGRAPHICS_COLOR_WHITE, MYGRAPHICS_TRANSPARENT);
    MyGRAPHICS_draw_text_bound(8u, 88u, 224u, 20u, "P2B:BOUND BG=T", MYGRAPHICS_COLOR_GREEN, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_CHAR_CLIP_WHOLE);

    /* P3: color == T, bkColor != T (sfondo pieno, glifo 'buco' trasparente) */
    MyGRAPHICS_draw_text_wrap(8u, 120u, "P3:BG ONLY(FG=T)", MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_RED);
    MyGRAPHICS_draw_text_bound(8u, 144u, 224u, 20u, "P3B:BOUND FG=T", MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_BLUE, MYGRAPHICS_CHAR_CLIP_WHOLE);

    /* P4: color == T, bkColor == T (nessuna scrittura) */
    MyGRAPHICS_draw_text_wrap(8u, 176u, "P4:BOTH TRANSPARENT", MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT);
    MyGRAPHICS_draw_text_bound(8u, 200u, 224u, 20u, "P4B:BOUND BOTH T", MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_CHAR_CLIP_WHOLE);

    /* Verifica che anche dopo MyGRAPHICS_draw_text_wrap / MyGRAPHICS_draw_text_bound la finestra resti sana */
    MyGRAPHICS_draw_text_wrap(8u, 240u, "POST-TEXT CHECK OK", MYGRAPHICS_COLOR_WHITE, MYGRAPHICS_COLOR_BLACK);
}

/* 2. Tutte le 4 permutazioni di MYGRAPHICS_TRANSPARENT su MyGRAPHICS_draw_filled_rect_border */
static void test_permutations_rect_border(void)
{
    draw_checker_bg(MYGRAPHICS_COLOR_BLACK, MYGRAPHICS_COLOR_WHITE);

    /* P1: fill != T, border != T */
    MyGRAPHICS_draw_filled_rect_border(12u, 12u, 96u, 64u, 3u, MYGRAPHICS_COLOR_GREEN, MYGRAPHICS_COLOR_RED);
    MyGRAPHICS_draw_text_wrap(16u, 36u, "F:G B:R", MYGRAPHICS_COLOR_BLACK, MYGRAPHICS_TRANSPARENT);

    /* P2: fill != T, border == T */
    MyGRAPHICS_draw_filled_rect_border(128u, 12u, 96u, 64u, 3u, MYGRAPHICS_COLOR_BLUE, MYGRAPHICS_TRANSPARENT);
    MyGRAPHICS_draw_text_wrap(132u, 36u, "F:B B:T", MYGRAPHICS_COLOR_WHITE, MYGRAPHICS_TRANSPARENT);

    /* P3: fill == T, border != T */
    MyGRAPHICS_draw_filled_rect_border(12u, 96u, 96u, 64u, 3u, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_YELLOW);
    MyGRAPHICS_draw_text_wrap(16u, 120u, "F:T B:Y", MYGRAPHICS_COLOR_WHITE, MYGRAPHICS_TRANSPARENT);

    /* P4: fill == T, border == T */
    MyGRAPHICS_draw_filled_rect_border(128u, 96u, 96u, 64u, 3u, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_TRANSPARENT);
    MyGRAPHICS_draw_text_wrap(132u, 120u, "F:T B:T", MYGRAPHICS_COLOR_RED, MYGRAPHICS_TRANSPARENT);

    /* Bordo 1px vs bordo spesso vicino al bordo destro/basso (ma dentro 240x320) */
    MyGRAPHICS_draw_filled_rect_border(12u, 180u, 212u, 48u, 1u, MYGRAPHICS_COLOR_CYAN, MYGRAPHICS_COLOR_BLACK);
    MyGRAPHICS_draw_filled_rect_border(12u, 240u, 212u, 64u, 24u, MYGRAPHICS_COLOR_RED, MYGRAPHICS_COLOR_GREEN);
}

static uint16_t buf[16u * 16u];
/* 3. Test Sprite con pixel MYGRAPHICS_TRANSPARENT e sequenze di pixel opachi */
static void test_permutations_sprite(void)
{
    MyGRAPHICS_test_sprite_t spr;

    draw_checker_bg(MYGRAPHICS_COLOR_BLACK, MYGRAPHICS_COLOR_GREEN);
    build_test_sprite(buf, 16u, 16u);

    spr.w = 16u;
    spr.h = 16u;
    spr.buffer_ptr = buf;

    /* Sprite su sfondo a scacchi: verifica trasparenza + stream opaco */
    MyGRAPHICS_draw_sprite(16u, 20u, &spr);
    MyGRAPHICS_draw_sprite(48u, 20u, &spr);
    MyGRAPHICS_draw_sprite(80u, 20u, &spr);

    /* Sprite sovrapposti parzialmente (sovrapposizione di aree trasparenti e opache) */
    MyGRAPHICS_draw_sprite(120u, 20u, &spr);
    MyGRAPHICS_draw_sprite(128u, 28u, &spr);

    /* Sprite vicino al bordo inferiore-destro senza uscire (240 - 20 = 220, 320 - 20 = 300) */
    MyGRAPHICS_draw_sprite(220u, 300u, &spr);

    /* Puntatore NULL o dimensioni 0: non deve crashare n� sporcare */
    MyGRAPHICS_draw_sprite(40u, 100u, NULL);
    {
        MyGRAPHICS_test_sprite_t empty = { 0u, 16u, buf };
        MyGRAPHICS_draw_sprite(40u, 120u, &empty);
    }

    MyGRAPHICS_draw_text_wrap(16u, 160u, "SPRITE TRANS OK", MYGRAPHICS_COLOR_WHITE, MYGRAPHICS_COLOR_BLACK);
}

/* 4. Allineamenti MyGRAPHICS_draw_text_box e modalit� di clipping MyGRAPHICS_char_clip_mode_t */
static void test_alignment_and_clip_modes(void)
{
    MyGRAPHICS_clear_screen(MYGRAPHICS_COLOR_BLACK);

    /* Allineamenti orizzontali e verticali in box da 220x48 */
    MyGRAPHICS_draw_text_box(10u, 8u,  220u, 44u, "LEFT TOP",   MYGRAPHICS_COLOR_WHITE, MYGRAPHICS_COLOR_BLUE,  MYGRAPHICS_ALIGN_H_LEFT,   MYGRAPHICS_ALIGN_V_TOP);
    MyGRAPHICS_draw_text_box(10u, 58u,  220u, 44u, "CENTER MID", MYGRAPHICS_COLOR_BLACK, MYGRAPHICS_COLOR_YELLOW,MYGRAPHICS_ALIGN_H_CENTER, MYGRAPHICS_ALIGN_V_MIDDLE);
    MyGRAPHICS_draw_text_box(10u, 108u, 220u, 44u, "RIGHT BOT",  MYGRAPHICS_COLOR_WHITE, MYGRAPHICS_COLOR_RED,   MYGRAPHICS_ALIGN_H_RIGHT,  MYGRAPHICS_ALIGN_V_BOTTOM);

    /* MYGRAPHICS_CHAR_CLIP_WHOLE: taglia interi glifi 8x16 che non entrano */
    MyGRAPHICS_draw_filled_rect_border(10u, 166u, 100u, 24u, 1u, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_CYAN);
    MyGRAPHICS_draw_text_bound(12u, 170u, 96u, 16u, "ABCDEFGHIJKLMNOP", MYGRAPHICS_COLOR_WHITE, MYGRAPHICS_COLOR_BLACK, MYGRAPHICS_CHAR_CLIP_WHOLE);

    /* MYGRAPHICS_CHAR_CLIP_PIXEL: taglia anche a met� carattere su X e su Y */
    MyGRAPHICS_draw_filled_rect_border(120u, 166u, 100u, 22u, 1u, MYGRAPHICS_TRANSPARENT, MYGRAPHICS_COLOR_GREEN);
    MyGRAPHICS_draw_text_bound(122u, 170u, 96u, 12u, "ABCDEFGHIJKLMNOP", MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_BLACK, MYGRAPHICS_CHAR_CLIP_PIXEL);

    /* Box troppo basso (10 px < 16 px): CLIP_WHOLE non disegna, CLIP_PIXEL disegna 10 righe */
    MyGRAPHICS_draw_text_bound(10u, 210u, 220u, 10u, "WHOLE HIDDEN", MYGRAPHICS_COLOR_RED, MYGRAPHICS_COLOR_WHITE, MYGRAPHICS_CHAR_CLIP_WHOLE);
    MyGRAPHICS_draw_text_bound(10u, 230u, 220u, 10u, "PIXEL 10PX",   MYGRAPHICS_COLOR_GREEN, MYGRAPHICS_COLOR_BLUE, MYGRAPHICS_CHAR_CLIP_PIXEL);
}

/* 5. Casi limite (0x0, 1x1, bordo esatto 239/319) e verifica stato finestra */
static void test_edge_cases_and_stress(void)
{
    MyGRAPHICS_clear_screen(MYGRAPHICS_COLOR_BLACK);

    /* Dimensioni zero e rettangoli 1x1 agli angoli estremi (max x=239, max y=319) */
    MyGRAPHICS_draw_filled_rect_border(0u, 0u, 0u, 10u, 1u, MYGRAPHICS_COLOR_RED, MYGRAPHICS_COLOR_WHITE);
    MyGRAPHICS_draw_filled_rect_border(0u, 0u, 10u, 0u, 1u, MYGRAPHICS_COLOR_RED, MYGRAPHICS_COLOR_WHITE);
    MyGRAPHICS_draw_filled_rect_border(0u, 0u, 10u, 10u, 0u, MYGRAPHICS_COLOR_RED, MYGRAPHICS_COLOR_WHITE);

    /* 4 angoli estremi con blocco 1x1 */
    MyGRAPHICS_draw_filled_rect_border(0u,   0u,   1u, 1u, 1u, MYGRAPHICS_COLOR_RED,    MYGRAPHICS_COLOR_RED);
    MyGRAPHICS_draw_filled_rect_border(239u, 0u,   1u, 1u, 1u, MYGRAPHICS_COLOR_GREEN,  MYGRAPHICS_COLOR_GREEN);
    MyGRAPHICS_draw_filled_rect_border(0u,   319u, 1u, 1u, 1u, MYGRAPHICS_COLOR_BLUE,   MYGRAPHICS_COLOR_BLUE);
    MyGRAPHICS_draw_filled_rect_border(239u, 319u, 1u, 1u, 1u, MYGRAPHICS_COLOR_YELLOW, MYGRAPHICS_COLOR_YELLOW);

    /* Test wrap automatico di MyGRAPHICS_draw_text_wrap su 240x320 */
    MyGRAPHICS_draw_text_wrap(0u, 20u, "0123456789ABCDEF0123456789ABCDEFNEXTLINE", MYGRAPHICS_COLOR_WHITE, MYGRAPHICS_COLOR_BLUE);

    /* Verifica che funzioni legacy (LCD_SetPoint / GUI_PutChar) funzionino su tutto il display */
    MyGRAPHICS_draw_point(120u, 160u, MYGRAPHICS_COLOR_RED);
    MyGRAPHICS_put_char(16u, 280u, 'Z', MYGRAPHICS_COLOR_CYAN, MYGRAPHICS_COLOR_BLACK);
}

void MyGRAPHICS_run_test_suite(void)
{
    test_permutations_text();
    test_permutations_rect_border();
    test_permutations_sprite();
    test_alignment_and_clip_modes();
    test_edge_cases_and_stress();
}
#endif