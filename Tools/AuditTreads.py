"""Check Mercy gallery poses against the isolated gameplay footstep stems.

Requires only the Python standard library. Record one gallery variant per folder.
CSV centres and heights are in centimetres, WAVs are interleaved stereo.
"""
import argparse
from array import array
import csv
import math
from pathlib import Path
import sys
import wave


def audit(directory, trial, hz, injury):
    file = directory / f"Tread{trial:02d}-{hz}.csv"
    with file.open(encoding="utf-8-sig") as stream:
        rows = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(stream)]
    with wave.open(str(file.with_suffix(".wav")), "rb") as stem:
        rate = stem.getframerate()
        block = rate // hz
        if (stem.getsampwidth(), stem.getnchannels(), rate, stem.getnframes()) != (2, 2, 48000, len(rows) * block):
            raise ValueError(f"Invalid PCM capture for {file.name}")
        samples = array("h", stem.readframes(stem.getnframes()))
        if sys.byteorder != "little":
            samples.byteswap()
    if len(rows) != hz * 4 - 1 or any(r["frame"] != i+1 for i, r in enumerate(rows)):
        raise ValueError(f"Frame discontinuity in {file.name}")

    # Measure the first floor sample after a 2.5 mm lift. Do not use the
    # solver's contact flags to determine whether a landing took place.
    # Heights are exported to 0.0001 cm. Even +0.0004 cm can be the last
    # airborne sample as a foot slows to a stop at 120 Hz.
    airborne = [False, False]
    contacts, events = set(), set()
    slide = gap = offset = worst = below = 0.
    bad_drag = floating = rises = 0
    gait = trial // 3
    onset = .4 + (2., 1.9, 2.2)[trial % 3]
    for i, row in enumerate(rows):
        frame = int(row["frame"])
        hurt = frame / hz >= onset and injury
        flight = gait == 2 and (not injury or frame / hz < onset + .16)
        if not flight and min(row["leftHeight"], row["rightHeight"]) > .01:
            floating += 1
        for side, name in enumerate(("left", "right")):
            z = row[name+"Height"]
            below = max(below, -z)
            if z > .25:
                airborne[side] = True
            if z <= 0.0:
                if airborne[side]:
                    contacts.add((frame, side))
                    airborne[side] = False
                if i and rows[i-1][name+"Height"] <= 0.0:
                    slide = max(slide, math.hypot(*(row[name+k]-rows[i-1][name+k] for k in "XY")))
        if not row["step"]:
            continue
        side = int(row["side"])
        if side not in (0, 1) or row["step"] != 1:
            raise ValueError(f"Unresolved audio event in {file.name} at frame {frame}")
        events.add((frame, side))
        name = ("left", "right")[side]
        offset = max(offset, math.hypot(*(row["cue"+k]-row[name+k] for k in "XY")))
        gap = max(gap, abs(row[name+"Height"]))
        if bool(row["drag"]) != (side == 1 and (gait == 1 or hurt)):
            bad_drag += 1

        # The director delays a distant footfall by its acoustic travel
        # time. Compare the next 10 ms with the preceding tail, on either
        # channel. Ignore the final 3 samples of delay-rounding uncertainty.
        start = i * block + round(row["delayMs"] * rate / 1000.)
        span = rate // 100
        if start < span or start+span > len(samples)//2:
            continue
        floor = max(4, max(map(abs, samples[2*(start-span):2*(start-3)])))
        for j in range(start, start+span):
            if max(abs(samples[2*j]), abs(samples[2*j+1])) > floor:
                rises += 1
                worst = max(worst, 1000*(j-start)/rate)
                break
    audio_ok = (rises == len(events) and worst < 4 and max(map(abs, samples)) < 32767)
    if gait == 5:
        audio_ok = audio_ok and not events and not any(samples)
    else:
        audio_ok = audio_ok and bool(events)
    ok = (audio_ok and contacts == events and not floating and not bad_drag and
          below < .001 and gap < .001 and offset < .001 and slide < .005)
    print(f"{trial:2} {len(contacts):5} {len(events):5} {len(contacts & events):5} {rises:5}"
          f" {worst:6.2f} {below:9.4f} {gap:9.4f} {offset:9.4f} {slide:9.4f} {floating:4} {bad_drag:5}  {'OK' if ok else 'CHECK'}")
    return ok, len(contacts), len(events), len(contacts & events), rises


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--rate", type=int, default=60, choices=(30, 60, 120))
    parser.add_argument("--injury", action="store_true", help="Three sprint-to-limp trials only")
    args = parser.parse_args()
    print("ID  Land   Cue Match   PCM LateMS   BelowCm     GapCm  OffsetCm   SlideCm  Air  Drag")
    trials = range(6, 9) if args.injury else range(18)
    results = [audit(args.directory, n, args.rate, args.injury) for n in trials]
    ok, land, cue, match, pcm = map(sum, zip(*results))
    print(f"{ok}/{len(results)} trials, {land} landings, {cue} cues, {match} matches, {pcm} audio rises")
    return int(ok != len(results))


if __name__ == "__main__":
    sys.exit(main())
