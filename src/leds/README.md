# Village LED controller

The 11 active-HIGH output channels connect directly to Uno pins: house D12/D11, gazebo D10/D7/D6/D5, and tree D4/D3/D2/A1/A2. There is no 74HC595. See [the wiring guide](../../docs/WIRING.md) for the LED count on each channel, resistor placement, power limits, and the remaining module pins.

`leds.cpp` coordinates day/night transitions. When darkness is detected, it flickers channels on in order: house, gazebo, then tree. Daylight reverses that order. Transitions take about 2.7 seconds; a change in light during a transition starts from the current output state. Once the night transition finishes, house channels remain on. Gazebo channels cycle through steady, chase, alternating, and random-pair patterns; tree channels cycle through steady, blink, spiral, and random patterns. Pattern timing starts after the power-up transition.

The LED groups are implemented in `house.cpp`, `gazebo.cpp`, and `christmas_tree.cpp`. Each channel switches all its attached LED branches together. Every LED branch requires its own series resistor; the intended LED counts do not establish that a direct GPIO connection is within the Uno's electrical limits.
