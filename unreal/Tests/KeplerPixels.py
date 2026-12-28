"""Compare actual HUD strokes when only the 3D resolution changes.

Run two PrismPhoto -Ink captures with the same output resolution, language
and settings, using -ScenePercent 100 and 50 respectively. The positive
control is a large patch of the illuminated berth outside the HUD. Only
test the main and disabled buttons. Retain actual rendered pixels.
"""
# SPDX-License-Identifier: MIT
import argparse
import json
import math
from pathlib import Path
import re
import numpy as np
from PIL import Image

SCENES = ('10-Crew', '10B-Bay069', '10C-Standby', '32-Outlook')
PROMPTS = ('按住复苏', 'Hold to revive', '采用此档位', 'Apply heat setting')


def read(path):
    entries = {}
    tags = []
    scene = None
    text = path.read_text('utf-8-sig', errors='replace')
    assert 'PRISM_PASS' in text, path.name
    rates = re.findall(r'r\.ScreenPercentage = "(\d+(?:\.\d+)?)"', text)
    assert rates, path.name
    for line in text.splitlines():
        if 'PRISM_STILL ' in line:
            scene = line.split('PRISM_STILL ', 1)[1].split()[0]
        if scene not in SCENES or 'INK8 ' not in line:
            continue
        data = line.split('INK8 ', 1)[1].split(maxsplit=10)
        if len(data) != 11:
            continue
        tags.append((scene, *data[1:]))
        if data[10].startswith(PROMPTS):
            assert scene not in entries
            entries[scene] = (round(float(data[6])), round(float(data[7])),
                              math.ceil(float(data[8])), int(data[5]), data[10])
    assert tuple(entries) == SCENES, (path.name, entries.keys())
    return float(rates[-1]), entries, tags


def pixels(log, scene):
    with Image.open(log.parent / 'Screenshots' / log.stem / (scene + '.png')) as f:
        return np.asarray(f, dtype='uint8')[:, :, :3]


def compare(reference, reduced):
    high, fixed, first = read(reference)
    low, scaled, second = read(reduced)
    assert high == 100 and low == 50, (high, low)
    assert first == second and fixed == scaled, 'Glyph placement changed with scene resolution'
    results = {}
    for scene, (x, y, width, size, title) in fixed.items():
        a, b = pixels(reference, scene), pixels(reduced, scene)
        assert a.shape == b.shape and a.shape[2] == 3
        h, w = a.shape[:2]
        box = np.s_[y:y + math.ceil(size * 1.55), x:x + width]
        # Ensure both regions actually contain visible strokes.
        for frame in (a, b):
            crop = frame[box]
            assert int(crop.max()) - int(crop.min()) > 90
            assert float(crop.astype('float32').mean(axis=2).std()) > 18
        delta = np.abs(a[box].astype('int16') - b[box])
        rows = np.any(delta != 0, axis=2)
        # Frame::button draws a disabled control over the scene with 0.61
        # opacity. Record even a single channel change, and compare strokes
        # using a common mid-contrast cutoff as well as the raw RGB delta.
        disabled = scene == '10C-Standby'
        ink = a[box].mean(axis=2)
        cutoff = (float(ink.max()) + float(ink.min())) * .5
        mask = (ink >= cutoff) != (b[box].mean(axis=2) >= cutoff)
        world = None
        if scene == '10-Crew':
            patch = np.s_[h // 4:h * 3 // 4, w * 5 // 8:w * 7 // 8]
            world = float(np.mean(np.any(a[patch] != b[patch], axis=2)))
            assert world > .02, 'The scene did not change. Inspect preview settings.'
        results[scene] = dict(width=w, height=h, label=title, size_px=size,
                              samples=int(rows.size), changed=int(rows.sum()), world=world,
                              translucent=disabled, max_channel_delta=int(delta.max()),
                              stroke_delta=int(mask.sum()))
    return dict(full=int(high), reduced=int(low), labels=len(first), checks=results)


def verify(report):
    for scene, entry in report['checks'].items():
        assert entry['stroke_delta'] == 0, (scene, entry)
        # Opaque pixels must be identical. At the locked button only,
        # tolerate a single 8-bit compositing step per RGB channel.
        assert entry['max_channel_delta'] <= (1 if entry['translucent'] else 0), (scene, entry)


if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('full', type=Path)
    p.add_argument('half', type=Path)
    p.add_argument('--json', type=Path)
    args = p.parse_args()
    report = compare(args.full, args.half)
    result = json.dumps(report, ensure_ascii=False, indent=2)
    print(result)
    if args.json:
        args.json.write_text(result + '\n', encoding='utf8')
    verify(report)
    print('KEPLER_PIXELS_OK')
