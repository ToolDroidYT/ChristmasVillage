#pragma once

#include <stdint.h>

namespace House
{
void begin();
void setOn(bool on);
void setPowerMask(uint8_t mask);
uint8_t getPowerMask();
} // namespace House
