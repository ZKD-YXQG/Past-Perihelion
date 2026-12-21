"""Write a multitrack score for editing in a DAW. Python 3.10+, no plug-ins."""
from pathlib import Path
from struct import pack
import json


def vlq(number):
    if number < 0 or number >= 1 << 28:
        raise ValueError(number)
    encoded = [number & 127]
    while number >= 128:
        number >>= 7
        encoded.append((number & 127) | 128)
    return bytes(reversed(encoded))


def meta(kind, payload):
    if isinstance(payload, str):
        payload = payload.encode('utf-8')
    return bytes([255, kind]) + vlq(len(payload)) + payload


def chunk(events, end_tick):
    tick, result = 0, bytearray()
    for time, order, event in sorted(events, key=lambda e: (e[0], e[1])):
        result.extend(vlq(time - tick))
        result.extend(event)
        tick = time
    result.extend(vlq(max(end_tick - tick, 0)) + meta(47, b''))
    return b'MTrk' + pack('>I', len(result)) + result


def export(score):
    tracks, resolution = score['tracks'], score['ppq']
    length = score['bars'] * 4 * resolution
    tempo = round(60_000_000 / score['bpm'])
    markers = [(0, 0, meta(3, score['title'])),
               (0, 1, meta(81, tempo.to_bytes(3, 'big'))),
               (0, 2, meta(88, bytes([4, 2, 24, 8])))]
    markers.extend((tick, 3, meta(6, label)) for tick, label in score['markers'])
    data = bytearray(b'MThd' + pack('>IHHH', 6, 1, len(tracks) + 1, resolution))
    data.extend(chunk(markers, length))
    for index, track in enumerate(tracks):
        # Use a second MIDI port instead of putting multiple parts on one channel.
        port, channel = divmod(index, 15)
        if channel >= 9:
            channel += 1
        pan = max(0, min(127, round(64 * (track['pan'] + 1))))
        events = [(0, 0, meta(3, f"{index + 1:02d} {track['name']}")),
                  (0, 1, meta(33, bytes([port]))),
                  (0, 2, bytes([192 + channel, track['gm']])),
                  (0, 3, bytes([176 + channel, 10, pan]))]
        for tick, duration, key, velocity in track['notes']:
            if not (0 <= tick < length and duration > 0 and 0 <= key < 128 and 0 < velocity < 128):
                raise ValueError((tick, duration, key, velocity))
            events.append((tick, 5, bytes([144 + channel, key, velocity])))
            events.append((tick + duration, 4, bytes([128 + channel, key, 0])))
        data.extend(chunk(events, length))
    return data


if __name__ == '__main__':
    path = Path(__file__).with_name('BlueTerminator.json')
    song = json.loads(path.read_text(encoding='utf-8'))
    path.with_suffix('.mid').write_bytes(export(song))
    print(len(song['tracks']), 'parts,', sum(len(t['notes']) for t in song['tracks']), 'notes')
