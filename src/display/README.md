# DFR0063 LCD

The 16x2 DFR0063 display uses I2C on the Uno:

| DFR0063 | Arduino Uno |
| ------- | ----------- |
| VCC     | 5V          |
| GND     | GND         |
| SDA     | A4 (SDA)    |
| SCL     | A5 (SCL)    |

At startup, the firmware scans the I2C bus and prefers addresses `0x20`–`0x27`,
the DFR0063 range. It prints detected addresses and the selected LCD address to
the serial monitor at 9600 baud. The factory address is `0x20` (all address
jumpers connected).

The display shows the project name and whether the light sensor has enabled
night mode.
