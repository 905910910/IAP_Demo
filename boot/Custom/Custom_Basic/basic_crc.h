#ifndef BASIC_CRC_H
#define BASIC_CRC_H
#include "stdint.h"

uint16_t crc16_ccitt_false(const uint8_t *data, uint32_t length);

#endif
