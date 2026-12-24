#pragma once
#include <stdbool.h>
#include "MyENGINE_types.h"

typedef struct {
    vec2_uint16_t pos;  // angolo in alto a sinistra
    vec2_uint16_t size; // larghezza e altezza
} MyCOLLIDER_rect_t;

typedef struct {
    vec2_uint16_t pos;  // centro
    uint16_t radius;    // raggio
} MyCOLLIDER_circle_t;

typedef struct {
    vec2_uint16_t pos;  // centro
    uint16_t radius;    // semi-diagonale (distanza di Manhattan)
} MyCOLLIDER_diamond_t;


/* Intersection */
MyCOLLIDER_rect_t MyCOLLIDER_intersect_rect_rect(MyCOLLIDER_rect_t rect1, MyCOLLIDER_rect_t rect2);
bool MyCOLLIDER_is_rect_empty(MyCOLLIDER_rect_t rect);

/* Rect */
bool MyCOLLIDER_is_colliding_rect_rect(MyCOLLIDER_rect_t rect1, MyCOLLIDER_rect_t rect2);
bool MyCOLLIDER_is_colliding_rect_point(MyCOLLIDER_rect_t rect, vec2_uint16_t point);
bool MyCOLLIDER_is_colliding_rect_circle(MyCOLLIDER_rect_t rect, MyCOLLIDER_circle_t circle);
bool MyCOLLIDER_is_colliding_rect_diamond(MyCOLLIDER_rect_t rect, MyCOLLIDER_diamond_t diamond);

/* Point */
bool MyCOLLIDER_is_colliding_point_point(vec2_uint16_t point1, vec2_uint16_t point2);
bool MyCOLLIDER_is_colliding_point_circle(vec2_uint16_t point, MyCOLLIDER_circle_t circle);
bool MyCOLLIDER_is_colliding_point_diamond(vec2_uint16_t point, MyCOLLIDER_diamond_t diamond);

/* Circle */
bool MyCOLLIDER_is_colliding_circle_circle(MyCOLLIDER_circle_t circle1, MyCOLLIDER_circle_t circle2);
bool MyCOLLIDER_is_colliding_circle_diamond(MyCOLLIDER_circle_t circle, MyCOLLIDER_diamond_t diamond);

/* Diamond */
bool MyCOLLIDER_is_colliding_diamond_diamond(MyCOLLIDER_diamond_t diamond1, MyCOLLIDER_diamond_t diamond2);
