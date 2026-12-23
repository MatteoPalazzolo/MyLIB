#include <stdbool.h>
#include <stdint.h>
#include "MyCOLLISIONS.h"


bool MyCOLLISIONS_is_colliding_mask_phase(const MyCOLLISIONS_collider_t *a, const MyCOLLISIONS_collider_t *b) {
    /* Entrambi i collider devono accettare il layer dell'altro */
    return ((a->layer & b->mask) != 0) && ((b->layer & a->mask) != 0);
}

bool MyCOLLISIONS_is_colliding_aabb_phase(const MyCOLLISIONS_collider_t *a, const MyCOLLISIONS_collider_t *b) {
    return MyCOLLISIONS_is_colliding_rect_rect(a->aabb, b->aabb);
}

bool MyCOLLISIONS_is_colliding_narrow_phase(const MyCOLLISIONS_shape_t *a, const MyCOLLISIONS_shape_t *b) {
    /* Forza a->type <= b->type per sfruttare la simmetria */
    if (a->type > b->type) {
        const MyCOLLISIONS_shape_t *tmp = a;
        a = b;
        b = tmp;
    }

    switch (a->type) {
        case MYCOLLISIONS_SHAPE_RECT:
            switch (b->type) {
                case MYCOLLISIONS_SHAPE_RECT:
                    return MyCOLLISIONS_is_colliding_rect_rect(a->data.rect, b->data.rect);
                case MYCOLLISIONS_SHAPE_POINT:
                    return MyCOLLISIONS_is_colliding_rect_point(a->data.rect, b->data.point);
                case MYCOLLISIONS_SHAPE_CIRCLE:
                    return MyCOLLISIONS_is_colliding_rect_circle(a->data.rect, b->data.circle);
                case MYCOLLISIONS_SHAPE_DIAMOND:
                    return MyCOLLISIONS_is_colliding_rect_diamond(a->data.rect, b->data.diamond);
            }
            break;

        case MYCOLLISIONS_SHAPE_POINT:
            switch (b->type) {
                case MYCOLLISIONS_SHAPE_POINT:
                    return MyCOLLISIONS_is_colliding_point_point(a->data.point, b->data.point);
                case MYCOLLISIONS_SHAPE_CIRCLE:
                    return MyCOLLISIONS_is_colliding_point_circle(a->data.point, b->data.circle);
                case MYCOLLISIONS_SHAPE_DIAMOND:
                    return MyCOLLISIONS_is_colliding_point_diamond(a->data.point, b->data.diamond);
				default: 
					return false;
            }
            break;

        case MYCOLLISIONS_SHAPE_CIRCLE:
            switch (b->type) {
                case MYCOLLISIONS_SHAPE_CIRCLE:
                    return MyCOLLISIONS_is_colliding_circle_circle(a->data.circle, b->data.circle);
                case MYCOLLISIONS_SHAPE_DIAMOND:
                    return MyCOLLISIONS_is_colliding_circle_diamond(a->data.circle, b->data.diamond);
				default: 
					return false;
            }
            break;

        case MYCOLLISIONS_SHAPE_DIAMOND:
            return MyCOLLISIONS_is_colliding_diamond_diamond(a->data.diamond, b->data.diamond);
    }

    return false;

}

bool MyCOLLISIONS_check_colliders(const MyCOLLISIONS_collider_t *a, const MyCOLLISIONS_collider_t *b) {
    /* 1. Filtro layer/mask (costo: due AND bit a bit) */
    if (!MyCOLLISIONS_is_colliding_mask_phase(a, b)) {
        return false;
    }

    /* 2. Broad-phase su AABB */
    if (!MyCOLLISIONS_is_colliding_aabb_phase(a, b)) {
        return false;
    }

    /* 3. Fast-path: se entrambi sono rettangoli, l'AABB coincide già con la shape */
    if (a->shape.type == MYCOLLISIONS_SHAPE_RECT && b->shape.type == MYCOLLISIONS_SHAPE_RECT) {
        return true;
    }

    /* 4. Narrow-phase esatta */
    return MyCOLLISIONS_is_colliding_narrow_phase(&a->shape, &b->shape);
}

/* Helper interno per calcolare l'AABB da centro + raggio evitando underflow su uint16_t */
static MyCOLLISIONS_rect_t aabb_from_center_radius(vec2_uint16_t center, uint16_t radius) {
    uint16_t min_x = (center.x > radius) ? (center.x - radius) : 0;
    uint16_t min_y = (center.y > radius) ? (center.y - radius) : 0;

    return (MyCOLLISIONS_rect_t){
        .pos  = { .x = min_x, .y = min_y },
        .size = {
            .x = (uint16_t)((center.x + radius) - min_x),
            .y = (uint16_t)((center.y + radius) - min_y)
        }
    };
}

/* factories */
MyCOLLISIONS_collider_t MyCOLLISIONS_make_rect(vec2_uint16_t pos, vec2_uint16_t size, uint16_t layer, uint16_t mask) {
    MyCOLLISIONS_rect_t rect = { .pos = pos, .size = size };
    return (MyCOLLISIONS_collider_t){
        .shape = {
            .type = MYCOLLISIONS_SHAPE_RECT,
            .data.rect = rect
        },
        .aabb  = rect,
        .layer = layer,
        .mask  = mask
    };
}

MyCOLLISIONS_collider_t MyCOLLISIONS_make_point(vec2_uint16_t point, uint16_t layer, uint16_t mask) {
    return (MyCOLLISIONS_collider_t){
        .shape = {
            .type = MYCOLLISIONS_SHAPE_POINT,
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

MyCOLLISIONS_collider_t MyCOLLISIONS_make_circle(vec2_uint16_t pos, uint16_t radius, uint16_t layer, uint16_t mask) {
    MyCOLLISIONS_circle_t circle = { .pos = pos, .radius = radius };
    return (MyCOLLISIONS_collider_t){
        .shape = {
            .type = MYCOLLISIONS_SHAPE_CIRCLE,
            .data.circle = circle
        },
        .aabb  = aabb_from_center_radius(pos, radius),
        .layer = layer,
        .mask  = mask
    };
}

MyCOLLISIONS_collider_t MyCOLLISIONS_make_diamond(vec2_uint16_t pos, uint16_t radius, uint16_t layer, uint16_t mask) {
    MyCOLLISIONS_diamond_t diamond = { .pos = pos, .radius = radius };
    return (MyCOLLISIONS_collider_t){
        .shape = {
            .type = MYCOLLISIONS_SHAPE_DIAMOND,
            .data.diamond = diamond
        },
        .aabb  = aabb_from_center_radius(pos, radius),
        .layer = layer,
        .mask  = mask
    };
}
