#include <stdbool.h>
#include <stdint.h>
#include "MyCOLLIDER.h"


bool MyCOLLIDER_is_colliding_mask_phase(const MyCOLLIDER_collider_t *a, const MyCOLLIDER_collider_t *b) {
    /* Entrambi i collider devono accettare il layer dell'altro */
    return ((a->layer & b->mask) != 0) && ((b->layer & a->mask) != 0);
}

bool MyCOLLIDER_is_colliding_aabb_phase(const MyCOLLIDER_collider_t *a, const MyCOLLIDER_collider_t *b) {
    return MyCOLLIDER_is_colliding_rect_rect(a->aabb, b->aabb);
}

bool MyCOLLIDER_is_colliding_narrow_phase(const MyCOLLIDER_shape_t *a, const MyCOLLIDER_shape_t *b) {
    /* Forza a->type <= b->type per sfruttare la simmetria */
    if (a->type > b->type) {
        const MyCOLLIDER_shape_t *tmp = a;
        a = b;
        b = tmp;
    }

    switch (a->type) {
        case MYCOLLIDER_SHAPE_RECT:
            switch (b->type) {
                case MYCOLLIDER_SHAPE_RECT:
                    return MyCOLLIDER_is_colliding_rect_rect(a->data.rect, b->data.rect);
                case MYCOLLIDER_SHAPE_POINT:
                    return MyCOLLIDER_is_colliding_rect_point(a->data.rect, b->data.point);
                case MYCOLLIDER_SHAPE_CIRCLE:
                    return MyCOLLIDER_is_colliding_rect_circle(a->data.rect, b->data.circle);
                case MYCOLLIDER_SHAPE_DIAMOND:
                    return MyCOLLIDER_is_colliding_rect_diamond(a->data.rect, b->data.diamond);
            }
            break;

        case MYCOLLIDER_SHAPE_POINT:
            switch (b->type) {
                case MYCOLLIDER_SHAPE_POINT:
                    return MyCOLLIDER_is_colliding_point_point(a->data.point, b->data.point);
                case MYCOLLIDER_SHAPE_CIRCLE:
                    return MyCOLLIDER_is_colliding_point_circle(a->data.point, b->data.circle);
                case MYCOLLIDER_SHAPE_DIAMOND:
                    return MyCOLLIDER_is_colliding_point_diamond(a->data.point, b->data.diamond);
				default: 
					return false;
            }
            break;

        case MYCOLLIDER_SHAPE_CIRCLE:
            switch (b->type) {
                case MYCOLLIDER_SHAPE_CIRCLE:
                    return MyCOLLIDER_is_colliding_circle_circle(a->data.circle, b->data.circle);
                case MYCOLLIDER_SHAPE_DIAMOND:
                    return MyCOLLIDER_is_colliding_circle_diamond(a->data.circle, b->data.diamond);
				default: 
					return false;
            }
            break;

        case MYCOLLIDER_SHAPE_DIAMOND:
            return MyCOLLIDER_is_colliding_diamond_diamond(a->data.diamond, b->data.diamond);
    }

    return false;

}

bool MyCOLLIDER_check_colliders(const MyCOLLIDER_collider_t *a, const MyCOLLIDER_collider_t *b) {
    /* 1. Filtro layer/mask (costo: due AND bit a bit) */
    if (!MyCOLLIDER_is_colliding_mask_phase(a, b)) {
        return false;
    }

    /* 2. Broad-phase su AABB */
    if (!MyCOLLIDER_is_colliding_aabb_phase(a, b)) {
        return false;
    }

    /* 3. Fast-path: se entrambi sono rettangoli, l'AABB coincide gi� con la shape */
    if (a->shape.type == MYCOLLIDER_SHAPE_RECT && b->shape.type == MYCOLLIDER_SHAPE_RECT) {
        return true;
    }

    /* 4. Narrow-phase esatta */
    return MyCOLLIDER_is_colliding_narrow_phase(&a->shape, &b->shape);
}

/* Helper interno per calcolare l'AABB da centro + raggio evitando underflow su uint16_t */
static MyCOLLIDER_rect_t aabb_from_center_radius(vec2_uint16_t center, uint16_t radius) {
    uint16_t min_x = (center.x > radius) ? (center.x - radius) : 0;
    uint16_t min_y = (center.y > radius) ? (center.y - radius) : 0;

    return (MyCOLLIDER_rect_t){
        .pos  = { .x = min_x, .y = min_y },
        .size = {
            .x = (uint16_t)((center.x + radius) - min_x),
            .y = (uint16_t)((center.y + radius) - min_y)
        }
    };
}

/* factories */
MyCOLLIDER_collider_t MyCOLLIDER_make_rect(vec2_uint16_t pos, vec2_uint16_t size, uint16_t layer, uint16_t mask) {
    MyCOLLIDER_rect_t rect = { .pos = pos, .size = size };
    return (MyCOLLIDER_collider_t){
        .shape = {
            .type = MYCOLLIDER_SHAPE_RECT,
            .data.rect = rect
        },
        .aabb  = rect,
        .layer = layer,
        .mask  = mask
    };
}

MyCOLLIDER_collider_t MyCOLLIDER_make_point(vec2_uint16_t point, uint16_t layer, uint16_t mask) {
    return (MyCOLLIDER_collider_t){
        .shape = {
            .type = MYCOLLIDER_SHAPE_POINT,
            .data.point = point
        },
        .aabb = {
            .pos  = point,
            .size = { .x = 1, .y = 1 }
        },
        .layer = layer,
        .mask  = mask
    };
}

MyCOLLIDER_collider_t MyCOLLIDER_make_circle(vec2_uint16_t pos, uint16_t radius, uint16_t layer, uint16_t mask) {
    MyCOLLIDER_circle_t circle = { .pos = pos, .radius = radius };
    return (MyCOLLIDER_collider_t){
        .shape = {
            .type = MYCOLLIDER_SHAPE_CIRCLE,
            .data.circle = circle
        },
        .aabb  = aabb_from_center_radius(pos, radius),
        .layer = layer,
        .mask  = mask
    };
}

MyCOLLIDER_collider_t MyCOLLIDER_make_diamond(vec2_uint16_t pos, uint16_t radius, uint16_t layer, uint16_t mask) {
    MyCOLLIDER_diamond_t diamond = { .pos = pos, .radius = radius };
    return (MyCOLLIDER_collider_t){
        .shape = {
            .type = MYCOLLIDER_SHAPE_DIAMOND,
            .data.diamond = diamond
        },
        .aabb  = aabb_from_center_radius(pos, radius),
        .layer = layer,
        .mask  = mask
    };
}
