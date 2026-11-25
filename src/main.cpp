#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ctype.h>
#include <avr/pgmspace.h>

// ---------------------------------------------------------------------------
// Hardcoded song selection.
//
// Change SELECTED_SONG to SONG_ALL_STARS or SONG_NEVER_GONNA, then rebuild
// and upload. "All Star" currently has lyric timings only, so its buzzer
// melody is disabled.
// ---------------------------------------------------------------------------
#define SONG_NEVER_GONNA 0
#define SONG_ALL_STARS 1

#ifndef SELECTED_SONG
#define SELECTED_SONG SONG_ALL_STARS
#endif

#if SELECTED_SONG == SONG_ALL_STARS
#include "lyrics_all_stars.h"
#define SONG_START_MS LYRICS_FIRST_MS
#define SONG_HAS_MELODY 0
#else
#include "lyrics.h"
#include "melody.h"
// "Never Gonna Give You Up": start 20 s in, at the first lyric (19.733 s).
#define SONG_START_MS 20000
#define SONG_HAS_MELODY 1
#endif

// Passive buzzer: connect the other terminal to GND.
#define PIN_BUZZER 8

// Character LCD size: change to 20, 4 for a 20x4 module.
#define LCD_COLS 16
#define LCD_ROWS 2

// I2C backpack address is usually 0x27 or 0x3F.
#define LCD_ADDR_DEFAULT 0x27
#define LCD_ADDR_ALT 0x3F

// Keep the last line on screen for a moment before restarting.
#define LOOP_HOLD_MS 2000
#define LOOP_END_MS (LYRICS_LAST_END_MS + LOOP_HOLD_MS)

LiquidCrystal_I2C *lcd = nullptr;

static uint32_t loopStartMs = 0;
static uint8_t loadedLine = 0xFF;
static uint8_t lineWordCount = 0;
static const uint32_t *lineWordStarts = nullptr;
static char lineText[LYRICS_MAX_TEXT + 1];
static uint8_t wordRow[LYRICS_MAX_WORDS];
static uint8_t wordCol[LYRICS_MAX_WORDS];
static uint8_t lineRowCount = 0;
static char display[LCD_ROWS][LCD_COLS];
static char shown[LCD_ROWS][LCD_COLS];
#if SONG_HAS_MELODY
static int16_t activeMelodyNote = -1;
#endif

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

// Character offset of a word in lineText (words are separated by one space).
uint8_t wordOffset(uint8_t wordIndex)
{
    uint8_t offset = 0;
    for (uint8_t word = 0; word < wordIndex; word++)
    {
        while (lineText[offset] != '\0' && lineText[offset] != ' ')
        {
            offset++;
        }
        while (lineText[offset] == ' ')
        {
            offset++;
        }
    }
    return offset;
}

uint8_t wordLength(uint8_t wordIndex)
{
    uint8_t start = wordOffset(wordIndex);
    uint8_t end = start;
    while (lineText[end] != '\0' && lineText[end] != ' ')
    {
        end++;
    }
    return end - start;
}

// Word-wrap the current line into rows, remembering each word's position.
void layoutLine()
{
    uint8_t row = 0;
    uint8_t col = 0;

    for (uint8_t word = 0; word < lineWordCount; word++)
    {
        uint8_t length = wordLength(word);
        if (col > 0 && col + 1 + length > LCD_COLS)
        {
            row++;
            col = 0;
        }
        if (col > 0)
        {
            col++;
        }

        wordRow[word] = row;
        wordCol[word] = col;
        col += length;
    }

    lineRowCount = (lineWordCount > 0) ? wordRow[lineWordCount - 1] + 1 : 0;
}

void buildDisplay(uint8_t topRow, int16_t highlightedWord)
{
    memset(display, ' ', sizeof(display));

    for (uint8_t word = 0; word < lineWordCount; word++)
    {
        int16_t row = (int16_t)wordRow[word] - topRow;
        if (row < 0 || row >= LCD_ROWS)
        {
            continue;
        }

        uint8_t offset = wordOffset(word);
        uint8_t length = wordLength(word);
        uint8_t col = wordCol[word];
        for (uint8_t i = 0; i < length && col + i < LCD_COLS; i++)
        {
            char c = lineText[offset + i];
            if ((int16_t)word == highlightedWord)
            {
                c = toupper((unsigned char)c);
            }
            display[row][col + i] = c;
        }
    }
}

void drawDisplay()
{
    if (memcmp(display, shown, sizeof(display)) == 0)
    {
        return;
    }

    for (uint8_t row = 0; row < LCD_ROWS; row++)
    {
        lcd->setCursor(0, row);
        for (uint8_t col = 0; col < LCD_COLS; col++)
        {
            lcd->write((uint8_t)display[row][col]);
        }
    }
    memcpy(shown, display, sizeof(display));
}

// Write the current word in uppercase as a karaoke-style highlight.
void displayLyrics(uint32_t songMs)
{
    int8_t lineIndex = -1;
    for (uint8_t i = 0; i < LYRICS_COUNT; i++)
    {
        if (songMs >= pgm_read_dword(&LYRICS[i].begin))
        {
            lineIndex = i;
        }
        else
        {
            break;
        }
    }
    if (lineIndex < 0)
    {
        return;
    }

    const LyricLine *line = &LYRICS[lineIndex];
    uint32_t lineEnd = pgm_read_dword(&line->end);

    if (lineIndex != loadedLine)
    {
        const char *text = reinterpret_cast<const char *>(pgm_read_word(&line->text));
        strncpy_P(lineText, text, LYRICS_MAX_TEXT);
        lineText[LYRICS_MAX_TEXT] = '\0';
        lineWordStarts = reinterpret_cast<const uint32_t *>(pgm_read_word(&line->wordStarts));
        lineWordCount = pgm_read_byte(&line->wordCount);
        layoutLine();
        loadedLine = lineIndex;
    }

    uint32_t firstWordStart = pgm_read_dword(&lineWordStarts[0]);

    // Last word that has started, as long as the line is still active.
    int16_t currentWord = -1;
    if (songMs <= lineEnd)
    {
        for (uint8_t i = 0; i < lineWordCount; i++)
        {
            if (songMs >= pgm_read_dword(&lineWordStarts[i]))
            {
                currentWord = i;
            }
            else
            {
                break;
            }
        }
    }

    // Scroll the two-row viewport so the current word stays visible.
    uint8_t focusRow;
    if (songMs < firstWordStart)
    {
        focusRow = 0;
    }
    else if (currentWord >= 0)
    {
        focusRow = wordRow[currentWord];
    }
    else
    {
        focusRow = lineRowCount - 1;
    }

    uint8_t topRow = (focusRow > 0) ? focusRow - 1 : 0;
    if (topRow + LCD_ROWS > lineRowCount)
    {
        topRow = (lineRowCount > LCD_ROWS) ? lineRowCount - LCD_ROWS : 0;
    }

    buildDisplay(topRow, currentWord);
    drawDisplay();
}

#if SONG_HAS_MELODY
// Play the monophonic melody note for the current song time.
void updateBuzzer(uint32_t songMs)
{
    int16_t active = -1;

    for (uint16_t i = 0; i < MELODY_NOTE_COUNT; i++)
    {
        uint32_t start = pgm_read_dword(&MELODY[i].start);
        if (start > songMs)
        {
            break; // notes are sorted by start time
        }

        uint16_t duration = pgm_read_word(&MELODY[i].duration);
        if (songMs < start + duration)
        {
            active = (int16_t)i;
        }
    }

    if (active == activeMelodyNote)
    {
        return;
    }

    if (active >= 0)
    {
        uint16_t frequency = pgm_read_word(&MELODY[active].frequency);
        tone(PIN_BUZZER, frequency);
    }
    else
    {
        noTone(PIN_BUZZER);
    }
    activeMelodyNote = active;
}
#endif

void setup()
{
    Serial.begin(9600);

#if SELECTED_SONG == SONG_ALL_STARS
    Serial.println(F("Song: All Star (buzzer disabled)"));
#else
    Serial.println(F("Song: Never Gonna Give You Up"));
#endif

#if SONG_HAS_MELODY
    pinMode(PIN_BUZZER, OUTPUT);
    noTone(PIN_BUZZER);
#endif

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
    lcd->clear();

    Serial.print(F("LCD ready at 0x"));
    printHex(address);
    Serial.println();

    loopStartMs = millis();
}

void loop()
{
    uint32_t now = millis();
    uint32_t songMs = SONG_START_MS + (now - loopStartMs);

    if (songMs >= LOOP_END_MS)
    {
        loopStartMs = now;
        songMs = SONG_START_MS;
    }

    if (lcd != nullptr)
    {
        displayLyrics(songMs);
    }
#if SONG_HAS_MELODY
    updateBuzzer(songMs);
#endif

    static uint32_t lastBlink = 0;
    if (now - lastBlink >= 100)
    {
        lastBlink = now;
    }

    delay(5);
}
