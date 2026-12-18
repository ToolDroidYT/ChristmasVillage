#pragma once

#include <stdint.h>

namespace Gazebo
{
void begin();
void setEnabled(bool enabled, uint32_t now);
void setPowerMask(uint8_t mask);
uint8_t getPowerMask();
void update(uint32_t now);
} // namespace Gazebo
