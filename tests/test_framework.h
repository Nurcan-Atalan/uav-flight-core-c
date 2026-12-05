#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

/* Minimal unit test helpers (no external dependencies). */

#include <stdio.h>

extern int tests_checks;
extern int tests_failed;

#define CHECK(condition)                                                     \
    do {                                                                     \
        tests_checks++;                                                      \
        if (!(condition)) {                                                  \
            tests_failed++;                                                  \
            printf("    FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);  \
        }                                                                    \
    } while (0)

/* Arguments are evaluated only once, so calls like lp_update() are safe here. */
#define CHECK_NEAR(a, b, tolerance)                                          \
    do {                                                                     \
        const float near_a = (a);                                            \
        const float near_b = (b);                                            \
        const float near_tol = (tolerance);                                  \
        CHECK(((near_a - near_b) < near_tol) && ((near_b - near_a) < near_tol)); \
    } while (0)

#define RUN_TEST(test_function)                                              \
    do {                                                                     \
        printf("  %s\n", #test_function);                                    \
        test_function();                                                     \
    } while (0)

void run_ring_buffer_tests(void);
void run_crc16_tests(void);
void run_packet_tests(void);
void run_filter_tests(void);
void run_telemetry_tests(void);
void run_flight_fsm_tests(void);

#endif /* TEST_FRAMEWORK_H */
