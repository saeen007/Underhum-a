# UNDERHUM

A side-view puzzle adventure for the M-VAVE FM-1. Nilo is a young river diver. One dusk the mountain above his village stops humming, and everyone he knows stands still. He sets out to start the song again.

This is **test 7**, with three places. SELECT on the title page chooses where to start:

1. **The Still Village**: dusk, a river to swim and dive in, a lamp-shell on its bed, and the moment the hum stops.
2. **The Green**: the jungle. Climb, crawl, push a log, hum to the flowers, swing on vines, and free the first Voice.
3. **The Drowned Steps**: a flooded temple. Two wheels move the water, fish follow the lamp in the dark, three bells ring in the order the wall shows, and the second Voice keeps a clue.

## Controls

| FM-1 | What it does |
|---|---|
| SELECT | A twist and he walks, hands free. The same way again: he runs. A twist back: he stops |
| Highest white key | Jump. Keep going at a ledge and he climbs it. In the river: swim up |
| Second highest white key | Hold to push, pull or take hold. On a vine: climb up |
| Third highest white key | Hold to duck and crawl. On a vine: slide down. In the river: dive |
| SELECT on a vine | Swing: a twist with each swing, back and forth, then jump |
| D, F, G, A, C in the middle | Hum |
| K2, K1 | Look along, look up and down |
| K3 | Closer or wider. The camera also zooms by itself: close for people and big moments, wide for puzzles and views |
| PLAY, HOME | Start or pause, title page |
| PRESET | The FPS line on or off |

## Build

`./sync.sh build` copies the game into `~/fm1-base/underhum`, builds it and pushes `builds/underhum-dev.fwsc`. `./sync.sh host` runs the simulator's playthrough.

Three low white keys (left, duck, right) walk him too, with a black key beside them to run.

The art is painted by code: `python3 underhum/tools/make_art.py` (needs numpy, scipy, Pillow and cairocffi) writes `underhum/art.h`.

GPL-3.0-or-later. Built on [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal. By Junaid Syed.
