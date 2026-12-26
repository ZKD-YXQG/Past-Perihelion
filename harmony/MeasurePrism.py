"""Report presentation intervals for the UE viewport only. No device or account identifiers."""
import argparse
from math import floor
import re
import sys


def intervals(lines, limit=300):
    # hidumper returns pairs of timestamps in ns. Keep only presentation times.
    # Reordering is normal when the platform's buffer wraps.
    stamp = re.compile(r"^\s*\d{7,}:(\d{7,})\s*$")
    stamps = []
    for line in lines:
        match = stamp.match(line)
        if match:
            stamps.append(int(match[1]))
            if len(stamps) == limit:
                break
    seq = sorted(set(stamps))
    if len(seq) < 9:
        raise ValueError("No usable presentation sample. Keep the UE viewport in front.")
    return [(b-a)/1_000_000 for a,b in zip(seq,seq[1:])]


def describe(times):
    sorted_ms = sorted(times)
    n = len(sorted_ms)
    if n < 8 or sorted_ms[0] <= 0:
        raise ValueError("Need eight or more positive intervals in milliseconds.")
    elapsed = sum(times) / 1000
    # The upper middle interval matches the handheld capture script.
    return (f"{n+1} presentations over {elapsed:.3f} s, {n/elapsed:.2f} Hz, "
            f"median {sorted_ms[n//2]:.2f} ms, P95 {sorted_ms[floor(.95*n)]:.2f} ms, "
            f"max {sorted_ms[-1]:.2f} ms")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--selftest', action='store_true')
    opt = parser.parse_args()
    if opt.selftest:
        gaps = ['header', 'invalid:101000010000', '12345678:unavailable']
        values = [f'10000000:{900000000+i*40000000}' for i in range(300)]
        readings = values[100:]+values[:100]
        t = intervals(gaps+readings+values)
        assert len(t) == 299 and all(ms == 40 for ms in t)
        assert '25.00 Hz' in describe(t)
        assert len(intervals(gaps+values[:22]+values[:40])) == 39
        try:
            intervals(gaps+values[:8])
        except ValueError:
            pass
        else:
            raise AssertionError('Incomplete sample accepted')
        print('PRESENTATION_TEST_OK')
    else:
        try:
            print(describe(intervals(sys.stdin)))
        except ValueError as exc:
            parser.error(str(exc))


if __name__ == '__main__':
    main()
