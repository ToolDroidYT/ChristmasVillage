#!/usr/bin/env python3
"""Build a monophonic buzzer melody from a MIDI, aligned to TTML lyric words.

The TTML file contains lyric timing but no pitches. This script takes a MIDI
whose lyric events match the same song, aligns the MIDI words to the TTML
words, time-warps the chosen MIDI channel onto the TTML timeline, and writes
a PROGMEM note table for the Arduino.

Usage:
    python3 tools/midi2melody.py lyrics.ttml song.mid include/melody.h \
        --channel 3 --transpose 12

For MIDI files without embedded lyric events, pass --linear to map the
selected channel's note span onto the TTML lyric span.
"""

import argparse
import bisect
import difflib
import re
import struct
import sys
import xml.etree.ElementTree as ET

TTML_NS = {"tt": "http://www.w3.org/ns/ttml"}

CHAR_MAP = {
    "\u2018": "'",
    "\u2019": "'",
    "\u201c": '"',
    "\u201d": '"',
    "\u2013": "-",
    "\u2014": "-",
    "\u2026": "...",
    "\u00a0": " ",
}


def parse_ttml_time(value):
    parts = value.strip().split(":")
    if len(parts) == 1:
        seconds = float(parts[0])
    elif len(parts) == 2:
        seconds = int(parts[0]) * 60 + float(parts[1])
    elif len(parts) == 3:
        seconds = int(parts[0]) * 3600 + int(parts[1]) * 60 + float(parts[2])
    else:
        raise ValueError(f"Unsupported TTML time: {value!r}")
    return seconds


def clean_text(value):
    value = "".join(CHAR_MAP.get(ch, ch) for ch in value)
    return " ".join(value.split())


def normalize_word(value):
    value = value.lower().replace("\u2019", "'")
    value = re.sub(r"[^a-z0-9']", "", value)
    return value.replace("'", "")


def word_similarity(left, right):
    if left == right:
        return 2.0
    if not left or not right:
        return -1.0
    if difflib.SequenceMatcher(None, left, right).ratio() >= 0.82:
        return 1.5
    return -1.0


def read_vlq(data, pos):
    value = 0
    while True:
        byte = data[pos]
        pos += 1
        value = (value << 7) | (byte & 0x7F)
        if not byte & 0x80:
            return value, pos


def parse_midi(path):
    data = open(path, "rb").read()
    if data[:4] != b"MThd":
        raise ValueError("Not a Standard MIDI file")

    header_len = struct.unpack(">I", data[4:8])[0]
    fmt, track_count, division = struct.unpack(">HHH", data[8:14])
    if division & 0x8000:
        raise ValueError("SMPTE time division is not supported")
    pos = 8 + header_len

    tempo_events = []
    lyric_chunks = []
    raw_notes = []

    for _ in range(track_count):
        if data[pos : pos + 4] != b"MTrk":
            raise ValueError("Missing MIDI track header")
        track_len = struct.unpack(">I", data[pos + 4 : pos + 8])[0]
        pos += 8
        end = pos + track_len
        tick = 0
        running_status = 0
        active = {}

        while pos < end:
            delta, pos = read_vlq(data, pos)
            tick += delta
            status = data[pos]
            if status < 0x80:
                status = running_status
            else:
                pos += 1

            if status == 0xFF:
                meta_type = data[pos]
                pos += 1
                length, pos = read_vlq(data, pos)
                payload = data[pos : pos + length]
                pos += length
                if meta_type == 0x51:
                    tempo_events.append((tick, int.from_bytes(payload, "big")))
                elif meta_type == 0x05:
                    lyric_chunks.append((tick, payload.decode("utf-8", errors="replace")))
                continue

            if status in (0xF0, 0xF7):
                length, pos = read_vlq(data, pos)
                pos += length
                continue

            running_status = status
            event_type = status & 0xF0
            channel = status & 0x0F

            if event_type in (0xC0, 0xD0):
                pos += 1
                continue

            first = data[pos]
            second = data[pos + 1]
            pos += 2

            if event_type == 0x90 and second > 0:
                active.setdefault((channel, first), []).append(tick)
            elif event_type == 0x80 or (event_type == 0x90 and second == 0):
                starts = active.get((channel, first))
                if starts:
                    raw_notes.append((starts.pop(0), tick, first, channel))

        pos = end

    tempo_events.sort()
    if not tempo_events:
        tempo_events = [(0, 500000)]

    def ticks_to_seconds(tick):
        seconds = 0.0
        last_tick = 0
        tempo = 500000
        for event_tick, event_tempo in tempo_events:
            if event_tick >= tick:
                break
            seconds += (event_tick - last_tick) / division * tempo / 1_000_000
            last_tick = event_tick
            tempo = event_tempo
        seconds += (tick - last_tick) / division * tempo / 1_000_000
        return seconds

    return fmt, division, tempo_events, lyric_chunks, raw_notes, ticks_to_seconds


def ttml_words(path):
    root = ET.parse(path).getroot()
    words = []
    for paragraph in root.findall(".//tt:p", TTML_NS):
        for span in paragraph.findall("tt:span", TTML_NS):
            begin = span.get("begin")
            if begin is None:
                continue
            text = clean_text("".join(span.itertext()))
            if text:
                end = span.get("end")
                words.append(
                    (
                        parse_ttml_time(begin),
                        text,
                        parse_ttml_time(end) if end is not None else None,
                    )
                )
    return words


def midi_lyric_words(lyric_chunks, ticks_to_seconds):
    text = ""
    char_times = []

    for tick, chunk in lyric_chunks:
        for char in chunk.replace("\r", " ").replace("\n", " "):
            text += char
            char_times.append(ticks_to_seconds(tick))

    start = text.lower().find("we're")
    if start < 0:
        start = 0

    words = []
    for match in re.finditer(r"[A-Za-z0-9']+", text[start:]):
        index = start + match.start()
        words.append((char_times[index], match.group(0)))
    return words


def align_words(midi_words, ttml):
    """Needleman-Wunsch alignment of the MIDI lyric words to TTML words."""
    n, m = len(midi_words), len(ttml)
    negative = -1e9
    score = [[negative] * (m + 1) for _ in range(n + 1)]
    back = [[0] * (m + 1) for _ in range(n + 1)]
    score[0][0] = 0

    for i in range(n + 1):
        for j in range(m + 1):
            if i == 0 and j == 0:
                continue
            best = negative
            direction = 0
            if i > 0 and score[i - 1][j] - 0.6 > best:
                best = score[i - 1][j] - 0.6
                direction = 1
            if j > 0 and score[i][j - 1] - 0.6 > best:
                best = score[i][j - 1] - 0.6
                direction = 2
            if i > 0 and j > 0 and score[i - 1][j - 1] > negative:
                similarity = word_similarity(
                    normalize_word(midi_words[i - 1][1]),
                    normalize_word(ttml[j - 1][1]),
                )
                if score[i - 1][j - 1] + similarity > best:
                    best = score[i - 1][j - 1] + similarity
                    direction = 3
            score[i][j] = best
            back[i][j] = direction

    pairs = []
    i, j = n, m
    while i > 0 or j > 0:
        direction = back[i][j]
        if direction == 3:
            pairs.append((i - 1, j - 1))
            i -= 1
            j -= 1
        elif direction == 1:
            i -= 1
        else:
            j -= 1
    pairs.reverse()
    return [(midi_words[i][0], ttml[j][0]) for i, j in pairs]


def build_mapping(anchors):
    anchors = sorted(anchors)
    source = [a for a, _ in anchors]
    target = [b for _, b in anchors]

    def warp(time):
        if time <= source[0]:
            return target[0] + (time - source[0])
        if time >= source[-1]:
            return target[-1] + (time - source[-1])
        index = bisect.bisect_right(source, time) - 1
        source_span = source[index + 1] - source[index]
        if source_span <= 0:
            return target[index]
        ratio = (time - source[index]) / source_span
        return target[index] + ratio * (target[index + 1] - target[index])

    return warp


def c_array(notes):
    lines = []
    for index, (start, duration, frequency) in enumerate(notes):
        lines.append(f"    {{{start}, {duration}, {frequency}}}, // {index}")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ttml", help="word-timed TTML file")
    parser.add_argument("midi", help="MIDI file with matching lyric events")
    parser.add_argument("output", nargs="?", default="include/melody.h")
    parser.add_argument("--channel", type=int, default=3, help="MIDI channel (0-15)")
    parser.add_argument(
        "--transpose", type=int, default=12, help="semitones to transpose"
    )
    parser.add_argument(
        "--linear",
        action="store_true",
        help="linearly fit the selected channel when MIDI has no lyric events",
    )
    args = parser.parse_args()

    _, _, _, lyric_chunks, raw_notes, ticks_to_seconds = parse_midi(args.midi)
    ttml = ttml_words(args.ttml)
    midi_words = midi_lyric_words(lyric_chunks, ticks_to_seconds)
    if not ttml:
        sys.exit("No timed words found in TTML")

    selected_notes = [note for note in raw_notes if note[3] == args.channel]
    if not selected_notes:
        sys.exit(f"No notes found on MIDI channel {args.channel}")

    if midi_words:
        anchors = align_words(midi_words, ttml)
        if len(anchors) < 10:
            sys.exit("Could not align MIDI lyrics to TTML words")
        warp = build_mapping(anchors)
        alignment_description = (
            f"Aligned {len(anchors)} MIDI lyric words to TTML words"
        )
    elif args.linear:
        source_start = min(ticks_to_seconds(note[0]) for note in selected_notes)
        source_end = max(ticks_to_seconds(note[1]) for note in selected_notes)
        target_start = ttml[0][0]
        target_end = max(
            (word[2] if word[2] is not None else word[0]) for word in ttml
        )
        if source_end <= source_start:
            sys.exit("Selected MIDI channel has no usable duration")
        scale = (target_end - target_start) / (source_end - source_start)

        def warp(time):
            return target_start + (time - source_start) * scale

        alignment_description = (
            f"Linearly mapped channel {args.channel} "
            f"({source_start:.2f}-{source_end:.2f}s) onto TTML span"
        )
    else:
        sys.exit("MIDI has no lyric events; pass --linear to map by duration")

    notes = []
    for start_tick, end_tick, pitch, _ in selected_notes:
        start = warp(ticks_to_seconds(start_tick))
        end = warp(ticks_to_seconds(end_tick))
        if end <= start:
            continue
        frequency = int(round(440.0 * 2.0 ** ((pitch + args.transpose - 69) / 12.0)))
        if not 1 <= frequency <= 65535:
            continue
        notes.append(
            (
                int(round(start * 1000)),
                max(20, int(round((end - start) * 1000))),
                frequency,
            )
        )

    notes.sort()
    if not notes:
        sys.exit(f"No notes found on MIDI channel {args.channel}")

    first_ms = ttml[0][0] * 1000
    last_ms = ttml[-1][0] * 1000
    notes = [note for note in notes if note[0] + note[1] >= first_ms]
    if not notes:
        sys.exit("No melody notes overlap the TTML lyric range")

    last_end = max(start + duration for start, duration, _ in notes)
    header = []
    header.append("// Generated by tools/midi2melody.py. Do not edit manually.")
    header.append(f"// TTML: {args.ttml}")
    header.append(f"// MIDI: {args.midi} (channel {args.channel})")
    header.append(f"// Notes: {len(notes)}, transposed {args.transpose} semitones")
    header.append("")
    header.append("#pragma once")
    header.append("")
    header.append("#include <stdint.h>")
    header.append("#include <avr/pgmspace.h>")
    header.append("")
    header.append("struct MelodyNote")
    header.append("{")
    header.append("    uint32_t start;     // ms")
    header.append("    uint16_t duration;  // ms")
    header.append("    uint16_t frequency; // Hz")
    header.append("};")
    header.append("")
    header.append(f"#define MELODY_NOTE_COUNT {len(notes)}")
    header.append(f"#define MELODY_FIRST_MS {notes[0][0]}")
    header.append(f"#define MELODY_LAST_END_MS {last_end}")
    header.append("")
    header.append("static const MelodyNote MELODY[] PROGMEM = {")
    header.append(c_array(notes))
    header.append("};")
    header.append("")

    with open(args.output, "w", encoding="ascii") as handle:
        handle.write("\n".join(header))

    print(
        f"Wrote {len(notes)} notes ({notes[0][0] / 1000:.2f}s - "
        f"{last_end / 1000:.2f}s) to {args.output}"
    )
    print(alignment_description)


if __name__ == "__main__":
    main()
