#include <Arduino.h>
#include <avr/pgmspace.h>
#include <string.h>

#include "christmas_melodies.h"

// Connect a passive buzzer between this pin and GND.
const uint8_t buzzerPin = 8;

static uint8_t songIndex = 0;
static uint16_t noteIndex = 0;
static uint32_t noteDeadline = 0;
static bool noteActive = false;
static bool inNoteGap = false;

static uint16_t currentSongNoteCount()
{
    return pgm_read_word(&CHRISTMAS_SONGS[songIndex].noteCount);
}

static const ChristmasMelodyNote *currentSongNotes()
{
    return reinterpret_cast<const ChristmasMelodyNote *>(
        pgm_read_word(&CHRISTMAS_SONGS[songIndex].notes));
}

static void startNote(uint32_t now)
{
    if (noteIndex >= currentSongNoteCount())
    {
        songIndex = (songIndex + 1) % CHRISTMAS_SONG_COUNT;
        noteIndex = 0;
    }

    const ChristmasMelodyNote *notes = currentSongNotes();
    ChristmasMelodyNote note;
    memcpy_P(&note, &notes[noteIndex], sizeof(note));

    if (note.frequency == 0)
    {
        noTone(buzzerPin);
    }
    else
    {
        tone(buzzerPin, note.frequency);
    }

    noteDeadline = now + note.duration;
    noteActive = true;
    inNoteGap = false;
}

static void updateBuzzer(uint32_t now)
{
    if (!noteActive)
    {
        startNote(now);
        return;
    }
    if (static_cast<int32_t>(now - noteDeadline) < 0)
    {
        return;
    }

    const ChristmasMelodyNote *notes = currentSongNotes();
    ChristmasMelodyNote note;
    memcpy_P(&note, &notes[noteIndex], sizeof(note));

    if (!inNoteGap)
    {
        noTone(buzzerPin);
        if (note.gap > 0)
        {
            noteDeadline += note.gap;
            inNoteGap = true;
            return;
        }
    }

    noteIndex++;
    noteActive = false;
}

void setup()
{
    pinMode(buzzerPin, OUTPUT);
    noTone(buzzerPin);
}

void loop()
{
    updateBuzzer(millis());
}
