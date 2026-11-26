#pragma once

#include <Arduino.h>

namespace LightSensor
{
void begin();
bool isDark(uint32_t now);
} // namespace LightSensor
