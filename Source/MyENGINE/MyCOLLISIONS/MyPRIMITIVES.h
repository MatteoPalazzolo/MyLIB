#pragma once
#include <stdbool.h>
#include "MyENGINE_types.h"

typedef struct {
    vec2_uint16_t pos;  // angolo in alto a sinistra
    vec2_uint16_t size; // larghezza e altezza
} MyCOLLISIONS_rect_t;

typedef struct {
    vec2_uint16_t pos;  // centro
    uint16_t radius;    // raggio
} MyCOLLISIONS_circle_t;

typedef struct {
    vec2_uint16_t pos;  // centro
    uint16_t radius;    // semi-diagonale (distanza di Manhattan)
} MyCOLLISIONS_diamond_t;


/* Intersection */
MyCOLLISIONS_rect_t MyCOLLISIONS_intersect_rect_rect(MyCOLLISIONS_rect_t rect1, MyCOLLISIONS_rect_t rect2);
bool MyCOLLISIONS_is_rect_empty(MyCOLLISIONS_rect_t rect);

/* Rect */
bool MyCOLLISIONS_is_colliding_rect_rect(MyCOLLISIONS_rect_t rect1, MyCOLLISIONS_rect_t rect2);
bool MyCOLLISIONS_is_colliding_rect_point(MyCOLLISIONS_rect_t rect, vec2_uint16_t point);
bool MyCOLLISIONS_is_colliding_rect_circle(MyCOLLISIONS_rect_t rect, MyCOLLISIONS_circle_t circle);
bool MyCOLLISIONS_is_colliding_rect_diamond(MyCOLLISIONS_rect_t rect, MyCOLLISIONS_diamond_t diamond);

/* Point */
bool MyCOLLISIONS_is_colliding_point_point(vec2_uint16_t point1, vec2_uint16_t point2);
bool MyCOLLISIONS_is_colliding_point_circle(vec2_uint16_t point, MyCOLLISIONS_circle_t circle);
bool MyCOLLISIONS_is_colliding_point_diamond(vec2_uint16_t point, MyCOLLISIONS_diamond_t diamond);

/* Circle */
bool MyCOLLISIONS_is_colliding_circle_circle(MyCOLLISIONS_circle_t circle1, MyCOLLISIONS_circle_t circle2);
bool MyCOLLISIONS_is_colliding_circle_diamond(MyCOLLISIONS_circle_t circle, MyCOLLISIONS_diamond_t diamond);

/* Diamond */
bool MyCOLLISIONS_is_colliding_diamond_diamond(MyCOLLISIONS_diamond_t diamond1, MyCOLLISIONS_diamond_t diamond2);
