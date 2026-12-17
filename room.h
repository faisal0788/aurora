#pragma once
#include <stdint.h>
int roomEnabled(void);
unsigned roomStatus(void);
void roomCheck(uint32_t tick, uint64_t digest);
