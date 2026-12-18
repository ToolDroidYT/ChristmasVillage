#pragma once
#include <stdint.h>
namespace Leds
{
void begin();
void update(uint32_t now, bool dark);
} // namespace Leds
