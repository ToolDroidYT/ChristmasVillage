#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Character LCD size: change to 20, 4 for a 20x4 module.
#define LCD_COLS 16
#define LCD_ROWS 2

// I2C backpack address is usually 0x27 or 0x3F.
#define LCD_ADDR_DEFAULT 0x27
#define LCD_ADDR_ALT 0x3F

LiquidCrystal_I2C *lcd = nullptr;

void printHex(uint8_t value)
{
    if (value < 0x10)
    {
        Serial.print('0');
    }
    Serial.print(value, HEX);
}

// Probe the bus and pick the LCD address (prefers the common 0x27/0x3F).
uint8_t findLcdAddress()
{
    uint8_t preferred = 0;
    uint8_t first = 0;

    Serial.println(F("Scanning I2C bus (SDA=A4, SCL=A5)..."));
    for (uint8_t addr = 1; addr < 127; addr++)
    {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() != 0)
        {
            continue;
        }

        Serial.print(F("  device at 0x"));
        printHex(addr);
        Serial.println();

        if (addr == LCD_ADDR_DEFAULT || addr == LCD_ADDR_ALT)
        {
            preferred = addr;
        }
        if (first == 0)
        {
            first = addr;
        }
    }

    if (preferred != 0)
    {
        return preferred;
    }
    if (first != 0)
    {
        Serial.println(F("No LCD at 0x27/0x3F, using first device found."));
    }
    return first;
}

void showSplash()
{
    lcd->clear();
    lcd->setCursor(0, 0);
    lcd->print(F("Merry Christmas"));
    lcd->setCursor(4, 1);
    lcd->print(F("Village"));
}

void setup()
{
    Serial.begin(9600);

    Wire.begin();
    uint8_t address = findLcdAddress();

    if (address == 0)
    {
        Serial.println(F("No I2C device found. Check:"));
        Serial.println(F("  GND -> GND"));
        Serial.println(F("  VCC -> 5V"));
        Serial.println(F("  SDA -> A4"));
        Serial.println(F("  SCL -> A5"));
        return;
    }

    lcd = new LiquidCrystal_I2C(address, LCD_COLS, LCD_ROWS);
    lcd->init();
    lcd->backlight();
    showSplash();

    Serial.print(F("LCD ready at 0x"));
    printHex(address);
    Serial.println();
}

void loop()
{
}
