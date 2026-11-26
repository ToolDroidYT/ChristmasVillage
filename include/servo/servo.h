#pragma once

#include <Arduino.h>

namespace ServoController
{
void begin();
void update(uint32_t now);
} // namespace ServoController
