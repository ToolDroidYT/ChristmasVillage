# Christmas melody MIDI source files

These single-line MIDI arrangements are from the MIDI Player Online Christmas
collection. The matching source pages and downloadable MIDI files are linked
below:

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

Connect the passive buzzer between Arduino pin 8 and GND. The firmware plays
the songs in the order above and repeats the queue indefinitely.
