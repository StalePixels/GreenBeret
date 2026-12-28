# Green Beret Enhancer

A mod of the Spectrum game Green Beret, by Imagine from the Konami arcade game, for the ZX Spectrum Next: a new engine that plays your own copy of the tape, with 256 colours, hardware sprites and smooth movement. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

It keeps the rules, the stages, the texts and the sounds of the original. The program has none of them in it. It reads them from the tape file at the start, and puts new colours over the pictures.

<img src="docs/screenshots/title.png" width="256" height="192" alt="The loading screen in new colours"> <img src="docs/screenshots/trucks.png" width="256" height="192" alt="A flamethrower against a soldier at the missile trucks"> <img src="docs/screenshots/bridge.png" width="256" height="192" alt="Three autogyros at the bridge">

## Get the game

The game is on SPUN, the Next's package manager: [Green Beret Enhancer](https://spun.nextbestnetwork.com/catalogue/f4hek8). On a Next with SPUN:

```
.spun get f4hek8
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/f4hek8/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/green_beret](https://www.stalepixels.com/dev/spooge/green_beret/).

## What you need

- A ZX Spectrum Next with 1 MB of RAM or more.
- `Green Beret.tap`, 49640 bytes, CRC32 `7E6FB584`. If it is not on the card, the program downloads it over WiFi.

Put `GreenBeret.nex` in a folder on the SD card, with the tape file beside it if you have it. Open the NEX in the Browser.

## What is new

- The scenery in colour, with far country behind it that moves at its own speed, and a sky for each stage.
- Each kind of soldier has a uniform of its own, so you can see who comes.
- A new picture on each frame. The game itself runs at the speed of the original, at 50 Hz and at 60 Hz.

## How to play

Get through the missile base, the harbour, the bridge and the prison camp, and rescue the captives. At the end of each stage somebody waits for you.

You have a knife. The men in the brightest uniform bring a flamethrower, a rocket launcher or grenades. Kill one to get his gun.

First choose the controls:

| Key | Controls |
|---|---|
| 1 | keyboard: you choose six keys |
| 2 | Kempston joystick |
| 3 | cursor keys: 5, 6, 7, 8, and 0 to stab |
| 4 | Sinclair joystick: 6, 7, 8, 9, and 0 to stab |

Up jumps, or climbs a ladder. Down lies flat, or climbs down. With a joystick, any letter key shoots the gun. Stab starts the game.

You get one more life at 30000 points, and then at each 70000.

## Build it

You need git, make, Python 3.9 or later, and Docker with the image `z88dk/z88dk:latest`.

```
git submodule update --init
make release
```

The NEX is `build/release/GreenBeret.nex`. [AGENTS.md](AGENTS.md) says how the program works, [docs/map.md](docs/map.md) describes the original, and [test/README.md](test/README.md) has the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
