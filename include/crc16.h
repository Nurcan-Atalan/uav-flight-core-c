#ifndef CRC16_H
#define CRC16_H

#include <stddef.h>
#include <stdint.h>

/*
 * CRC-16/CCITT-FALSE: polynomial 0x1021, initial value 0xFFFF,
 * no input/output reflection, no final XOR.
 * Check value: crc16_ccitt("123456789", 9) == 0x29B1.
 */
#define CRC16_INIT 0xFFFFu

/* Update a running CRC with one byte (start with CRC16_INIT). */
uint16_t crc16_update(uint16_t crc, uint8_t byte);

/* CRC of a whole buffer. */
uint16_t crc16_ccitt(const uint8_t *data, size_t length);

#endif /* CRC16_H */
