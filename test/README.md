# Tests

All of them need the original in `original/`, Python 3.9 or later and a C compiler (`cc`). Their output goes to `build/test/`.

| Test | What it checks |
|---|---|
| `rules/rules.py [SEEDS [PASSES]]` | The rules, on this computer, beside the original's own code in a small Z80 emulator (`rules/z80.h`). Both get the same keys and random numbers. After each pass the player, foes, shots, guns, score, clock and sound must be equal. A game stops where the original writes over its own memory |
| `next/play.py [PASSES]` | All stages on the Next with keys at random, then the same keys in the rules on this computer. The state after each pass must be equal. It also gives the pictures shown and the late ones |
| `next/next.py PROBE [SECONDS] [key=value ...]` | One run on the Next with a probe, a Lua file in `next/` |
| - `whole` | One game: the ends of four stages, the fifth stage, the end of the game and a new one, with the palettes at each stage. It needs the places in the state that `replay size` prints (`next/replay.c`) as pairs |
| - `tour` | A walk through one stage by a man who cannot die, with pictures. It needs the same pairs |
| - `look` | Pictures at given times, and how many passes and pictures there were. `hz=60` for 60 Hz, `tape=none` for the download |
| - `sound` | The length of the speaker's half waves in each frame |
| - `regs` | The video registers, the tilemap and the palettes |
| `../tools/map/check.py` | Every item of the map of the original |

The tests on the Next start the NEX from NextZXOS on a copy of the SD card, and read its memory through the link map. They need these variables of the shell:

| Variable | What it is |
|---|---|
| `GREENBERET_HARNESS` | the folder of pinesy-harness |
| `PINESY_HARNESS_IMAGES` | a folder for the copies of the SD card |
| `GREENBERET_BUILD` | `release`, or `debug` |
