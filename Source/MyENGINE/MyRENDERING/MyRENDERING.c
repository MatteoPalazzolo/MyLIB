#include "MyRENDERING.h"
#include <stddef.h>
#include <string.h>

static MyRENDERING_draw_grid_t grid = {};
static MyRENDERING_sprite_buffer_t sprite_buffer = {};
static bool sprite_active[MYRENDERING_MAX_SPRITES] = {};

/* --------------------------------------------------------------------------
 * Helper interni
 * -------------------------------------------------------------------------- */

static uint32_t get_sprite_width(const UI_Sprite *sprite)
{
    if (!sprite || !sprite->buffer_ptr) {
        return 0;
    }
    return (uint32_t)sprite->w;
}

static uint32_t get_sprite_height(const UI_Sprite *sprite)
{
    if (!sprite || !sprite->buffer_ptr) {
        return 0;
    }
    return (uint32_t)sprite->h;
}

static MyLIB_err_t validate_handle(MyRENDERING_sprite_handle_t handle, size_t *out_idx)
{
    if (!handle) {
        return MYLIB_ERR_NULL_PTR;
    }

    ptrdiff_t idx = handle - sprite_buffer;
    if (idx < 0 || idx >= MYRENDERING_MAX_SPRITES) {
        return MYLIB_ERR_INVALID_ARG;
    }

    if (!sprite_active[idx]) {
        return MYLIB_ERR_NOT_FOUND;
    }

    if (out_idx) {
        *out_idx = (size_t)idx;
    }
    return MYLIB_OK;
}

static void mark_rect_dirty(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    if (w == 0 || h == 0) {
        return;
    }

    uint32_t x0 = x / MYRENDERING_GRID_CELL_SIZE_X;
    uint32_t y0 = y / MYRENDERING_GRID_CELL_SIZE_Y;

    uint32_t x1 = (x + w - 1u) / MYRENDERING_GRID_CELL_SIZE_X;
    uint32_t y1 = (y + h - 1u) / MYRENDERING_GRID_CELL_SIZE_Y;

    if (x0 >= MYRENDERING_GRID_CELL_NUM_X || y0 >= MYRENDERING_GRID_CELL_NUM_Y) {
        return;
    }

    if (x1 >= MYRENDERING_GRID_CELL_NUM_X) {
        x1 = MYRENDERING_GRID_CELL_NUM_X - 1u;
    }
    if (y1 >= MYRENDERING_GRID_CELL_NUM_Y) {
        y1 = MYRENDERING_GRID_CELL_NUM_Y - 1u;
    }

    for (uint32_t cx = x0; cx <= x1; ++cx) {
        for (uint32_t cy = y0; cy <= y1; ++cy) {
            grid[cx][cy] = true;
        }
    }
}

static void mark_sprite_dirty(const MyRENDERING_sprite_t *sprite, bool include_previous)
{
    uint32_t w = get_sprite_width(sprite->sprite_data);
    uint32_t h = get_sprite_height(sprite->sprite_data);

    mark_rect_dirty(sprite->current_position.x, sprite->current_position.y, w, h);

    if (include_previous) {
        mark_rect_dirty(sprite->previous_position.x, sprite->previous_position.y, w, h);
    }
}

static bool sprite_intersects_cell(const MyRENDERING_sprite_t *sprite,
                                   uint32_t cell_x,
                                   uint32_t cell_y,
                                   uint32_t *out_screen_x,
                                   uint32_t *out_screen_y,
                                   uint32_t *out_local_x,
                                   uint32_t *out_local_y,
                                   uint32_t *out_w,
                                   uint32_t *out_h)
{
    uint32_t sw = get_sprite_width(sprite->sprite_data);
    uint32_t sh = get_sprite_height(sprite->sprite_data);
    if (sw == 0 || sh == 0) {
        return false;
    }

    uint32_t s_left = sprite->current_position.x;
    uint32_t s_top = sprite->current_position.y;
    uint32_t s_right = s_left + sw;
    uint32_t s_bottom = s_top + sh;

    uint32_t c_left = cell_x * MYRENDERING_GRID_CELL_SIZE_X;
    uint32_t c_top = cell_y * MYRENDERING_GRID_CELL_SIZE_Y;
    uint32_t c_right = c_left + MYRENDERING_GRID_CELL_SIZE_X;
    uint32_t c_bottom = c_top + MYRENDERING_GRID_CELL_SIZE_Y;

    uint32_t i_left = (s_left > c_left) ? s_left : c_left;
    uint32_t i_top = (s_top > c_top) ? s_top : c_top;
    uint32_t i_right = (s_right < c_right) ? s_right : c_right;
    uint32_t i_bottom = (s_bottom < c_bottom) ? s_bottom : c_bottom;

    if (i_left >= i_right || i_top >= i_bottom) {
        return false;
    }

    *out_screen_x = i_left;
    *out_screen_y = i_top;
    *out_local_x = i_left - s_left;
    *out_local_y = i_top - s_top;
    *out_w = i_right - i_left;
    *out_h = i_bottom - i_top;
    return true;
}

static size_t collect_sorted_sprites(MyRENDERING_sprite_t *out_list[MYRENDERING_MAX_SPRITES])
{
    size_t count = 0;

    for (size_t i = 0; i < MYRENDERING_MAX_SPRITES; ++i) {
        if (!sprite_active[i]) {
            continue;
        }

        MyRENDERING_sprite_t *current = &sprite_buffer[i];
        size_t pos = count;

        /* Insertion sort stabile per z_index crescente */
        while (pos > 0 && out_list[pos - 1u]->z_index > current->z_index) {
            out_list[pos] = out_list[pos - 1u];
            --pos;
        }

        out_list[pos] = current;
        ++count;
    }

    return count;
}

/* --------------------------------------------------------------------------
 * API pubblica
 * -------------------------------------------------------------------------- */

MyRENDERING_sprite_handle_t MyRENDERING_add_sprite(const UI_Sprite *sprite,
                                                     uint32_t x,
                                                     uint32_t y,
                                                     uint16_t z_index)
{
    if (!sprite || !sprite->buffer_ptr) {
        return NULL;
    }

    for (size_t i = 0; i < MYRENDERING_MAX_SPRITES; ++i) {
        if (!sprite_active[i]) {
            MyRENDERING_sprite_t *entry = &sprite_buffer[i];
            entry->sprite_data = sprite;
            entry->previous_position.x = x;
            entry->previous_position.y = y;
            entry->current_position.x = x;
            entry->current_position.y = y;
            entry->z_index = z_index;

            sprite_active[i] = true;
            mark_sprite_dirty(entry, false);
            return entry;
        }
    }

    return NULL;
}

MyLIB_err_t MyRENDERING_remove_sprite(MyRENDERING_sprite_handle_t handle)
{
    size_t idx = 0;
    MyLIB_err_t err = validate_handle(handle, &idx);
    if (err != MYLIB_OK) {
        return err;
    }

    mark_sprite_dirty(handle, true);

    sprite_active[idx] = false;
    memset(handle, 0, sizeof(*handle));

    return MYLIB_OK;
}

MyLIB_err_t MyRENDERING_move_sprite(MyRENDERING_sprite_handle_t handle, uint32_t x, uint32_t y)
{
    MyLIB_err_t err = validate_handle(handle, NULL);
    if (err != MYLIB_OK) {
        return err;
    }

    if (handle->current_position.x == x && handle->current_position.y == y) {
        return MYLIB_OK;
    }

    handle->previous_position = handle->current_position;
    handle->current_position.x = x;
    handle->current_position.y = y;

    mark_sprite_dirty(handle, true);
    return MYLIB_OK;
}

MyLIB_err_t MyRENDERING_set_z_index(MyRENDERING_sprite_handle_t handle, uint16_t z_index)
{
    MyLIB_err_t err = validate_handle(handle, NULL);
    if (err != MYLIB_OK) {
        return err;
    }

    if (handle->z_index == z_index) {
        return MYLIB_OK;
    }

    handle->z_index = z_index;
    mark_sprite_dirty(handle, true);
    return MYLIB_OK;
}

MyLIB_err_t MyRENDERING_draw_grid(void)
{
    MyRENDERING_sprite_t *sorted[MYRENDERING_MAX_SPRITES];
    size_t sprite_count = collect_sorted_sprites(sorted);

    for (uint32_t cx = 0; cx < MYRENDERING_GRID_CELL_NUM_X; ++cx) {
        for (uint32_t cy = 0; cy < MYRENDERING_GRID_CELL_NUM_Y; ++cy) {
            if (!grid[cx][cy]) {
                continue;
            }

            for (size_t i = 0; i < sprite_count; ++i) {
                uint32_t screen_x = 0;
                uint32_t screen_y = 0;
                uint32_t local_x = 0;
                uint32_t local_y = 0;
                uint32_t rect_w = 0;
                uint32_t rect_h = 0;

                if (sprite_intersects_cell(sorted[i],
                                           cx,
                                           cy,
                                           &screen_x,
                                           &screen_y,
                                           &local_x,
                                           &local_y,
                                           &rect_w,
                                           &rect_h)) {
                    UI_draw_sprite(sorted[i]->sprite_data,
                                           screen_x,
                                           screen_y,
                                           local_x,
                                           local_y,
                                           rect_w,
                                           rect_h);
                }
            }

            grid[cx][cy] = false;
        }
    }

    for (size_t i = 0; i < sprite_count; ++i) {
        sorted[i]->previous_position = sorted[i]->current_position;
    }

    return MYLIB_OK;
}