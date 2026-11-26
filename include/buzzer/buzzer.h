#pragma once

#include <Arduino.h>

// Non-blocking playback controls for the queued Christmas buzzer melodies.
namespace Buzzer
{
void begin();
void update(uint32_t now, bool enabled);
} // namespace Buzzer
