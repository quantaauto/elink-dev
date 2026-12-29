/* The 12 V of the car, in millivolts; 0 when it cannot be read (for example on USB power only). */
#pragma once

#include <stdint.h>

void vbat_init(void);
uint32_t vbat_read_mv(void);
