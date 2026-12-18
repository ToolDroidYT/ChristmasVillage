#pragma once

#include <Arduino.h>

namespace LcdDisplay
{
void begin();
void setNightText();
void update(bool dark);
} // namespace LcdDisplay
