#include "MyPRIMITIVES.h"

/* --- Helper interni --- */

static inline uint32_t abs_diff_u32(uint32_t a, uint32_t b) {
    return (a > b) ? (a - b) : (b - a);
}

static inline uint32_t clamp_u32(uint32_t val, uint32_t min, uint32_t max) {
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

static inline uint32_t min_u32(uint32_t a, uint32_t b) {
    return (a < b) ? a : b;
}

static inline uint32_t max_u32(uint32_t a, uint32_t b) {
    return (a > b) ? a : b;
}

/* --- Intersection --- */

bool MyCOLLISIONS_is_rect_empty(MyCOLLISIONS_rect_t rect) {
    return (rect.size.x == 0) || (rect.size.y == 0);
}

MyCOLLISIONS_rect_t MyCOLLISIONS_intersect_rect_rect(MyCOLLISIONS_rect_t rect1, MyCOLLISIONS_rect_t rect2) {
    uint32_t x1 = max_u32(rect1.pos.x, rect2.pos.x);
    uint32_t y1 = max_u32(rect1.pos.y, rect2.pos.y);

    uint32_t x2 = min_u32((uint32_t)rect1.pos.x + rect1.size.x, (uint32_t)rect2.pos.x + rect2.size.x);
    uint32_t y2 = min_u32((uint32_t)rect1.pos.y + rect1.size.y, (uint32_t)rect2.pos.y + rect2.size.y);

    if (x1 >= x2 || y1 >= y2) {
        return (MyCOLLISIONS_rect_t){ {0, 0}, {0, 0} };
    }

    return (MyCOLLISIONS_rect_t){
        .pos  = { (uint16_t)x1, (uint16_t)y1 },
        .size = { (uint16_t)(x2 - x1), (uint16_t)(y2 - y1) }
    };
}

/* --- Rect --- */

bool MyCOLLISIONS_is_colliding_rect_rect(MyCOLLISIONS_rect_t rect1, MyCOLLISIONS_rect_t rect2) {
    uint32_t r1_x1 = rect1.pos.x;
    uint32_t r1_y1 = rect1.pos.y;
    uint32_t r1_x2 = r1_x1 + rect1.size.x;
    uint32_t r1_y2 = r1_y1 + rect1.size.y;

    uint32_t r2_x1 = rect2.pos.x;
    uint32_t r2_y1 = rect2.pos.y;
    uint32_t r2_x2 = r2_x1 + rect2.size.x;
    uint32_t r2_y2 = r2_y1 + rect2.size.y;

    return (r1_x1 <= r2_x2) && (r1_x2 >= r2_x1) &&
           (r1_y1 <= r2_y2) && (r1_y2 >= r2_y1);
}

bool MyCOLLISIONS_is_colliding_rect_point(MyCOLLISIONS_rect_t rect, vec2_uint16_t point) {
    uint32_t x1 = rect.pos.x;
    uint32_t y1 = rect.pos.y;
    uint32_t x2 = x1 + rect.size.x;
    uint32_t y2 = y1 + rect.size.y;

    return (point.x >= x1) && (point.x <= x2) &&
           (point.y >= y1) && (point.y <= y2);
}

bool MyCOLLISIONS_is_colliding_rect_circle(MyCOLLISIONS_rect_t rect, MyCOLLISIONS_circle_t circle) {
    uint32_t closest_x = clamp_u32(circle.pos.x, rect.pos.x, (uint32_t)rect.pos.x + rect.size.x);
    uint32_t closest_y = clamp_u32(circle.pos.y, rect.pos.y, (uint32_t)rect.pos.y + rect.size.y);

    uint32_t dx = abs_diff_u32(circle.pos.x, closest_x);
    uint32_t dy = abs_diff_u32(circle.pos.y, closest_y);
    uint32_t r  = circle.radius;

    return (dx * dx + dy * dy) <= (r * r);
}

bool MyCOLLISIONS_is_colliding_rect_diamond(MyCOLLISIONS_rect_t rect, MyCOLLISIONS_diamond_t diamond) {
    /* Il punto del rettangolo che minimizza la distanza di Manhattan dal centro
       è esattamente il punto clampato su X e Y */
    uint32_t closest_x = clamp_u32(diamond.pos.x, rect.pos.x, (uint32_t)rect.pos.x + rect.size.x);
    uint32_t closest_y = clamp_u32(diamond.pos.y, rect.pos.y, (uint32_t)rect.pos.y + rect.size.y);

    uint32_t dx = abs_diff_u32(diamond.pos.x, closest_x);
    uint32_t dy = abs_diff_u32(diamond.pos.y, closest_y);

    return (dx + dy) <= (uint32_t)diamond.radius;
}

/* --- Point --- */

bool MyCOLLISIONS_is_colliding_point_point(vec2_uint16_t point1, vec2_uint16_t point2) {
    return (point1.x == point2.x) && (point1.y == point2.y);
}

bool MyCOLLISIONS_is_colliding_point_circle(vec2_uint16_t point, MyCOLLISIONS_circle_t circle) {
    uint32_t dx = abs_diff_u32(point.x, circle.pos.x);
    uint32_t dy = abs_diff_u32(point.y, circle.pos.y);
    uint32_t r  = circle.radius;

    return (dx * dx + dy * dy) <= (r * r);
}

bool MyCOLLISIONS_is_colliding_point_diamond(vec2_uint16_t point, MyCOLLISIONS_diamond_t diamond) {
    uint32_t dx = abs_diff_u32(point.x, diamond.pos.x);
    uint32_t dy = abs_diff_u32(point.y, diamond.pos.y);

    return (dx + dy) <= (uint32_t)diamond.radius;
}

/* --- Circle --- */

bool MyCOLLISIONS_is_colliding_circle_circle(MyCOLLISIONS_circle_t circle1, MyCOLLISIONS_circle_t circle2) {
    uint32_t dx    = abs_diff_u32(circle1.pos.x, circle2.pos.x);
    uint32_t dy    = abs_diff_u32(circle1.pos.y, circle2.pos.y);
    uint32_t r_sum = (uint32_t)circle1.radius + circle2.radius;

    return (dx * dx + dy * dy) <= (r_sum * r_sum);
}

bool MyCOLLISIONS_is_colliding_circle_diamond(MyCOLLISIONS_circle_t circle, MyCOLLISIONS_diamond_t diamond) {
    /* Sfrutta la simmetria nei 4 quadranti */
    uint32_t dx = abs_diff_u32(circle.pos.x, diamond.pos.x);
    uint32_t dy = abs_diff_u32(circle.pos.y, diamond.pos.y);
    uint32_t rd = diamond.radius;
    uint32_t rc = circle.radius;

    /* 1. Il centro del cerchio è già dentro il rombo */
    if (dx + dy <= rd) {
        return true;
    }

    /* 2. Il punto più vicino è il vertice superiore/inferiore (0, rd) */
    if (dy >= dx + rd) {
        uint32_t dist_y = dy - rd;
        return (dx * dx + dist_y * dist_y) <= (rc * rc);
    }

    /* 3. Il punto più vicino è il vertice destro/sinistro (rd, 0) */
    if (dx >= dy + rd) {
        uint32_t dist_x = dx - rd;
        return (dist_x * dist_x + dy * dy) <= (rc * rc);
    }

    /* 4. Il punto più vicino cade sul lato obliquo x + y = rd:
          distanza = (dx + dy - rd) / sqrt(2) <= rc  ==>  (dx + dy - rd)^2 <= 2 * rc^2 */
    uint32_t num = dx + dy - rd;
    return (num * num) <= (2U * rc * rc);
}

/* --- Diamond --- */

bool MyCOLLISIONS_is_colliding_diamond_diamond(MyCOLLISIONS_diamond_t diamond1, MyCOLLISIONS_diamond_t diamond2) {
    uint32_t dx    = abs_diff_u32(diamond1.pos.x, diamond2.pos.x);
    uint32_t dy    = abs_diff_u32(diamond1.pos.y, diamond2.pos.y);
    uint32_t r_sum = (uint32_t)diamond1.radius + diamond2.radius;

    return (dx + dy) <= r_sum;
}