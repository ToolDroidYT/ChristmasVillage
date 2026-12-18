# 16×2 I2C LCD

Connect LCD VCC to Uno 5V, GND to GND, SDA to A4, and SCL to A5. The firmware scans the I2C bus at startup and prints responding addresses at 9600 baud. It prefers the first address in `0x20`–`0x27`; otherwise it uses the first responding device. If no device responds, it skips LCD initialization while the rest of the village continues running.

At night, the backlight turns on and the first line displays an animated `X-Mas` face (updated every 500 ms); the second line reads `Hamster Village!`. During the day, both lines are cleared and the backlight turns off. The module is configured for 16 columns and 2 rows. For the full connection and bring-up notes, see [the wiring guide](../../docs/WIRING.md).
