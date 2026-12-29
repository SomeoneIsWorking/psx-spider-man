#!/usr/bin/env python3
"""Films the takes of the Spider-Man trailer (plan 0067) with psxport's `tools/port/film.py`.

    python3 tools/trailer.py                    every take of both games, to scratch/film/takes/<name>.mov
    python3 tools/trailer.py s1_wide_43 ...     only these takes
    python3 tools/trailer.py --list
    python3 tools/trailer.py --size 960x540 --out scratch/film/trial s1_touch      a trial

It needs a build in build/agent, both discs (PSXPORT_SPIDERMAN_DISC, PSXPORT_SPIDERMAN2_DISC), ffmpeg and a display; the
workspace's `ally.py run` gives all of them. A *moment* is a place reached by a warp and some presses, saved as a state;
a *take* loads its moment, so two takes of one moment differ only in their settings. Takes with the same `pair` are filmed
again until the player ends where the first one's did. Moments are kept in scratch/film/moments and made again when the
build refuses them.

Neither music nor voices are heard: the first game's are its Voices level, Enter Electro's Music and Voices.
"""

from __future__ import annotations

import argparse
import os
import socket
import subprocess
import sys
import time
from collections.abc import Mapping
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "external/psxport/tools/port"))

import film as filming  # noqa: E402
from film import Film  # noqa: E402

FILMS = ROOT / "scratch/film"
SETTINGS = {"aspect": "1", "fps60": "1", "ires": "0"}  # 16:9, 60 fps, the highest resolution
AT_START = ("aspect", "fps60", "touch_controls")  # read when the game starts: a take that changes one gets a run of its own
QUIET = {1: {"PSXPORT_SPIDER1_VOICE_VOLUME": "0", "PSXPORT_SPIDER1_MOVIE_VOLUME": "0"},
         2: {"PSXPORT_SPIDER2_VOICE_VOLUME": "0", "PSXPORT_SPIDER2_MUSIC_VOLUME": "0", "PSXPORT_SPIDER2_MOVIE_VOLUME": "0"}}
DISC = {1: "PSXPORT_SPIDERMAN_DISC", 2: "PSXPORT_SPIDERMAN2_DISC"}
MODE = {1: 0x800B4F34, 2: 0x800C1F90}  # 0 while a level is played
PLAYER = {1: 0x800B5268, 2: 0x800C21F4}  # the player's object, 0 when there is none
PAUSED = {1: 0x800B49D8, 2: 0x800C18C8}  # the pause menu, 0 when there is none
PORT = {1: 6111, 2: 6112}
SETTLE = 4  # game frames between loading a moment and the first picture

Event = tuple[int, str]


@dataclass(frozen=True)
class Moment:
    title: int
    level: str
    prepare: tuple[Event, ...] = ()  # commands at a game frame after the arrival
    wait: int = 60  # game frames after the last of them


@dataclass(frozen=True)
class Take:
    moment: str
    pictures: int
    events: tuple[Event, ...] = ()
    settings: Mapping[str, str] = field(default_factory=dict)
    pair: str = ""
    alone: bool = False  # leaves a menu or the touch buttons up: a run of its own
    fast: bool = False  # at three times the speed, where the game shows 90 pictures a second


def hold(button: str, first: int, last: int) -> tuple[Event, ...]:
    return ((first, f"press {button}"), (last, f"release {button}"))


def taps(button: str, *at: int) -> tuple[Event, ...]:
    return tuple((when, f"tap {button} 6") for when in at)


def keys(*presses: tuple[int, str]) -> tuple[Event, ...]:
    return tuple((at, f"key {name} tap") for at, name in presses)


def controls(options: int, action: int) -> tuple[Event, ...]:
    """The pause menu's OPTIONS, `options` rows down, then Controls, and T for the action `action` rows down."""
    now = 60 + 16 * options
    events = [(20, "p"), *((60 + 16 * row, "down") for row in range(options)), (now + 14, "return")]
    now += 60
    events += [(now, "down"), (now + 16, "down"), (now + 40, "return")]
    now += 80
    events += [(now + 12 * row, "down") for row in range(action)]
    now += 12 * action
    return keys(*events, (now + 20, "return"), (now + 70, "t"))


NARROW, FIELDS_30, NATIVE = {"aspect": "0"}, {"fps60": "0"}, {"ires": "1"}

LANDED = ((500, "stop"),)  # the scene that opens the level is over
MOMENTS = {
    "s1_roof": Moment(1, "l1a2_t", LANDED),
    "s1_night": Moment(1, "l2a1_t", LANDED),
    "s1_scorpion": Moment(1, "l2a2_t", LANDED),
    "s2_dusk": Moment(2, "e3m0_t", LANDED),
    "s2_roof": Moment(2, "e2m1_t", LANDED),
    "s2_street": Moment(2, "e1m1_t"),
    "s2_electro": Moment(2, "e6m3_t", LANDED),
}

SWING = (*hold("up", 4, 350), *taps("x", 50), *taps("r2", 66, 130, 190, 250, 310))
CHASE = (*hold("up", 4, 350), *taps("x", 60), *taps("r2", 76, 140, 200, 260))
BRAWL = (*hold("up", 4, 40), *taps("sq", 40, 60, 80, 140, 160, 180), *taps("o", 100, 200), *taps("x", 240))
DODGE = (*hold("left", 4, 200), *taps("x", 80, 180), *taps("r2", 100, 200))
# The same chase and on; three of its pictures are one here.
ONWARD = (*hold("up", 4, 720), *taps("x", 60, 400, 560), *taps("r2", 76, 140, 200, 260, 416, 480, 576, 640))
FAST_CHASE = ((2, "key 53 down"), *((round(at / 3) + 4, line) for at, line in ONWARD), (238, "key 53 up"))
FALL = ((10, "key f5 tap"), *hold("left", 40, 250), *taps("x", 106), (300, "key f9 tap"), *hold("up", 340, 420), *taps("x", 390), *taps("r2", 406))
WEBS = (*hold("up", 4, 300), *keys((60, "r"), (130, "v"), (200, "c")))
ROUND_WEBS = (*hold("right", 4, 400), *keys((60, "r"), (130, "v"), (220, "c")))


def stick(last: int) -> tuple[Event, ...]:
    """The thumb pushes up. The first touch only brings the buttons."""
    return ((2, "touch 0 tap 330 780"), (30, "touch 0 down 330 780"), (34, "touch 0 move 330 730"), (38, "touch 0 move 330 670"),
            (last, "touch 0 up 330 670"))


def thumb(place: str, *at: int) -> tuple[Event, ...]:
    return tuple((when, f"touch 1 tap {place} 8") for when in at)


# The buttons in a 1920x1080 picture (game/runtime/controls.cpp).
JUMP, SWING_WEB, PUNCH, KICK, WEB = "1720 864", "1708 572", "1456 884", "1472 636", "1232 580"
TOUCH = {"touch_controls": "1"}

TAKES = {
    # Widescreen, the gauges at the sides
    "s1_wide_43": Take("s1_roof", 340, SWING, NARROW, "s1_wide"),
    "s1_wide_169": Take("s1_roof", 340, SWING, pair="s1_wide"),
    "s2_wide_43": Take("s2_dusk", 360, CHASE, NARROW, "s2_wide"),
    "s2_wide_169": Take("s2_dusk", 360, CHASE, pair="s2_wide"),
    # 60 fps
    "s1_fps_30": Take("s1_night", 360, CHASE, FIELDS_30, "s1_night"),
    "s1_fps_60": Take("s1_night", 360, CHASE, pair="s1_night"),
    "s2_fps_30": Take("s2_dusk", 360, CHASE, FIELDS_30, "s2_wide"),  # beside s2_wide_169
    # The original's resolution and the highest
    "s1_sharp_native": Take("s1_scorpion", 330, BRAWL, NATIVE, "s1_sharp"),
    "s1_sharp": Take("s1_scorpion", 330, BRAWL, pair="s1_sharp"),
    "s2_sharp_native": Take("s2_electro", 300, DODGE, NATIVE, "s2_sharp"),
    "s2_sharp": Take("s2_electro", 300, DODGE, pair="s2_sharp"),
    # Each web move on its own key, while he runs
    "s1_webs": Take("s1_roof", 330, ROUND_WEBS),
    "s2_webs": Take("s2_street", 330, WEBS),
    # Options from the pause menu, then a key changed
    "s1_options": Take("s1_roof", 560, controls(2, 11), alone=True),
    "s2_options": Take("s2_dusk", 560, controls(2, 11), alone=True),
    "s1_touch": Take("s1_roof", 330, (*stick(320), *thumb(JUMP, 80), *thumb(SWING_WEB, 98, 162, 222, 282)), TOUCH, alone=True),
    "s2_touch": Take("s2_roof", 330, (*stick(190), *thumb(JUMP, 86), *thumb(PUNCH, 200, 220, 240), *thumb(KICK, 262), *thumb(WEB, 290)), TOUCH, alone=True),
    # A jump off the roof, taken back
    "s1_quick": Take("s1_roof", 470, FALL),
    "s1_speed": Take("s1_night", 240, FAST_CHASE, fast=True),
    # End cards
    "s1_end": Take("s1_roof", 420),
    "s1_end_night": Take("s1_night", 420),
    "s2_end": Take("s2_dusk", 420),
}


def run_of(name: str) -> tuple[int, str, tuple[tuple[str, str], ...]]:
    """What two takes must share to be filmed in one run."""
    take = TAKES[name]
    return (MOMENTS[take.moment].title, name if take.alone else "",
            tuple((key, take.settings[key]) for key in AT_START if key in take.settings))


class Set:
    """One game's run."""

    ends: dict[str, str] = {}  # by pair

    def __init__(self, title: int, start: Mapping[str, str], out: Path, size: tuple[int, int]) -> None:
        self.title = title
        self.takes = out
        self.scale = size[0] / 1920
        self.half = start.get("fps60") == "0"  # the game shows 30 pictures a second
        with socket.socket() as probe:  # another game would take the commands
            if probe.connect_ex(("127.0.0.1", PORT[title])) == 0:
                raise RuntimeError(f"port {PORT[title]} is in use")
        name = "-".join([f"spiderman{title}", *(f"{key}{value}" for key, value in start.items())])
        self.film = Film(ROOT / "build/agent/bin/spiderman_port", FILMS / "runs" / name, disc=os.environ[DISC[title]],
                         settings={**SETTINGS, **start}, size=size, port=PORT[title], environment=QUIET[title])

    def playing(self) -> bool:
        word = self.film.client.word
        return word(MODE[self.title]) == 0 and word(PLAYER[self.title]) != 0

    def _step(self, frames: int) -> None:
        """So many game frames of a paused game."""
        end = self.film.client.frame() + frames
        if frames > 0:
            self.film.send(f"step {frames}")
        limit = time.monotonic() + 60 + frames / 10
        while self.film.client.frame() < end:
            if time.monotonic() > limit:
                raise RuntimeError(f"{frames} game frames do not end")
            time.sleep(0.005)

    def _release(self) -> None:
        for button in ("left", "right", "up", "down", "x", "o", "sq", "t", "r1", "r2", "l1", "l2"):
            self.film.send(f"release {button}")

    def _arrive(self, level: str) -> None:
        film = self.film
        film.send("play")
        for _ in range(100):
            if "ok" in (reply := film.send(f"warp {level}")):
                break
            film.wait(30)
        else:
            raise RuntimeError(reply)
        played = 0
        film.wait(60)
        for turn in range(400):  # Start ends the film before a level; in play it pauses, and a second one goes on
            played = played + 1 if self.playing() else 0
            paused = film.client.word(PAUSED[self.title]) != 0
            if played >= 10 and not paused:
                return
            if paused or (not played and turn % 3 == 0):
                film.send("tap start")
            film.wait(20)
        raise RuntimeError(f"{level}: the level did not begin")

    def reach(self, name: str) -> Path:
        moment, path = MOMENTS[name], FILMS / "moments" / f"{name}.state"
        path.parent.mkdir(parents=True, exist_ok=True)
        self.film.send("pause")
        if path.exists() and "loaded" in self.film.send(f"state load {path}"):
            return path
        self._arrive(moment.level)
        self.film.send("pause")
        now = 0
        for at, command in moment.prepare:
            self._step(at - now)
            now = at
            self._release() if command == "stop" else self.film.send(command)
        self._release()
        self._step(moment.wait)
        print(f"[trailer] {name}: {self.film.send(f'state save {path}')}", flush=True)
        return path

    def _placed(self, command: str) -> str:
        """A touch given for 1920x1080, at this film's size."""
        words = command.split()
        if words[0] == "touch":
            words[3:5] = [str(round(int(word) * self.scale)) for word in words[3:5]]
        return " ".join(words)

    def _film(self, name: str, take: Take) -> Path:
        rate = 90 if take.fast else 30 if self.half else 60
        filming.FPS = rate
        events = ((0, "play"), *take.events, (take.pictures, "pause"))
        path = self.film.take(name, take.pictures * rate // 60, [(at * rate // 60, self._placed(command)) for at, command in events])
        if rate != 60:  # so that every take has 60 a second
            single = path.rename(path.with_suffix(".single.mov"))
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(single), "-vf", "fps=60", "-c:v", "libx264", "-preset",
                            "veryfast", "-crf", "8", "-pix_fmt", "yuv444p", "-c:a", "copy", str(path)], check=True)
            single.unlink()
        return path

    def take(self, name: str) -> None:
        take = TAKES[name]
        state = self.reach(take.moment)
        for _ in range(6):
            self.film.send(f"setires {take.settings.get('ires', SETTINGS['ires'])}")
            self.film.send("pause")
            self.film.send(f"state load {state}")
            self._step(SETTLE)  # the picture that stood before the load is gone
            path = self._film(name, take)
            end = self.film.send(f"r {self.film.client.word(PLAYER[self.title]):08X} 16")
            self._release()
            print(f"[trailer] {name}: ends at {end}", flush=True)
            if not take.pair or self.ends.setdefault(take.pair, end) == end:
                break
        else:
            print(f"[trailer] {name}: never ended where the first of its pair did", flush=True)
        path.replace(self.takes / path.name)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("takes", nargs="*")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--out", type=Path, default=FILMS / "takes")
    parser.add_argument("--size", default="1920x1080", help="a smaller one for a trial")
    options = parser.parse_args()
    wanted = options.takes or list(TAKES)
    if unknown := [name for name in wanted if name not in TAKES]:
        parser.error(f"no such take: {', '.join(unknown)}")
    if options.list:
        for name in wanted:
            print(f"{name:20} {TAKES[name].pictures / 60:4.1f} s  {TAKES[name].moment}")
        return 0
    width, height = map(int, options.size.split("x"))
    options.out.mkdir(parents=True, exist_ok=True)
    for run in sorted({run_of(name) for name in wanted}):
        title, _, start = run
        with (stage := Set(title, dict(start), options.out.resolve(), (width, height))).film:
            stage.film.wait(400)
            for name in wanted:
                if run_of(name) == run:
                    stage.take(name)
    return 0


if __name__ == "__main__":
    sys.exit(main())
