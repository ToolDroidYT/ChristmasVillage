#pragma once
#include <stdint.h>
namespace Leds {
enum class GazeboMode : uint8_t {
    SteadyOn,
    Blinking,
    AlternatingColors,
    RandomPairs,
};

void begin();
void update(uint32_t now, bool dark);
}
