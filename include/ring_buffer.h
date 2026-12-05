#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Fixed-size byte FIFO (ring buffer).
 *
 * The caller provides the storage array, so no dynamic memory is used.
 * This is the usual pattern on microcontrollers, e.g. to buffer bytes
 * received from a UART interrupt until the main loop processes them.
 */
typedef struct {
    uint8_t *buffer;  /* storage provided by the caller */
    size_t capacity;  /* size of the storage in bytes */
    size_t head;      /* index of the next write */
    size_t tail;      /* index of the next read */
    size_t count;     /* number of bytes currently stored */
} RingBuffer;

void   rb_init(RingBuffer *rb, uint8_t *storage, size_t capacity);
bool   rb_push(RingBuffer *rb, uint8_t byte);  /* false if the buffer is full */
bool   rb_pop(RingBuffer *rb, uint8_t *byte);  /* false if the buffer is empty */
size_t rb_count(const RingBuffer *rb);
size_t rb_space(const RingBuffer *rb);
bool   rb_is_empty(const RingBuffer *rb);
bool   rb_is_full(const RingBuffer *rb);
void   rb_clear(RingBuffer *rb);

#endif /* RING_BUFFER_H */
