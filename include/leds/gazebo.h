#pragma once

#include <stdint.h>

namespace Gazebo
{
void begin();
void setEnabled(bool enabled, uint32_t now);
void update(uint32_t now);
} // namespace Gazebo
