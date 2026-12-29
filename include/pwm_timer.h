#pragma once
#include <stdint.h>

#define MODE_US 0
#define MODE_MS 1

void delay(uint32_t mode, uint32_t duration);