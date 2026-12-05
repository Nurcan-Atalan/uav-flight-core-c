#include "ring_buffer.h"
#include "test_framework.h"

static void test_new_buffer_is_empty(void)
{
    uint8_t storage[4];
    RingBuffer rb;
    rb_init(&rb, storage, sizeof storage);
    CHECK(rb_is_empty(&rb));
    CHECK(!rb_is_full(&rb));
    CHECK(rb_count(&rb) == 0u);
    CHECK(rb_space(&rb) == 4u);
}

static void test_bytes_come_out_in_order(void)
{
    uint8_t storage[4];
    RingBuffer rb;
    uint8_t value = 0u;
    rb_init(&rb, storage, sizeof storage);
    CHECK(rb_push(&rb, 10u));
    CHECK(rb_push(&rb, 20u));
    CHECK(rb_push(&rb, 30u));
    CHECK(rb_count(&rb) == 3u);
    CHECK(rb_pop(&rb, &value) && value == 10u);
    CHECK(rb_pop(&rb, &value) && value == 20u);
    CHECK(rb_pop(&rb, &value) && value == 30u);
    CHECK(rb_is_empty(&rb));
}

static void test_full_buffer_rejects_push(void)
{
    uint8_t storage[3];
    RingBuffer rb;
    rb_init(&rb, storage, sizeof storage);
    CHECK(rb_push(&rb, 1u));
    CHECK(rb_push(&rb, 2u));
    CHECK(rb_push(&rb, 3u));
    CHECK(rb_is_full(&rb));
    CHECK(rb_space(&rb) == 0u);
    CHECK(!rb_push(&rb, 4u)); /* no overwrite */
    uint8_t value = 0u;
    CHECK(rb_pop(&rb, &value) && value == 1u); /* oldest data is intact */
}

static void test_pop_from_empty_fails(void)
{
    uint8_t storage[2];
    RingBuffer rb;
    uint8_t value = 99u;
    rb_init(&rb, storage, sizeof storage);
    CHECK(!rb_pop(&rb, &value));
    CHECK(value == 99u); /* output untouched */
}

static void test_indexes_wrap_around(void)
{
    uint8_t storage[3];
    RingBuffer rb;
    uint8_t value = 0u;
    rb_init(&rb, storage, sizeof storage);
    for (uint8_t round = 0u; round < 10u; round++) {
        CHECK(rb_push(&rb, (uint8_t)(round * 2u)));
        CHECK(rb_push(&rb, (uint8_t)(round * 2u + 1u)));
        CHECK(rb_pop(&rb, &value) && value == (uint8_t)(round * 2u));
        CHECK(rb_pop(&rb, &value) && value == (uint8_t)(round * 2u + 1u));
    }
    CHECK(rb_is_empty(&rb));
}

static void test_clear_empties_the_buffer(void)
{
    uint8_t storage[4];
    RingBuffer rb;
    rb_init(&rb, storage, sizeof storage);
    rb_push(&rb, 1u);
    rb_push(&rb, 2u);
    rb_clear(&rb);
    CHECK(rb_is_empty(&rb));
    CHECK(rb_space(&rb) == 4u);
}

static void test_zero_capacity_is_safe(void)
{
    RingBuffer rb;
    uint8_t value = 0u;
    rb_init(&rb, NULL, 0u);
    CHECK(rb_is_empty(&rb) && rb_is_full(&rb));
    CHECK(!rb_push(&rb, 1u));
    CHECK(!rb_pop(&rb, &value));
}

void run_ring_buffer_tests(void)
{
    RUN_TEST(test_new_buffer_is_empty);
    RUN_TEST(test_bytes_come_out_in_order);
    RUN_TEST(test_full_buffer_rejects_push);
    RUN_TEST(test_pop_from_empty_fails);
    RUN_TEST(test_indexes_wrap_around);
    RUN_TEST(test_clear_empties_the_buffer);
    RUN_TEST(test_zero_capacity_is_safe);
}
