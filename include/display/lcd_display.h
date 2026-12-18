#pragma once

#include <Arduino.h>

namespace LcdDisplay
{
void begin();
void update(uint32_t now, bool dark);
} // namespace LcdDisplay
