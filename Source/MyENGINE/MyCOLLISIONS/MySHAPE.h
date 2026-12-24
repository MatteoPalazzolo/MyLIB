#pragma once
#include <stdbool.h>
#include "MyENGINE_types.h"

typedef struct {
    vec2_int16_t pos;   // angolo in alto a sinistra (coordinate locali, possono essere negative)
    vec2_uint16_t size; // larghezza e altezza
} MySHAPE_rect_t;

typedef struct {
    vec2_int16_t pos; // centro (coordinate locali, possono essere negative)
    uint16_t radius;  // raggio
} MySHAPE_circle_t;

typedef struct {
    vec2_int16_t pos; // centro (coordinate locali, possono essere negative)
    uint16_t radius;  // semi-diagonale (distanza di Manhattan)
} MySHAPE_diamond_t;


/* Intersection */
MySHAPE_rect_t MySHAPE_intersect_rect_rect(MySHAPE_rect_t rect1, MySHAPE_rect_t rect2);
bool MySHAPE_is_rect_empty(MySHAPE_rect_t rect);

/* Rect */
bool MySHAPE_is_colliding_rect_rect(MySHAPE_rect_t rect1, MySHAPE_rect_t rect2);
bool MySHAPE_is_colliding_rect_point(MySHAPE_rect_t rect, vec2_int16_t point);
bool MySHAPE_is_colliding_rect_circle(MySHAPE_rect_t rect, MySHAPE_circle_t circle);
bool MySHAPE_is_colliding_rect_diamond(MySHAPE_rect_t rect, MySHAPE_diamond_t diamond);

/* Point */
bool MySHAPE_is_colliding_point_point(vec2_int16_t point1, vec2_int16_t point2);
bool MySHAPE_is_colliding_point_circle(vec2_int16_t point, MySHAPE_circle_t circle);
bool MySHAPE_is_colliding_point_diamond(vec2_int16_t point, MySHAPE_diamond_t diamond);

/* Circle */
bool MySHAPE_is_colliding_circle_circle(MySHAPE_circle_t circle1, MySHAPE_circle_t circle2);
bool MySHAPE_is_colliding_circle_diamond(MySHAPE_circle_t circle, MySHAPE_diamond_t diamond);

/* Diamond */
bool MySHAPE_is_colliding_diamond_diamond(MySHAPE_diamond_t diamond1, MySHAPE_diamond_t diamond2);
