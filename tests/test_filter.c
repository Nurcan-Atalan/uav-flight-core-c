#include "filter.h"
#include "test_framework.h"

static void test_average_of_constant_input(void)
{
    MovingAverage ma;
    ma_init(&ma, 4u);
    for (int i = 0; i < 10; i++) {
        CHECK_NEAR(ma_update(&ma, 5.0f), 5.0f, 0.0001f);
    }
}

static void test_average_uses_available_samples_until_window_is_full(void)
{
    MovingAverage ma;
    ma_init(&ma, 4u);
    CHECK_NEAR(ma_update(&ma, 10.0f), 10.0f, 0.0001f);   /* 10 */
    CHECK_NEAR(ma_update(&ma, 20.0f), 15.0f, 0.0001f);   /* (10+20)/2 */
    CHECK_NEAR(ma_update(&ma, 30.0f), 20.0f, 0.0001f);   /* (10+20+30)/3 */
    CHECK_NEAR(ma_update(&ma, 40.0f), 25.0f, 0.0001f);   /* (10+20+30+40)/4 */
}

static void test_old_samples_leave_the_window(void)
{
    MovingAverage ma;
    ma_init(&ma, 3u);
    ma_update(&ma, 100.0f);
    ma_update(&ma, 0.0f);
    ma_update(&ma, 0.0f);
    CHECK_NEAR(ma_update(&ma, 0.0f), 0.0f, 0.0001f);     /* the 100 dropped out */
}

static void test_window_is_clamped(void)
{
    MovingAverage ma;
    ma_init(&ma, 0u);
    CHECK(ma.window == 1u);
    CHECK_NEAR(ma_update(&ma, 7.0f), 7.0f, 0.0001f);
    CHECK_NEAR(ma_update(&ma, 9.0f), 9.0f, 0.0001f);     /* window 1 = no smoothing */
    ma_init(&ma, 1000u);
    CHECK(ma.window == MA_MAX_WINDOW);
}

static void test_reset_forgets_history(void)
{
    MovingAverage ma;
    ma_init(&ma, 4u);
    ma_update(&ma, 100.0f);
    ma_reset(&ma);
    CHECK_NEAR(ma_update(&ma, 2.0f), 2.0f, 0.0001f);
}

static void test_average_reduces_noise(void)
{
    MovingAverage ma;
    ma_init(&ma, 4u);
    float last = 0.0f;
    for (int i = 0; i < 20; i++) {
        last = ma_update(&ma, (i % 2 == 0) ? 12.0f : 8.0f);   /* 10 +/- 2 */
    }
    CHECK_NEAR(last, 10.0f, 0.0001f);
}

static void test_low_pass_first_sample_initialises(void)
{
    LowPass lp;
    lp_init(&lp, 0.5f);
    CHECK_NEAR(lp_update(&lp, 80.0f), 80.0f, 0.0001f);   /* no jump from zero */
}

static void test_low_pass_converges_to_input(void)
{
    LowPass lp;
    float value = 0.0f;
    lp_init(&lp, 0.5f);
    lp_update(&lp, 0.0f);
    for (int i = 0; i < 40; i++) {
        value = lp_update(&lp, 10.0f);
    }
    CHECK_NEAR(value, 10.0f, 0.001f);
}

static void test_low_pass_step_response(void)
{
    LowPass lp;
    lp_init(&lp, 0.25f);
    lp_update(&lp, 0.0f);
    CHECK_NEAR(lp_update(&lp, 100.0f), 25.0f, 0.0001f);  /* 0 + 0.25*(100-0) */
    CHECK_NEAR(lp_update(&lp, 100.0f), 43.75f, 0.0001f); /* 25 + 0.25*(100-25) */
}

static void test_low_pass_alpha_limits(void)
{
    LowPass fast;
    LowPass frozen;
    lp_init(&fast, 5.0f);       /* clamped to 1: output equals input */
    lp_update(&fast, 1.0f);
    CHECK_NEAR(lp_update(&fast, 42.0f), 42.0f, 0.0001f);
    lp_init(&frozen, -1.0f);    /* clamped to 0: output never moves */
    lp_update(&frozen, 1.0f);
    CHECK_NEAR(lp_update(&frozen, 42.0f), 1.0f, 0.0001f);
}

void run_filter_tests(void)
{
    RUN_TEST(test_average_of_constant_input);
    RUN_TEST(test_average_uses_available_samples_until_window_is_full);
    RUN_TEST(test_old_samples_leave_the_window);
    RUN_TEST(test_window_is_clamped);
    RUN_TEST(test_reset_forgets_history);
    RUN_TEST(test_average_reduces_noise);
    RUN_TEST(test_low_pass_first_sample_initialises);
    RUN_TEST(test_low_pass_converges_to_input);
    RUN_TEST(test_low_pass_step_response);
    RUN_TEST(test_low_pass_alpha_limits);
}
