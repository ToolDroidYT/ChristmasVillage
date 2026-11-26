#!/usr/bin/env python3
"""Convert a monophonic MIDI melody to a compact Arduino PROGMEM header.

Usage:
    python3 tools/midi2melody.py song.mid include/jingle_bells.h \
        --channel 0 --transpose 0

Without --ttml, the original MIDI timing is kept. With --ttml, lyric words
are aligned to the MIDI lyric events, or --linear maps the MIDI duration to
the TTML span. The default channel is the most populated note channel.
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
    "\u2018": "'", "\u2019": "'", "\u201c": '"', "\u201d": '"',
    "\u2013": "-", "\u2014": "-", "\u2026": "...", "\u00a0": " ",
}


def parse_ttml_time(value):
    parts = value.strip().split(":")
    if len(parts) == 1:
        return float(parts[0])
    if len(parts) == 2:
        return int(parts[0]) * 60 + float(parts[1])
    if len(parts) == 3:
        return int(parts[0]) * 3600 + int(parts[1]) * 60 + float(parts[2])
    raise ValueError(f"Unsupported TTML time: {value!r}")


def clean_text(value):
    return " ".join("".join(CHAR_MAP.get(ch, ch) for ch in value).split())


def normalize_word(value):
    return re.sub(r"[^a-z0-9']", "", value.lower()).replace("'", "")


def word_similarity(left, right):
    if left == right:
        return 2.0
    if not left or not right:
        return -1.0
    return 1.5 if difflib.SequenceMatcher(None, left, right).ratio() >= 0.82 else -1.0


def read_vlq(data, pos, end):
    value = 0
    while pos < end:
        byte = data[pos]
        pos += 1
        value = (value << 7) | (byte & 0x7F)
        if not byte & 0x80:
            return value, pos
    raise ValueError("Truncated MIDI variable-length quantity")


def parse_midi(path):
    with open(path, "rb") as source:
        data = source.read()
    if data[:4] != b"MThd" or len(data) < 14:
        raise ValueError("Not a Standard MIDI file")

    header_len = struct.unpack(">I", data[4:8])[0]
    _, track_count, division = struct.unpack(">HHH", data[8:14])
    if division & 0x8000 or division == 0:
        raise ValueError("SMPTE or zero MIDI time division is not supported")
    pos = 8 + header_len
    tempo_events, lyric_chunks, raw_notes = [], [], []

    for _ in range(track_count):
        if data[pos:pos + 4] != b"MTrk" or pos + 8 > len(data):
            raise ValueError("Missing or truncated MIDI track header")
        track_len = struct.unpack(">I", data[pos + 4:pos + 8])[0]
        pos += 8
        end = pos + track_len
        if end > len(data):
            raise ValueError("Truncated MIDI track")
        tick, running_status, active = 0, 0, {}

        while pos < end:
            delta, pos = read_vlq(data, pos, end)
            tick += delta
            if pos >= end:
                raise ValueError("Truncated MIDI event")
            status = data[pos]
            if status < 0x80:
                if not running_status:
                    raise ValueError("MIDI running status without a prior status")
                status = running_status
            else:
                pos += 1

            if status == 0xFF:
                if pos >= end:
                    raise ValueError("Truncated MIDI meta event")
                meta_type = data[pos]
                pos += 1
                length, pos = read_vlq(data, pos, end)
                payload = data[pos:pos + length]
                if pos + length > end:
                    raise ValueError("Truncated MIDI meta payload")
                pos += length
                if meta_type == 0x51 and len(payload) == 3:
                    tempo_events.append((tick, int.from_bytes(payload, "big")))
                elif meta_type == 0x05:
                    lyric_chunks.append((tick, payload.decode("utf-8", errors="replace")))
                continue

            if status in (0xF0, 0xF7):
                length, pos = read_vlq(data, pos, end)
                pos += length
                if pos > end:
                    raise ValueError("Truncated MIDI sysex event")
                continue

            running_status = status
            event_type, channel = status & 0xF0, status & 0x0F
            size = 1 if event_type in (0xC0, 0xD0) else 2
            if pos + size > end:
                raise ValueError("Truncated MIDI channel event")
            first = data[pos]
            second = data[pos + 1] if size == 2 else 0
            pos += size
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
        seconds, last_tick, tempo = 0.0, 0, 500000
        for event_tick, event_tempo in tempo_events:
            if event_tick >= tick:
                break
            seconds += (event_tick - last_tick) / division * tempo / 1_000_000
            last_tick, tempo = event_tick, event_tempo
        return seconds + (tick - last_tick) / division * tempo / 1_000_000

    return lyric_chunks, raw_notes, ticks_to_seconds


def ttml_words(path):
    root = ET.parse(path).getroot()
    words = []
    for paragraph in root.findall(".//tt:p", TTML_NS):
        for span in paragraph.findall("tt:span", TTML_NS):
            begin = span.get("begin")
            text = clean_text("".join(span.itertext()))
            if begin is not None and text:
                end = span.get("end")
                words.append((parse_ttml_time(begin), text,
                              parse_ttml_time(end) if end is not None else None))
    return words


def midi_lyric_words(lyric_chunks, ticks_to_seconds):
    text, char_times = "", []
    for tick, chunk in lyric_chunks:
        chunk = chunk.replace("\r", " ").replace("\n", " ")
        text += chunk
        char_times.extend([ticks_to_seconds(tick)] * len(chunk))
    start = text.lower().find("we're")
    if start < 0:
        start = 0
    return [(char_times[start + match.start()], match.group(0))
            for match in re.finditer(r"[A-Za-z0-9']+", text[start:])]


def align_words(midi_words, ttml):
    n, m, negative = len(midi_words), len(ttml), -1e9
    score = [[negative] * (m + 1) for _ in range(n + 1)]
    back = [[0] * (m + 1) for _ in range(n + 1)]
    score[0][0] = 0
    for i in range(n + 1):
        for j in range(m + 1):
            if i == 0 and j == 0:
                continue
            choices = []
            if i:
                choices.append((score[i - 1][j] - 0.6, 1))
            if j:
                choices.append((score[i][j - 1] - 0.6, 2))
            if i and j:
                similarity = word_similarity(normalize_word(midi_words[i - 1][1]),
                                             normalize_word(ttml[j - 1][1]))
                choices.append((score[i - 1][j - 1] + similarity, 3))
            score[i][j], back[i][j] = max(choices)
    pairs, i, j = [], n, m
    while i or j:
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
            return target[0] + time - source[0]
        if time >= source[-1]:
            return target[-1] + time - source[-1]
        index = bisect.bisect_right(source, time) - 1
        span = source[index + 1] - source[index]
        ratio = (time - source[index]) / span if span > 0 else 0
        return target[index] + ratio * (target[index + 1] - target[index])

    return warp


def convert_notes(raw_notes, channel, transpose, ticks_to_seconds, warp, gap_ms):
    selected = [note for note in raw_notes if note[3] == channel]
    if not selected:
        raise ValueError(f"No notes found on MIDI channel {channel}")
    notes = []
    for start_tick, end_tick, pitch, _ in selected:
        start, end = warp(ticks_to_seconds(start_tick)), warp(ticks_to_seconds(end_tick))
        if end <= start:
            continue
        frequency = int(round(440.0 * 2.0 ** ((pitch + transpose - 69) / 12.0)))
        if not 1 <= frequency <= 65535:
            continue
        start_ms = int(round(start * 1000))
        duration_ms = max(1, int(round((end - start) * 1000)))
        notes.append((start_ms, duration_ms, frequency))
    notes.sort()
    if not notes:
        raise ValueError(f"No usable melody notes found on MIDI channel {channel}")

    # Keep the monophonic lead note; skip overlaps by shortening each note at
    # the next onset. Any remaining space is emitted as an explicit rest.
    monophonic = []
    for index, (start, duration, frequency) in enumerate(notes):
        next_start = notes[index + 1][0] if index + 1 < len(notes) else start + duration
        end = min(start + duration, next_start)
        if end <= start:
            continue
        monophonic.append((start, end - start, frequency))

    compact = []
    for index, (start, duration, frequency) in enumerate(monophonic):
        # Make short articulation gaps fit inside the original note duration,
        # rather than making the whole song run progressively slower.
        gap = min(gap_ms, max(0, duration - 1)) if frequency else 0
        compact.append((min(duration - gap, 65535), min(gap, 65535), frequency))
        end = start + duration
        if index + 1 < len(monophonic):
            next_start = monophonic[index + 1][0]
        else:
            next_start = end
        rest = next_start - end
        # Ignore tiny MIDI export rounding gaps; the articulation gap above is
        # already enough to separate notes on a passive buzzer.
        if rest <= gap_ms:
            rest = 0
        while rest > 0:
            rest_chunk = min(rest, 65535)
            compact.append((rest_chunk, 0, 0))
            rest -= rest_chunk
    return compact


def emit_header(notes, song_name, channel, transpose):
    out = [
        "// Generated by tools/midi2melody.py. Do not edit manually.",
        f"// Song: {song_name}; channel {channel}; transpose {transpose}",
        f"// Notes: {len(notes)} (note data is stored in flash)",
        "", "#pragma once", "", "#include <stdint.h>",
        "#include <avr/pgmspace.h>", "",
        "#ifndef CHRISTMAS_MELODY_NOTE_DEFINED",
        "#define CHRISTMAS_MELODY_NOTE_DEFINED",
        "struct MelodyNote",
        "{",
        "    uint16_t duration; // ms, max 65535",
        "    uint16_t gap;      // silence after this note, ms",
        "    uint16_t frequency; // Hz; zero is a rest",
        "};", "#endif", "",
    ]
    safe_name = re.sub(r"[^a-zA-Z0-9_]", "_", song_name.lower())
    out.append(f"static const MelodyNote melody_{safe_name}[] PROGMEM = {{")
    out.extend(f"    {{{duration}, {gap}, {frequency}}}," for duration, gap, frequency in notes)
    out.extend(["};", ""])
    return "\n".join(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("midi", help="input Standard MIDI file")
    parser.add_argument("output", nargs="?", default="include/melody.h")
    parser.add_argument("--name", help="song name used for generated array name")
    parser.add_argument("--channel", type=int, help="MIDI channel (0-15; default: busiest)")
    parser.add_argument("--transpose", type=int, default=0, help="semitones to transpose")
    parser.add_argument("--gap-ms", type=int, default=15, help="silence between played notes")
    parser.add_argument("--ttml", help="optional word-timed TTML for lyric alignment")
    parser.add_argument("--linear", action="store_true",
                        help="map MIDI note span to the TTML span if there are no MIDI lyrics")
    args = parser.parse_args()
    if not 0 <= args.gap_ms <= 65535:
        parser.error("--gap-ms must be between 0 and 65535")

    try:
        lyric_chunks, raw_notes, ticks_to_seconds = parse_midi(args.midi)
        if not raw_notes:
            raise ValueError("No note events found in MIDI")
        channel_counts = {}
        for note in raw_notes:
            channel_counts[note[3]] = channel_counts.get(note[3], 0) + 1
        channel = args.channel if args.channel is not None else max(channel_counts, key=channel_counts.get)
        if not 0 <= channel <= 15:
            raise ValueError("MIDI channel must be between 0 and 15")

        warp = lambda time: time
        description = "Kept original MIDI timing"
        if args.ttml:
            ttml = ttml_words(args.ttml)
            if not ttml:
                raise ValueError("No timed words found in TTML")
            midi_words = midi_lyric_words(lyric_chunks, ticks_to_seconds)
            selected = [note for note in raw_notes if note[3] == channel]
            if midi_words:
                anchors = align_words(midi_words, ttml)
                if len(anchors) < 10:
                    raise ValueError("Could not align MIDI lyrics to TTML words")
                warp = build_mapping(anchors)
                description = f"Aligned {len(anchors)} MIDI lyric words to TTML words"
            elif args.linear:
                source_start = min(ticks_to_seconds(note[0]) for note in selected)
                source_end = max(ticks_to_seconds(note[1]) for note in selected)
                target_start = ttml[0][0]
                target_end = max(word[2] if word[2] is not None else word[0] for word in ttml)
                if source_end <= source_start:
                    raise ValueError("Selected channel has no usable duration")
                scale = (target_end - target_start) / (source_end - source_start)
                warp = lambda time: target_start + (time - source_start) * scale
                description = f"Linearly mapped channel {channel} to TTML span"
            else:
                raise ValueError("MIDI has no lyric events; pass --linear with --ttml")

        notes = convert_notes(raw_notes, channel, args.transpose, ticks_to_seconds, warp, args.gap_ms)
        name = args.name or re.sub(r"[^a-zA-Z0-9_]+", "_", args.midi.rsplit("/", 1)[-1].rsplit(".", 1)[0]).strip("_")
        if not name:
            name = "melody"
        with open(args.output, "w", encoding="ascii") as handle:
            handle.write(emit_header(notes, name, channel, args.transpose))
        print(f"Wrote {len(notes)} notes to {args.output}")
        print(description)
    except (OSError, ValueError, IndexError, struct.error) as error:
        sys.exit(str(error))


if __name__ == "__main__":
    main()
