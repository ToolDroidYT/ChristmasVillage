#include "buzzer/buzzer.h"

#include <avr/pgmspace.h>
#include <string.h>

#include "buzzer/christmas_melodies.h"

namespace
{
// Connect the passive buzzer between this pin and GND.
const uint8_t buzzerPin = 8;
// Playback speed multiplier: 1.0 is the original tempo, 1.5 is 50% faster.
const float playbackSpeedMultiplier = 1.75f;

uint8_t songIndex = 0;
uint16_t noteIndex = 0;
uint32_t noteDeadline = 0;
bool noteActive = false;
bool inNoteGap = false;
bool paused = false;
uint32_t pausedAt = 0;

uint16_t scaledDuration(uint16_t duration)
{
    return static_cast<uint16_t>(duration / playbackSpeedMultiplier);
}

uint16_t currentSongNoteCount()
{
    return pgm_read_word(&CHRISTMAS_SONGS[songIndex].noteCount);
}

const ChristmasMelodyNote *currentSongNotes()
{
    return reinterpret_cast<const ChristmasMelodyNote *>(
        pgm_read_word(&CHRISTMAS_SONGS[songIndex].notes));
}

void startNote(uint32_t now)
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

    noteDeadline = now + scaledDuration(note.duration);
    noteActive = true;
    inNoteGap = false;
}
} // namespace
//? Comment from dev: Lol. thank god you added a "// namespace" comment.
//? Was gonna question why there's an extra closing brace.

void Buzzer::begin()
{
    pinMode(buzzerPin, OUTPUT);
    noTone(buzzerPin);
}

void Buzzer::update(uint32_t now, bool enabled)
{
    if (!enabled)
    {
        if (!paused)
        {
            noTone(buzzerPin);
            paused = true;
            pausedAt = now;
        }
        return;
    }

    if (paused)
    {
        noteDeadline += now - pausedAt;
        paused = false;

        if (noteActive && !inNoteGap)
        {
            const ChristmasMelodyNote *notes = currentSongNotes();
            ChristmasMelodyNote note;
            memcpy_P(&note, &notes[noteIndex], sizeof(note));
            if (note.frequency > 0)
            {
                tone(buzzerPin, note.frequency);
            }
        }
        return;
    }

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
            noteDeadline += scaledDuration(note.gap);
            inNoteGap = true;
            return;
        }
    }

    noteIndex++;
    noteActive = false;
}
