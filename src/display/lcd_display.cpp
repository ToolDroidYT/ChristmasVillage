#include "display/lcd_display.h"

#include <LiquidCrystal_I2C.h>
#include <Wire.h>

namespace
{
const uint8_t lcdColumns = 16;
const uint8_t lcdRows = 2;

LiquidCrystal_I2C *lcd = nullptr;
bool lastDark = false;
bool hasRendered = false;

uint8_t findLcdAddress()
{
    uint8_t firstAddress = 0;

    Serial.println(F("Scanning I2C bus (SDA=A4, SCL=A5)..."));
    for (uint8_t address = 1; address < 127; address++)
    {
        Wire.beginTransmission(address);
        if (Wire.endTransmission() != 0)
        {
            continue;
        }

        Serial.print(F("I2C device at 0x"));
        if (address < 0x10)
        {
            Serial.print('0');
        }
        Serial.println(address, HEX);

        // Prefer a DFR0063 address if multiple I2C devices are connected.
        if (address >= 0x20 && address <= 0x27)
        {
            return address;
        }
        if (firstAddress == 0)
        {
            firstAddress = address;
        }
    }

    return firstAddress;
}

void printPaddedLine(uint8_t row, const char *text)
{
    lcd->setCursor(0, row);
    uint8_t column = 0;
    while (column < lcdColumns && text[column] != '\0')
    {
        lcd->print(text[column]);
        column++;
    }
    while (column < lcdColumns)
    {
        lcd->print(' ');
        column++;
    }
}
} // namespace

void LcdDisplay::begin()
{
    Wire.begin();
    const uint8_t lcdAddress = findLcdAddress();
    if (lcdAddress == 0)
    {
        Serial.println(F("No I2C device found; LCD not initialized."));
        Serial.println(F("Check VCC=5V, GND, SDA=A4, and SCL=A5."));
        return;
    }

    lcd = new LiquidCrystal_I2C(lcdAddress, lcdColumns, lcdRows);
    lcd->init();
    lcd->backlight();
    lcd->clear();
    Serial.print(F("LCD initialized at 0x"));
    if (lcdAddress < 0x10)
    {
        Serial.print('0');
    }
    Serial.println(lcdAddress, HEX);

    setNightText();
    lastDark = false;
    hasRendered = true;
}

void LcdDisplay::setNightText()
{
    printPaddedLine(0, "X-Mas    (^o^)");
    printPaddedLine(1, "Hamster Village!");
}

void LcdDisplay::update(bool dark)
{
    if (lcd == nullptr)
    {
        return;
    }
    if (hasRendered && dark == lastDark)
    {
        return;
    }

    if (dark)
    {
        lcd->backlight();
        setNightText();
    }
    else
    {
        lcd->noBacklight();
        printPaddedLine(0, "");
        printPaddedLine(1, "");
    }

    lastDark = dark;
    hasRendered = true;
}
