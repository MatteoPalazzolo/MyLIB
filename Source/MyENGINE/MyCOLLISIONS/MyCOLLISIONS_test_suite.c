#if 0
#include <stdio.h>
#include <assert.h>
#include "MyCOLLISIONS.h"
#include "MyCOLLISIONS_test_suite.h"

static int tests_run = 0;

/* Stampa l'esito prima dell'assert così in caso di fallimento sai esattamente quale test è saltato */
#define TEST_ASSERT(cond, name) do {                            \
    tests_run++;                                                \
    if (cond) {                                                 \
        printf("[PASS] %s\n", name);                            \
    } else {                                                    \
        printf("[FAIL] %s (linea %d)\n", name, __LINE__);       \
    }                                                           \
    assert(cond);                                               \
} while (0)

/* Layer di esempio per i test */
#define LAYER_PLAYER  (1U << 0)
#define LAYER_ENEMY   (1U << 1)
#define LAYER_WALL    (1U << 2)
#define LAYER_ALL     0xFFFFU

static void test_mask_phase(void) {
    printf("\n--- Test Mask Phase ---\n");

    MyCOLLISIONS_collider_t player = MyCOLLISIONS_make_point((vec2_uint16_t){10, 10}, LAYER_PLAYER, LAYER_ENEMY | LAYER_WALL);
    MyCOLLISIONS_collider_t enemy  = MyCOLLISIONS_make_point((vec2_uint16_t){10, 10}, LAYER_ENEMY,  LAYER_PLAYER);
    MyCOLLISIONS_collider_t wall   = MyCOLLISIONS_make_point((vec2_uint16_t){10, 10}, LAYER_WALL,   LAYER_ENEMY); /* ignora player */

    TEST_ASSERT( MyCOLLISIONS_is_colliding_mask_phase(&player, &enemy), "Mask: player <-> enemy compatibili");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_mask_phase(&player, &wall),  "Mask: player <-> wall asimmetrico (fallisce con &&)");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_mask_phase(&enemy,  &wall),  "Mask: enemy <-> wall incompatibili");
}

static void test_aabb_phase(void) {
    printf("\n--- Test AABB Phase ---\n");

    /* Due cerchi i cui AABB si sovrappongono agli angoli, ma i cerchi reali no */
    MyCOLLISIONS_collider_t c1 = MyCOLLISIONS_make_circle((MyCOLLISIONS_circle_t){{100, 100}, 10}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t c2 = MyCOLLISIONS_make_circle((MyCOLLISIONS_circle_t){{116, 116}, 10}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t c3 = MyCOLLISIONS_make_circle((MyCOLLISIONS_circle_t){{200, 200}, 10}, LAYER_ALL, LAYER_ALL);

    TEST_ASSERT( MyCOLLISIONS_is_colliding_aabb_phase(&c1, &c2), "AABB: cerchi vicini (AABB sovrapposti)");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_aabb_phase(&c1, &c3), "AABB: cerchi lontani (AABB separati)");
}

static void test_narrow_phase(void) {
    printf("\n--- Test Narrow Phase (tutte le coppie + simmetria) ---\n");

    MyCOLLISIONS_collider_t rect    = MyCOLLISIONS_make_rect   ((MyCOLLISIONS_rect_t)   {{10, 10}, {20, 20}}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t rect_ok = MyCOLLISIONS_make_rect   ((MyCOLLISIONS_rect_t)   {{25, 25}, {20, 20}}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t rect_no = MyCOLLISIONS_make_rect   ((MyCOLLISIONS_rect_t)   {{31, 10}, {10, 10}}, LAYER_ALL, LAYER_ALL);

    MyCOLLISIONS_collider_t pt_in   = MyCOLLISIONS_make_point  ((vec2_uint16_t)         {15, 20},             LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t pt_out  = MyCOLLISIONS_make_point  ((vec2_uint16_t)         {31, 20},             LAYER_ALL, LAYER_ALL);

    MyCOLLISIONS_collider_t cir_hit = MyCOLLISIONS_make_circle ((MyCOLLISIONS_circle_t) {{35, 20}, 5},        LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t cir_no  = MyCOLLISIONS_make_circle ((MyCOLLISIONS_circle_t) {{36, 20}, 5},        LAYER_ALL, LAYER_ALL);

    MyCOLLISIONS_collider_t dia_hit = MyCOLLISIONS_make_diamond((MyCOLLISIONS_diamond_t){{34, 20}, 4},        LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t dia_no  = MyCOLLISIONS_make_diamond((MyCOLLISIONS_diamond_t){{35, 20}, 4},        LAYER_ALL, LAYER_ALL);

    /* Rect vs tutte */
    TEST_ASSERT( MyCOLLISIONS_is_colliding_narrow_phase(&rect.shape, &rect_ok.shape), "Narrow: Rect-Rect HIT");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_narrow_phase(&rect.shape, &rect_no.shape), "Narrow: Rect-Rect MISS");
    TEST_ASSERT( MyCOLLISIONS_is_colliding_narrow_phase(&rect.shape, &pt_in.shape),   "Narrow: Rect-Point HIT");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_narrow_phase(&rect.shape, &pt_out.shape),  "Narrow: Rect-Point MISS");
    TEST_ASSERT( MyCOLLISIONS_is_colliding_narrow_phase(&rect.shape, &cir_hit.shape), "Narrow: Rect-Circle HIT");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_narrow_phase(&rect.shape, &cir_no.shape),  "Narrow: Rect-Circle MISS");
    TEST_ASSERT( MyCOLLISIONS_is_colliding_narrow_phase(&rect.shape, &dia_hit.shape), "Narrow: Rect-Diamond HIT");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_narrow_phase(&rect.shape, &dia_no.shape),  "Narrow: Rect-Diamond MISS");

    /* Controllo simmetria (ordine invertito) */
    TEST_ASSERT( MyCOLLISIONS_is_colliding_narrow_phase(&cir_hit.shape, &rect.shape), "Narrow: Circle-Rect simmetria HIT");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_narrow_phase(&dia_no.shape,  &rect.shape), "Narrow: Diamond-Rect simmetria MISS");

    /* Point vs Point / Circle / Diamond */
    MyCOLLISIONS_collider_t p1 = MyCOLLISIONS_make_point  ((vec2_uint16_t)         {56, 58},      LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t p2 = MyCOLLISIONS_make_point  ((vec2_uint16_t)         {56, 58},      LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t p3 = MyCOLLISIONS_make_point  ((vec2_uint16_t)         {57, 58},      LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t c  = MyCOLLISIONS_make_circle ((MyCOLLISIONS_circle_t) {{50, 50}, 10}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t d  = MyCOLLISIONS_make_diamond((MyCOLLISIONS_diamond_t){{50, 50}, 10}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t pd = MyCOLLISIONS_make_point  ((vec2_uint16_t)         {56, 54},      LAYER_ALL, LAYER_ALL);

    TEST_ASSERT( MyCOLLISIONS_is_colliding_narrow_phase(&p1.shape, &p2.shape), "Narrow: Point-Point HIT");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_narrow_phase(&p1.shape, &p3.shape), "Narrow: Point-Point MISS");
    TEST_ASSERT( MyCOLLISIONS_is_colliding_narrow_phase(&p1.shape, &c.shape),  "Narrow: Point-Circle HIT (bordo 6-8-10)");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_narrow_phase(&p3.shape, &c.shape),  "Narrow: Point-Circle MISS");
    TEST_ASSERT( MyCOLLISIONS_is_colliding_narrow_phase(&pd.shape, &d.shape),  "Narrow: Point-Diamond HIT (bordo Manhattan)");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_narrow_phase(&p1.shape, &d.shape),  "Narrow: Point-Diamond MISS");

    /* Circle vs Circle / Diamond */
    MyCOLLISIONS_collider_t c_a   = MyCOLLISIONS_make_circle ((MyCOLLISIONS_circle_t) {{100, 100}, 10}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t c_tan = MyCOLLISIONS_make_circle ((MyCOLLISIONS_circle_t) {{120, 100}, 10}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t c_far = MyCOLLISIONS_make_circle ((MyCOLLISIONS_circle_t) {{121, 100}, 10}, LAYER_ALL, LAYER_ALL);

    MyCOLLISIONS_collider_t d_a   = MyCOLLISIONS_make_diamond((MyCOLLISIONS_diamond_t){{100, 100}, 10}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t c_obl_hit = MyCOLLISIONS_make_circle((MyCOLLISIONS_circle_t){{108, 108}, 5}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t c_obl_no  = MyCOLLISIONS_make_circle((MyCOLLISIONS_circle_t){{108, 108}, 4}, LAYER_ALL, LAYER_ALL);

    TEST_ASSERT( MyCOLLISIONS_is_colliding_narrow_phase(&c_a.shape, &c_tan.shape),     "Narrow: Circle-Circle HIT (tangenti)");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_narrow_phase(&c_a.shape, &c_far.shape),     "Narrow: Circle-Circle MISS");
    TEST_ASSERT( MyCOLLISIONS_is_colliding_narrow_phase(&c_obl_hit.shape, &d_a.shape), "Narrow: Circle-Diamond HIT (lato obliquo)");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_narrow_phase(&c_obl_no.shape,  &d_a.shape), "Narrow: Circle-Diamond MISS (lato obliquo)");

    /* Diamond vs Diamond */
    MyCOLLISIONS_collider_t d_tan = MyCOLLISIONS_make_diamond((MyCOLLISIONS_diamond_t){{110, 110}, 10}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t d_far = MyCOLLISIONS_make_diamond((MyCOLLISIONS_diamond_t){{111, 110}, 10}, LAYER_ALL, LAYER_ALL);

    TEST_ASSERT( MyCOLLISIONS_is_colliding_narrow_phase(&d_a.shape, &d_tan.shape), "Narrow: Diamond-Diamond HIT");
    TEST_ASSERT(!MyCOLLISIONS_is_colliding_narrow_phase(&d_a.shape, &d_far.shape), "Narrow: Diamond-Diamond MISS");
}

static void test_check_colliders_pipeline(void) {
    printf("\n--- Test Pipeline Completa (check_colliders) ---\n");

    /* 1. Hit completo */
    MyCOLLISIONS_collider_t p = MyCOLLISIONS_make_circle((MyCOLLISIONS_circle_t){{100, 100}, 10}, LAYER_PLAYER, LAYER_ENEMY);
    MyCOLLISIONS_collider_t e = MyCOLLISIONS_make_circle((MyCOLLISIONS_circle_t){{110, 100}, 10}, LAYER_ENEMY,  LAYER_PLAYER);
    TEST_ASSERT(MyCOLLISIONS_check_colliders(&p, &e), "Pipeline: HIT completo (mask + AABB + narrow)");

    /* 2. Bloccato da mask (anche se le shape si sovrappongono) */
    MyCOLLISIONS_collider_t ghost = MyCOLLISIONS_make_circle((MyCOLLISIONS_circle_t){{100, 100}, 10}, LAYER_WALL, LAYER_WALL);
    TEST_ASSERT(!MyCOLLISIONS_check_colliders(&p, &ghost), "Pipeline: bloccato da mask phase");

    /* 3. Bloccato da AABB (mask ok, ma lontani) */
    MyCOLLISIONS_collider_t e_far = MyCOLLISIONS_make_circle((MyCOLLISIONS_circle_t){{300, 300}, 10}, LAYER_ENEMY, LAYER_PLAYER);
    TEST_ASSERT(!MyCOLLISIONS_check_colliders(&p, &e_far), "Pipeline: bloccato da AABB phase");

    /* 4. Passa mask e AABB, ma bloccato da narrow-phase (angoli AABB di due cerchi) */
    MyCOLLISIONS_collider_t e_diag = MyCOLLISIONS_make_circle((MyCOLLISIONS_circle_t){{116, 116}, 10}, LAYER_ENEMY, LAYER_PLAYER);
    TEST_ASSERT( MyCOLLISIONS_is_colliding_aabb_phase(&p, &e_diag), "Pipeline: verifica preliminare AABB = true");
    TEST_ASSERT(!MyCOLLISIONS_check_colliders(&p, &e_diag),         "Pipeline: bloccato da narrow phase");

    /* 5. Fast-path Rect-Rect */
    MyCOLLISIONS_collider_t r1 = MyCOLLISIONS_make_rect((MyCOLLISIONS_rect_t){{0, 0}, {50, 50}}, LAYER_ALL, LAYER_ALL);
    MyCOLLISIONS_collider_t r2 = MyCOLLISIONS_make_rect((MyCOLLISIONS_rect_t){{40, 40}, {20, 20}}, LAYER_ALL, LAYER_ALL);
    TEST_ASSERT(MyCOLLISIONS_check_colliders(&r1, &r2), "Pipeline: fast-path Rect-Rect HIT");
}

static void test_rect_intersection(void) {
    printf("\n--- Test Rect Intersection ---\n");

    MyCOLLISIONS_rect_t r1 = {{10, 10}, {20, 20}};
    MyCOLLISIONS_rect_t r2 = {{20, 15}, {20, 20}};
    MyCOLLISIONS_rect_t inter = MyCOLLISIONS_intersect_rect_rect(r1, r2);

    TEST_ASSERT(!MyCOLLISIONS_is_rect_empty(inter), "Intersection: non vuota");
    TEST_ASSERT(inter.pos.x == 20 && inter.pos.y == 15 &&
                inter.size.x == 10 && inter.size.y == 15, "Intersection: coordinate e dimensioni esatte");

    MyCOLLISIONS_rect_t r3 = {{100, 100}, {10, 10}};
    MyCOLLISIONS_rect_t empty = MyCOLLISIONS_intersect_rect_rect(r1, r3);
    TEST_ASSERT(MyCOLLISIONS_is_rect_empty(empty), "Intersection: rettangoli separati -> vuota");
}

void MyCOLLISIONS_run_test_suite(void) {
    tests_run = 0;
    printf("=== Avvio MyCOLLISIONS Test Suite ===\n");

    test_mask_phase();
    test_aabb_phase();
    test_narrow_phase();
    test_check_colliders_pipeline();
    test_rect_intersection();

    printf("\n=== Tutti i %d test superati con successo! ===\n", tests_run);
}
#endif