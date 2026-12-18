#include "MyRENDERING_test_suite.h"
#include "MyRENDERING.h"
#include "MyGRAPHICS.h"
#include <stdbool.h>
#include <stddef.h>

static uint32_t g_assertions_failed = 0u;

#define TEST_ASSERT(cond)                                                     \
    do {                                                                      \
        if (!(cond)) {                                                        \
            ++g_assertions_failed;                                            \
        }                                                                     \
    } while (0)

#define TEST_ASSERT_EQ_INT(expected, actual)                                  \
    do {                                                                      \
        if ((int)(expected) != (int)(actual)) {                               \
            ++g_assertions_failed;                                            \
        }                                                                     \
    } while (0)

/* --------------------------------------------------------------------------
 * Sprite costanti in ROM/flash (zero printf, zero heap)
 * -------------------------------------------------------------------------- */

#define DEMO_BG_W     ((uint16_t)MAX_X)
#define DEMO_BG_H     ((uint16_t)MAX_Y)
#define DEMO_MOVER_W  32u
#define DEMO_MOVER_H  32u
#define DEMO_CENTER_W 48u
#define DEMO_CENTER_H 48u

static const uint16_t g_bg_buffer[(uint32_t)MAX_X * (uint32_t)MAX_Y] = {
    [0 ... ((uint32_t)MAX_X * (uint32_t)MAX_Y - 1u)] = UI_COLOR_BLACK
};

static const uint16_t g_mover_buffer[DEMO_MOVER_W * DEMO_MOVER_H] = {
    [0 ... (DEMO_MOVER_W * DEMO_MOVER_H - 1u)] = UI_COLOR_WHITE
};

static const uint16_t g_center_buffer[DEMO_CENTER_W * DEMO_CENTER_H] = {
    [0 ... (DEMO_CENTER_W * DEMO_CENTER_H - 1u)] = UI_COLOR_RED
};

static void frame_delay(void)
{
    volatile uint32_t d;
    for (d = 0u; d < 250000u; ++d) {
        __asm__ volatile ("nop");
    }
}

static void draw_status_bar(uint32_t failures)
{
    uint16_t color = (failures == 0u) ? UI_COLOR_GREEN : UI_COLOR_RED;
    UI_DrawRect(0u, 0u, MAX_X, 8u, color);
}

uint32_t MyRENDERING_run_test_suite(void)
{
    static const UI_Sprite bg_sprite     = { DEMO_BG_W, DEMO_BG_H, g_bg_buffer };
    static const UI_Sprite mover_sprite  = { DEMO_MOVER_W, DEMO_MOVER_H, g_mover_buffer };
    static const UI_Sprite center_sprite = { DEMO_CENTER_W, DEMO_CENTER_H, g_center_buffer };

    MyRENDERING_sprite_t bogus_outside = {0};
    static const UI_Sprite invalid_sprite = { DEMO_MOVER_W, DEMO_MOVER_H, NULL };

    g_assertions_failed = 0u;

    UI_Clear(UI_COLOR_BLACK);

    /* Controlli API e codici di errore */
    TEST_ASSERT(MyRENDERING_add_sprite(NULL, 0u, 0u, 0u) == NULL);
    TEST_ASSERT(MyRENDERING_add_sprite(&invalid_sprite, 0u, 0u, 0u) == NULL);
    TEST_ASSERT_EQ_INT(MYLIB_ERR_NULL_PTR, MyRENDERING_remove_sprite(NULL));
    TEST_ASSERT_EQ_INT(MYLIB_ERR_INVALID_ARG, MyRENDERING_move_sprite(&bogus_outside, 0u, 0u));

    /* Coordinate iniziali e finali per il movimento diagonale */
    const uint32_t start_x = 0u;
    const uint32_t start_y = 0u;
    const uint32_t end_x   = ((uint32_t)MAX_X > DEMO_MOVER_W) ? ((uint32_t)MAX_X - DEMO_MOVER_W) : 0u;
    const uint32_t end_y   = ((uint32_t)MAX_Y > DEMO_MOVER_H) ? ((uint32_t)MAX_Y - DEMO_MOVER_H) : 0u;

    /* Sprite centrale fissa in cima (z_index piu alto della sprite in movimento) */
    const uint32_t center_x = ((uint32_t)MAX_X > DEMO_CENTER_W) ? (((uint32_t)MAX_X - DEMO_CENTER_W) / 2u) : 0u;
    const uint32_t center_y = ((uint32_t)MAX_Y > DEMO_CENTER_H) ? (((uint32_t)MAX_Y - DEMO_CENTER_H) / 2u) : 0u;

    /* Layer: sfondo nero pieno schermo (z=0), sprite bianca mobile (z=1), sprite centrale sopra (z=2) */
    MyRENDERING_sprite_handle_t h_bg     = MyRENDERING_add_sprite(&bg_sprite, 0u, 0u, 0u);
    MyRENDERING_sprite_handle_t h_mover  = MyRENDERING_add_sprite(&mover_sprite, start_x, start_y, 1u);
    MyRENDERING_sprite_handle_t h_center = MyRENDERING_add_sprite(&center_sprite, center_x, center_y, 2u);

    TEST_ASSERT(h_bg != NULL);
    TEST_ASSERT(h_mover != NULL);
    TEST_ASSERT(h_center != NULL);

    TEST_ASSERT_EQ_INT(MYLIB_OK, MyRENDERING_draw_grid());
    draw_status_bar(g_assertions_failed);
    frame_delay();

    /* Movimento dall'angolo in alto a sinistra verso l'angolo in basso a destra */
    const uint32_t steps = 16u;
    for (uint32_t step = 1u; step <= steps; ++step) {
        uint32_t x = start_x + ((end_x - start_x) * step) / steps;
        uint32_t y = start_y + ((end_y - start_y) * step) / steps;

        TEST_ASSERT_EQ_INT(MYLIB_OK, MyRENDERING_move_sprite(h_mover, x, y));
        TEST_ASSERT_EQ_INT(MYLIB_OK, MyRENDERING_draw_grid());
        draw_status_bar(g_assertions_failed);
        frame_delay();
    }

    /* Rimozione e verifica NOT_FOUND su doppia rimozione */
    TEST_ASSERT_EQ_INT(MYLIB_OK, MyRENDERING_remove_sprite(h_mover));
    TEST_ASSERT_EQ_INT(MYLIB_ERR_NOT_FOUND, MyRENDERING_remove_sprite(h_mover));
    TEST_ASSERT_EQ_INT(MYLIB_OK, MyRENDERING_remove_sprite(h_center));
    TEST_ASSERT_EQ_INT(MYLIB_OK, MyRENDERING_remove_sprite(h_bg));

    TEST_ASSERT_EQ_INT(MYLIB_OK, MyRENDERING_draw_grid());
    draw_status_bar(g_assertions_failed);

    return g_assertions_failed;
}
