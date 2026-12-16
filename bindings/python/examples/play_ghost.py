"""Plays a ghost's inputs through KHostSystem and checks that the race times match the ghost.

Usage: python play_ghost.py <ghost.rkg> [--root <directory containing Race/>]

The kinoko package must be importable: put a CMake build directory configured with
KINOKO_BUILD_PYTHON=ON on PYTHONPATH (see bindings/python/README.md).
"""

import argparse
import os
import struct
import sys
from dataclasses import dataclass

import kinoko

RKG_HEADER_SIZE = 0x88
MAX_FRAMES = 10 * 60 * 60 + 500  # 10 minutes, plus the intro and countdown


@dataclass
class Timer:
    min: int
    sec: int
    mil: int

    @staticmethod
    def from_rkg(data: int) -> "Timer":
        """Parses a time stored in the upper 3 bytes of a big-endian u32"""
        return Timer(data >> 25, data >> 18 & 0x7F, data >> 8 & 0x3FF)

    def __repr__(self) -> str:
        return f"{self.min}:{self.sec:02}.{self.mil:03}"

    def matches(self, other: kinoko.system.Timer) -> bool:
        return (self.min, self.sec, self.mil) == (other.min, other.sec, other.mil)


@dataclass
class Ghost:
    course: kinoko.Course
    character: kinoko.Character
    vehicle: kinoko.Vehicle
    drift_is_auto: bool
    race_time: Timer
    lap_times: list[Timer]
    inputs: list[tuple[int, int, int, kinoko.system.Trick]]  # buttons, stick x, stick y, trick


def decompress_yaz(src: bytes) -> bytes:
    """Decodes Yaz0/Yaz1 data, starting at the magic"""
    if src[:4] not in (b"Yaz0", b"Yaz1"):
        raise ValueError("Missing Yaz0/Yaz1 magic")

    size = struct.unpack_from(">I", src, 4)[0]
    dst = bytearray()
    pos = 0x10
    while len(dst) < size:
        group = src[pos]
        pos += 1
        for bit in range(7, -1, -1):
            if len(dst) >= size:
                break
            if group >> bit & 1:
                dst.append(src[pos])
                pos += 1
                continue

            b1, b2 = src[pos], src[pos + 1]
            pos += 2
            back = ((b1 & 0xF) << 8 | b2) + 1
            count = b1 >> 4
            if count == 0:
                count = src[pos] + 0x12
                pos += 1
            else:
                count += 2
            for _ in range(count):
                dst.append(dst[-back])
    return bytes(dst)


def expand_stream(data: bytes, start: int, count: int, trick: bool) -> list[int]:
    """Expands a stream of (value, duration) tuples into one value per frame

    Matches KPadGhostButtonsStream::readFrame(): a tuple lasts for its duration, but always at
    least one frame. Trick tuples have a 12-bit duration and a 3-bit value.
    """
    frames = []
    for i in range(count):
        seq = struct.unpack_from(">H", data, start + i * 2)[0]
        if trick:
            value = seq >> 8 & 0x7F
            duration = (seq & 0xFF) + 256 * (seq >> 8 & 0xF)
        else:
            value = seq >> 8
            duration = seq & 0xFF
        frames += [value] * max(duration, 1)
    return frames


def read_ghost(path: str) -> Ghost:
    with open(path, "rb") as f:
        rkg = f.read()

    if rkg[:4] != b"RKGD":
        raise ValueError(f"{path} is not an RKG file")

    word4, word8, wordC = struct.unpack_from(">III", rkg, 4)
    lap_times = [Timer.from_rkg(struct.unpack_from(">I", rkg, 0x11 + i * 3)[0]) for i in range(3)]

    if rkg[0xC] >> 3 & 1:
        # The compressed size comes first, then the Yaz1 data
        data = decompress_yaz(rkg[RKG_HEADER_SIZE + 4:])
    else:
        data = rkg[RKG_HEADER_SIZE:]

    face_count, direction_count, trick_count = struct.unpack_from(">HHH", data, 0)
    pos = 8
    face = expand_stream(data, pos, face_count, False)
    pos += face_count * 2
    direction = expand_stream(data, pos, direction_count, False)
    pos += direction_count * 2
    tricks = expand_stream(data, pos, trick_count, True)

    tricks_by_raw = {
        1: kinoko.system.Trick.Up,
        2: kinoko.system.Trick.Down,
        3: kinoko.system.Trick.Left,
        4: kinoko.system.Trick.Right,
    }

    # The face stream covers every frame of the ghost's inputs
    inputs = []
    for i, buttons in enumerate(face):
        sticks = direction[i] if i < len(direction) else 0x77
        trick_raw = tricks[i] if i < len(tricks) else 0
        trick = tricks_by_raw.get(trick_raw >> 4, kinoko.system.Trick.NoTrick)
        inputs.append((buttons, sticks >> 4 & 0xF, sticks & 0xF, trick))

    return Ghost(
        course=kinoko.Course(word4 >> 2 & 0x3F),
        character=kinoko.Character(word8 >> 20 & 0x3F),
        vehicle=kinoko.Vehicle(word8 >> 26),
        drift_is_auto=bool(wordC >> 17 & 1),
        race_time=Timer.from_rkg(word4),
        lap_times=lap_times,
        inputs=inputs,
    )


def play(system: kinoko.KHostSystem, ghost: Ghost) -> int:
    """Runs the race with the ghost's inputs and returns the number of frames calculated"""
    next_input = 0
    frame = 0

    while frame < MAX_FRAMES and not system.has_race_finished():
        # Ghost input frame 0 belongs to the first frame of the countdown
        if system.has_countdown_started() and next_input < len(ghost.inputs):
            system.set_inputs_raw_stick(*ghost.inputs[next_input])
            next_input += 1
        else:
            system.set_inputs_raw_stick(0, 7, 7)

        system.calc()
        frame += 1

    return frame


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("ghost", help="Path to the .rkg file")
    parser.add_argument("--root", default=".", help="Directory containing the game's Race folder")
    args = parser.parse_args()

    ghost = read_ghost(args.ghost)
    laps = ", ".join(map(repr, ghost.lap_times))
    print(f"ghost: {ghost.race_time} ({laps}), {len(ghost.inputs)} input frames")

    # Kinoko aborts the whole process if it can't load a file, so check before starting
    if not os.path.isfile(os.path.join(args.root, "Race", "Common.szs")):
        print(f"error: {args.root} does not contain Race/Common.szs", file=sys.stderr)
        return 2
    os.chdir(args.root)

    kinoko.host.init()
    system = kinoko.KHostSystem.create_instance()

    config = kinoko.KHostSystem.Config()
    config.course = ghost.course
    config.character = ghost.character
    config.vehicle = ghost.vehicle
    config.drift_is_auto = ghost.drift_is_auto
    system.configure(config)
    system.init()

    synced = True
    for attempt in ("first run", "after reset()"):
        if attempt != "first run":
            system.reset()

        frames = play(system, ghost)
        RaceManager = kinoko.system.RaceManager
        finished = system.has_race_finished()
        race_time = RaceManager.race_timer()
        splits = [RaceManager.lap_split(lap) for lap in (1, 2, 3)]

        ok = (
            finished
            and ghost.race_time.matches(race_time)
            and all(g.matches(s) for g, s in zip(ghost.lap_times, splits))
        )
        synced &= ok
        result = f"{race_time} ({', '.join(map(repr, splits))})" if finished else "did not finish"
        print(f"{attempt}: {'SYNC' if ok else 'DESYNC'} after {frames} frames, got {result}")

    kinoko.KHostSystem.destroy_instance()
    return 0 if synced else 1


if __name__ == "__main__":
    sys.exit(main())
