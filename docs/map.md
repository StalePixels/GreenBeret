# The original, mapped

`Green Beret.tap`, 49640 bytes, is a 48K game with a loader of its own. This page has the places of its data and the rules of the game in words. `tools/map/map.json` lists every item, and `tools/map/check.py` checks the list and draws the pictures.

## The tape

| Offset | Length | What |
|---|---|---|
| 24 | 226 | BASIC |
| 275 | 1722 | the loader, for 0x82C0 |
| 2001 | 18 | read and not used |
| 2023 | 6912 | the loading screen |
| 8939 | 10304 | to 0x5B00: scripts, characters, texts, the start |
| 19247 | 20000 | to 0x8800: figures, code, things |
| 39251 | 9000 | to 0xD620: figures |
| 48255 | 1384 | to 0xF948: figures |

Nothing is packed and nothing has a key. After the load, 0x8340 to 0x87FF is 0, and the game starts at 0x8000. The state is at 0xA000 to 0xA172 and at IY = 0xFF82 up.

These bytes have no use that is known: 0x82FF (65), 0x9A9D (35), 0xC34E (2), 6 bytes of 0 after each picture of a mine, 0xCC02 (338, where the start puts its interrupt table), 0xF9B3 (15) and 0xFE32 (126).

## The screen

The play field is columns 2 to 29. The scenery is lines 104 to 167, eight characters high. The sky is above it from line 32, and lines 168 to 175 are the ground. Score, lives and stage are above, and the icons of the gun are at line 176.

## Pictures

All pictures have rows that go right and left in turn, 1 bit for each pixel. Most have four copies, each 2 pixels further right, for the bits 1 and 2 of x.

- **Figures**: the table at 0x5B3F has 36 frames of 4 bytes: picture, half its height, number of its outline in the table at 0xA080. A picture is 32 pixels wide. The outline has a 1 where the background shows. The copies of a frame are the same drawing but for frames 0 to 2 (four steps of a run), 29 (two of a blast), 32 and 33 (four of a dog) and 34 (two of a climb). Frame 2 is the run while the stage moves, and its copies stay in place. Frames 6 to 9, 12, 13, 18, 19 and 35 use only their first copy.
- **Large things**, 56 pixels wide and with no outline: autogyro (0xB7B2 has the copies), parachute (0xB7BA), truck (0xC8B0), flames (0xCB92 and 0xCBCA).
- **Small things**, with outline and picture bytes in pairs: 0xA112 has knife, rocket, bomb and grenade.
- **Noses of the rockets**, 0xA0DC: they stand at line 88, above the scenery.
- **Mines**, 0xA0D4: outline, then two pictures 0x60 bytes apart, at line 162.
- **Characters**: two sets, at 0x7048 and 0x7748. The letters start at 0x7D00.

## The scenery

Each stage has two scripts, one for the upper four characters of a column and one for the lower four. The pairs are at 0x6D87. A script writes characters (0x20 and up) and has these commands:

| Byte | What it does |
|---|---|
| 0 | the stage is over |
| 1 | four colours follow |
| 2 | the colour of this row follows |
| 3 | calls the script with the number that follows, from the table at 0x683C. Each is an object, such as a truck |
| 4 | returns |
| 5 | calls the address that follows |
| 6 | the rest of the column is empty |
| 7, 8 | the start of a loop with its count, and its end |
| 9 | the rest of the column is the character that follows |
| 10 | changes to the other set of characters |
| 11 | one colour for all four rows |

The stages have 240, 390, 364 and 499 columns. The script at 0x708D and 0x70DC is the wall that is shown before each stage.

## Texts

A text is characters and commands: 0 place, 1 direction, 2 size, 3 indent, 4 repeat, 5 colour, 6 letters, 8 code, 9 another text, 10 clear, 11 clear the colours, 13 new line, 14 a step, 15 repeat a text up to its own command 15, 17 set the indent, 18 x, 19 y, 0xFF end. The size `2 4 2` makes letters of double height.

## Time

A pass of the main loop at 0xA37E takes 3 frames, always. In the first half of a pass it draws, and brings mines, throwers, chiefs and parachutes. In the second half the player and the foes act. When the player walks on at the hold line, the stage moves 2 pixels in that pass.

## Places and lists

A place in the stage counts 2 pixels. The right edge starts at 0x70. The table at 0x5B37 leads to 7 lists for each stage: ladders, floors at line 0x50, floors at 0x70, throwers, chiefs, mines, parachutes.

- A ladder is a word: bits 14 and 15 are its kind (0 lower, 1 upper, 2 both), the rest its place. A man is at it when he is 1 to 6 past that place.
- A floor is two words, from and to. A man stands on it when he is past the first and not past the second. The ground at 0x90 holds everywhere.
- The others are words that the right edge must equal. A chief has one more byte: bits 0 and 1 the gun that he carries, the rest his floor.
- Mines and noses are compared with a borrow that is left from the comparison before, so they can come one unit early or late.

## The player

He starts at x 0x40. Keys, from bit 0: right, left, down, up, stab, shoot. He walks 2 pixels in a pass, from 0x10 to the hold line at 0x68.

- **Jump**: 0x39 is the first phase, and 4 are added in each pass. The height is y0 + 0x68 - 2 x wave[phase], and the wave is at 0xCAE0. He keeps the direction that he had. From phase 0x57 on he lands on the next floor below, if one is there. A fall starts at phase 0x79.
- **Ladders**: 4 pixels in a pass.
- **Down** makes him lie, 12 lines lower, at a multiple of 8.
- **Stab**: the knife is out for one pass and he stands still for two. It is 8 wide and 2 high.
- He dies from any foe, shot, bomb or mine that he meets. This takes 40 passes.

## Guns

A dead chief leaves his gun. There are 3 rounds of flame, or 4 of the others, and one more when a round is still flying.

1. Flame: 56 x 8 pixels, moves 8 in a pass from a multiple of 8.
2. Rocket: moves 6 in a pass.
3. Grenade: goes up and falls along the wave, 4 pixels in a pass, and bursts on a floor. The blast reaches 32 pixels to the left and up to 80 wide.

A round goes on through what it hits.

## Foes

There are five places for foes. The first three are for those who come at the edges, and the first of them is kept free when a chief or a man with a parachute comes. The other two are for throwers and for those who come when the first three are taken.

| Number | Who | What he does | Points |
|---|---|---|---|
| 0 | runner | goes to the player's floor by ladders, and stops to shoot | 200 |
| 1 | gunner | runs on | 150 |
| 2 | jumper | hops to the player and kicks | 250 |
| 3 | thrower | stays, and throws bombs when his turn comes | 300 |
| 4 | parachute | shoots down | 0 |
| 5, 10 | a runner who aims, and who has shot | | 150, 200 |
| 6 | leaves the screen | | 150 |
| 7 | the kick | | 350 |
| 8 | chief | brings a gun | 1000 |
| 9, 14 | dying | 4 passes | |
| 11 to 13 | dog: runs, runs back, jumps | | 200 |

A foe moves 3 to the right or 2 to the left in a pass, or 4 and 3 when he is a fast one, and 2 less while the stage moves.

A new foe comes when a count ends. It starts at 20 passes. His side, his kind and his floor come from random bits and from the floors at that edge. A clock makes jumpers more frequent when the player stays where he is.

## The ends of the stages

When the script is over, the player can go on to x 0xA0 (first stage) or 0xD8. When all foes have gone, the end begins.

1. A truck comes and 17 men get out.
2. Dogs in groups of 4 from the left and the right in turn, 8 times, with a gunner in each group.
3. Three autogyros. The first that is left follows the player. A stab or a rocket brings one down for 2000 points.
4. Three men with flames, one after the other. They can crouch.

After four stages there is one more life, and foes come faster.

## Random numbers

Three bytes at 0xFFDC are a shift register. It takes one step for each foe in each pass. Three more at 0xFF8B step while the loop waits for the interrupt, so they depend on the time.

## Lives and score

Three lives. One more at 30000 points and then at each 70000. The best score starts at 33000. Stages are counted on after the fourth.

## Sound

The speaker plays while the loop waits for the interrupt. A sound is a row of bytes, one for each of the two waits in a pass. Bits 7 to 1 are half a wave, 27 n + 19 T-states, and bit 0 makes the low half random. A sound with a higher number is not stopped by a lower one.

| Number | When |
|---|---|
| 1 | jump |
| 2 | a foe falls |
| 3 | shot |
| 4 | a jumper lands |
| 5 | kick, a dog dies, the truck |
| 6 | autogyros |
| 7 | rocket or grenade |
| 8 | stab, a foe dies |
| 9 | blast, the player dies |

A flame and a bomb in the air have a noise of their own when no sound plays.

## Faults

The new game has these too, but for the last one.

- A grenade on a dog adds points from the wrong place, and the score can show characters that are no digits.
- A dying player who gets a gun can fire it, from a wrong place.
- A foe that is hit by two things in one pass dies twice.
- When the player lies down beside a ladder and then presses up at once, he can hold a ladder that is not there. He falls through the ground, and the original writes over itself and stops. In the new game the ground holds him.
