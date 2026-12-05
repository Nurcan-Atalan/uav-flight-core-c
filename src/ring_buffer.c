#include "ring_buffer.h"

void rb_init(RingBuffer *rb, uint8_t *storage, size_t capacity)
{
    rb->buffer = storage;
    rb->capacity = capacity;
    rb->head = 0u;
    rb->tail = 0u;
    rb->count = 0u;
}

bool rb_push(RingBuffer *rb, uint8_t byte)
{
    if (rb == NULL || rb->count == rb->capacity) {
        return false;
    }
    rb->buffer[rb->head] = byte;
    rb->head = (rb->head + 1u) % rb->capacity;
    rb->count++;
    return true;
}

bool rb_pop(RingBuffer *rb, uint8_t *byte)
{
    if (rb == NULL || byte == NULL || rb->count == 0u) {
        return false;
    }
    *byte = rb->buffer[rb->tail];
    rb->tail = (rb->tail + 1u) % rb->capacity;
    rb->count--;
    return true;
}

size_t rb_count(const RingBuffer *rb)
{
    return rb->count;
}

size_t rb_space(const RingBuffer *rb)
{
    return rb->capacity - rb->count;
}

bool rb_is_empty(const RingBuffer *rb)
{
    return rb->count == 0u;
}

bool rb_is_full(const RingBuffer *rb)
{
    return rb->count == rb->capacity;
}

void rb_clear(RingBuffer *rb)
{
    rb->head = 0u;
    rb->tail = 0u;
    rb->count = 0u;
}
