# Christmas melody MIDI source files

The bundled MIDI files were downloaded from the MIDI Player Online Christmas
collection. Source links for each arrangement are below. These files are
inputs to the melody generator, not recordings played by the Uno.

| Song                          | MIDI file                                                                                 |
| ----------------------------- | ----------------------------------------------------------------------------------------- |
| Jingle Bells                  | [melody.mid](https://midiplayeronline.com/songs/jingle-bells/melody.mid)                  |
| We Wish You a Merry Christmas | [melody.mid](https://midiplayeronline.com/songs/we-wish-you-a-merry-christmas/melody.mid) |
| Carol of the Bells            | [melody.mid](https://midiplayeronline.com/songs/carol-of-the-bells/melody.mid)            |
| Deck the Halls                | [melody.mid](https://midiplayeronline.com/songs/deck-the-halls/melody.mid)                |

Regenerate `include/buzzer/christmas_melodies.h` after changing a MIDI file with:

```sh
python3 tools/build_christmas_melodies.py
pio run -e uno
```

The generator uses Python 3 standard-library modules only. It selects the most
populated MIDI note channel from each file and writes monophonic note data to
flash memory (`PROGMEM`). The firmware plays the four arrangements in the order
above, then repeats. Note durations and gaps are divided by the playback speed
multiplier in `src/buzzer/buzzer.cpp` (currently 1.75). Connect a passive buzzer
between Uno D8 and GND; playback pauses while the light sensor reports day.

The source links establish provenance, not redistribution permission. The
project's MIT license does not cover these MIDI files or the melody note data
generated from them in `include/buzzer/christmas_melodies.h`. Check each MIDI
file's terms before making a public release.
