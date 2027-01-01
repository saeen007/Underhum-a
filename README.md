# UNDERHUM

A side-view puzzle adventure for the M-VAVE FM-1. Nilo is a young river diver. One dusk the mountain above his village stops humming, and everyone he knows stands still. He sets out to start the song again.

![The title page](docs/img/title.png)

This is **Part One, version 1.1**: four chapters in fourteen places, up to the turn of the story. A place opens when the one before it is finished, and SELECT on the title page chooses among the open ones. Want them all? On the title page, play Nilo's five notes from low to high: D F G A C.

**[Play it in the browser](https://saeen007.github.io/Underhum-a/play/)** · **[Trailer](https://github.com/saeen007/Underhum-a/blob/main/docs/underhum_trailer.mp4)** · **[Cheat sheet](https://saeen007.github.io/Underhum-a/cheatsheet/)** · **[Download](https://github.com/saeen007/Underhum-a/releases/latest)**

## Install

1. Download `underhum-1.1.fwsc` from the [latest release](https://github.com/saeen007/Underhum-a/releases/latest).
2. Connect the FM-1 to a computer with a USB cable that carries data, and open [The Firmware Hub](https://thefirmwarehub.com) in Chrome or Edge.
3. Install the file, and leave the cable in until the FM-1 starts again.

To go back, or on to another firmware, install that one the same way.

UNDERHUM is a game: it does not read, play or change the projects, sounds or samples of other firmwares. **Back them up before you install it.** It keeps only its own settings, how far you have come and the carvings you have found.

## The places

| | Place | What is there |
|---|---|---|
| 1.1 | The Still Village | The last evening: Woof runs off west and Nilo gives chase (walk, run, jump, climb, grab, duck), a hole behind a crate, home again; the village hums, and Oda drops her lamp-shell in the river. Then the hum stops |
| 1.2 | The Reed Beds | A weir with a gate under water, the first Tall One close to, a crate that floats |
| 1.3 | The Old Mill | Plates, lifts and crates, and somebody tall on the ground floor |
| 2.1 | The Green | Climb, crawl, push a log, hum to the flowers, swing, and answer a stone that sings |
| 2.2 | The Hollow | A tree that keeps a sound, flowers that each know one note, and a crate that must cross two of them |
| 2.3 | The Listening Stones | Nilo learns the echo: the mountain repeats what he does, once. People sang here in threes; he is one |
| 2.4 | The Canopy | Vines over nothing, and the first Voice |
| 3.1 | The Sunken Court | A song that calls the wrong listener, and water that is right high and right low, but not at once |
| 3.2 | The Held Breath | The dog runs ahead and gets stuck. Nilo learns the stillness: for five seconds nothing moves but him. Then three floors, two lifts that pass each other, and one ring to cross both |
| 3.3 | The Drowned Steps | A crate the rising water presses against a plate, two wheels, a deep flooded hall whose round door is gripped by weed, with three shoals of shy, hungry fish to herd to it, three bells, and the second Voice |
| 4.1 | The Lake Below | A choir of jellyfish that becomes his stair, a dark tunnel from breath to breath, and a song for two |
| 4.2 | The Hall of Mirrors | Polished shells that turn a sunbeam, over and under water, and a choir in a mirror |
| 4.3 | The Workshop | The great wall, a bench he knows, a shell that floats, everything he has learned at once, the third Voice, and the lake coming in |
| 4.4 | The Shore | Only to see |

Woof, a small dog, goes with him. It is no part of any puzzle, but it hears the Tall Ones first.

The game never gives a hint by itself. **GLO** gives a nudge; GLO again gives the answer. Eight carvings are hidden along the way; together they tell the other half of the story. **GLO** on the title page shows the ones you have found, and where the others are.

## Controls

| FM-1 | What it does |
|---|---|
| SEL button | Settings: move Nilo with a twist of the knob, by turning it all the time, or with the keys |
| SELECT | A twist and he walks, hands free. The same way again: he runs. A twist back: he stops |
| Highest white key | Jump. Keep going at a ledge and he climbs it. In the river: swim up |
| The black key between those two | A closer look: hold it, or tap to keep it and tap again to let go |
| Second highest white key | Hold to push, pull or take hold. On a vine: climb up |
| Third highest white key | Hold to duck and crawl. On a vine: slide down. In the river: dive |
| SELECT on a vine | Swing: a twist with each swing, back and forth, then jump |
| The black key left of duck | Ability: in a ring of stones the echo, under an old bell the stillness. The light at his shoulder shows that it works here |
| D, F, G, A, C in the middle | Hum |
| K2, K1 | Look along, look up and down |
| K3 | Closer or wider. The camera also zooms by itself: close for people and big moments, wide for puzzles and views |
| GLO | A hint, only when you ask. Again: the answer |
| PLAY, HOME | Start or pause, title page |
| PRESET | The FPS line on or off |

## Build

`./sync.sh build` copies the game into `~/fm1-base/underhum`, builds it and pushes `builds/underhum-dev.fwsc`. `./sync.sh host` runs the simulator's playthrough.

The first three white keys at the left end (left, duck, right) walk him in every setting, with a black key beside them to run.

The art is painted by code: `python3 underhum/tools/make_art.py` (needs numpy, scipy, Pillow and cairocffi) writes `underhum/art.h`.

## Sound

Every sound and all the music are made by the FM-1 as you play. There are no samples or recordings in it.

## Credits

By Junaid Syed. GPL-3.0-or-later. Built on [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal. The type is Barlow, by Jeremy Tribby (SIL Open Font License).
