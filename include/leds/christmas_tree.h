#pragma once

#include <stdint.h>

namespace ChristmasTree
{
void begin();
void setEnabled(bool enabled, uint32_t now);
void update(uint32_t now);
} // namespace ChristmasTree
