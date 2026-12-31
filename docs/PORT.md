# How the game was ported

- [In short](#in-short)
- [Reading the original](#reading-the-original)
- [Writing it again](#writing-it-again)
- [Comparing](#comparing)
- [What is not the same](#what-is-not-the-same)
- [What could not be checked](#what-could-not-be-checked)

## In short

1. The pictures, the tracks and the sounds were taken from the Amiga disk.
2. The program was read in its disassembled form: what a 68000 processor executes, one instruction per line.
3. Each part was written again in C++ from what this program does.
4. Each part was then run side by side with the original, on the same keys, until both gave the same values and the same pictures.

The fourth step is what makes the difference with a remake based on observation. A mistake of one unit in the weight of the car is found at the first update of a race.

## Reading the original

The disk is packed and protected, so nothing can be read from it directly. [`tools/extract_amiga.py`](../tools/extract_amiga.py) starts it in an emulator, vAmiga, and copies the memory of the emulated Amiga twice: while the loading picture is shown, then in the first menu. The pictures, the font, the eight tracks and the seven sounds are read from these copies. To run it again you need your own disk image and a Kickstart 1.3; the result is the content of `data/`, to the byte.

The program was not disassembled from nothing. A disassembly of 27,000 lines already existed, whose author had given names to the routines and to the variables, and explained many of them. Andrew Copland published it in 2012 with the *Stunt Car Remake* project, after receiving it from Daniel Vernon. This port owes it a lot. That listing is neither copied nor translated here, and it is not in this repository.

The listing says what the program does, not always why. Whenever there was a doubt, the program on the disk had the last word.

## Writing it again

The C++ program is not a line by line translation. It is organised by subject, a file for each: the player's car, the opponent, the road, the damage, the season. What had to be kept is the arithmetic. The Amiga calculates with 16-bit words, tables of sines, and divisions which lose their last digits. All these losses add up, so the same bits must be lost at the same places ([`src/AmigaMath.h`](../src/AmigaMath.h)). The same goes for the random numbers: each one drawn too many or too few would change the rest of the race.

The stop watch of the game counts 13 hundredths of a second at each update, but an Amiga 500 is rarely that fast. It starts an update once it has drawn the one before: the more there is to draw, the longer it takes. This was measured on an emulated Amiga which is exact to the clock cycle: 43,065 updates in 36 races. An update lasts 0.12 second at least, 0.146 on average, and up to 0.44 in the dust beside the road: about 7 updates per second. Here the program counts what the Amiga would have to draw and waits as long ([`src/Pace.cpp`](../src/Pace.cpp)): each of these races lasts as long as with the original, within 3 %. The engine and the wheels turn at each picture of the screen of the Amiga, 49.92 times per second.

The road is drawn in two ways, from the same shapes:

- `--amiga` cuts each line into pixels in the same way as the original.
- The normal view draws them in the definition of the screen. Between two updates the car and the road are placed at intermediate positions, up to 60 times per second. This is an addition: the Amiga showed nothing between two updates. It has no effect on the race.

## Comparing

A 68000 emulator executes the routines of the original, as they are in the memory of the running game. The new program receives the same keys, and both are compared at each step.

| Compared | How much | Differences |
| --- | --- | --- |
| Races: after each update, 309 values of the cars, the damage, the clocks, the random numbers and the sounds | 45,000 races on the eight tracks, 22 million updates | the speed bar, [on purpose](#what-is-not-the-same) |
| Pictures of the races, with `--amiga` | 139,965 pictures in 112 races | 0.14 pixel out of 62,080 on average; 34 pictures with 100 to 1,074 |
| Seasons and menus of one person, screens and tables | 1,800 seasons, then 96,000 keys pressed at random: 140,000 screens | none, but for [what was added](#what-is-not-the-same) |
| Championship of two to eight people, screens and tables | 45,000 screens and the results of 3,900 races | none, but for [what was added](#what-is-not-the-same) |
| Arithmetic | all the sines, a million distances | none |

In the races the cars were driven in fifteen ways, among them backwards, along the edge and against the opponent. Some states which are rare in a race were also forced on both sides: high speeds, falls, the last hole, a lap of more than nine minutes.

Every instruction which the 68000 executed was noted, to know what had not been compared yet. Of those which calculate the race, 97 % were executed. The others were read one by one: they never run, or belong to the race between two computers, or wait for something which none of the eight tracks can bring about.

Such a comparison finds what no player would notice. The last mistake was four values out of 2,048 in a table of distances, too high by one: it moved the car on the road by one unit, once in some millions of updates. All the races of the final version give the same values as the original.

The few pictures which differ belong to long flights: the edge of a wall seen from very near is not quite at the same place, or the Amiga leaves out the mountains.

The sounds have been compared in another way, in the emulated Amiga: what the four voices play during two races. The program asks for the same sounds in the same order, with the same volumes and heights, and the notes of the engine follow each other in the same way. A voice of the Amiga which is already playing only takes a new sample at the end of its own one, whatever the game asks for: this is why the noise beside the road is steady.

This comparison needs the original game, so it cannot be in this repository. What it recorded is in `tests/reference`: eight races with the time of each of their 5,770 updates, sixty seasons of one person and forty-two of several people, 93 pictures of these races, 48 screens and 32 views of the tracks. `make test` plays all this again and compares. It also drives the same eight races with 5, 24, 60 and 144 pictures per second, and at an uneven pace: each update still has the values of the original, and the race lasts as long.

## What is not the same

*Computer Link* is missing: a race between two computers joined by a cable.

**Errors of the Amiga version, corrected here**

- The speed bar stays full above its end. On the Amiga it falls back to its beginning, which happens with the boost in the super league.
- In a fast reverse the same bar stays empty. On the Amiga it fills up, as at full speed.
- After a hall of fame has been saved or loaded, *Replay* still goes back to the beginning of the season. On the Amiga it then stays where one is.
- A championship which has been saved comes back as it was. The Amiga forgot its division, its league and its season.
- Escape in the list of the saved games goes back to the menu. The Amiga showed the portraits, as if a game had been loaded.
- A championship loaded after a game for one person shows all its people. On the Amiga, a driver of the computer could take the place of one of them in the tables.
- The mountains are always there. The Amiga leaves them out when a picture has too many edges for its memory.
- Every key pressed in the menus counts. The Amiga ignored the joystick for a third of a second after each movement.
- A letter typed in the name of a saved game goes to its end. On the Amiga it filled the first space instead, and erased the end.

**What the Amiga did not tell, and the screens now say**

- *Replay*: on the Amiga it goes back to the beginning of the last season without a word, and starts another game if F1 is held down. Here it asks which of the two you want.
- The keys: on the Amiga, F1 during a pause asks for five keys, and only O ends the pause. Here a line tells it during the pause, and the main menu shows the keys too. They are kept with the name of the player.
- F1 on the card of a race gives up the season, and Escape leaves a race: both are written.
- The hall of fame can be saved, under a name which begins with `HALL`: only the manual of the Amiga told it.
- The division of a championship: on the Amiga it was always division 4, unless one loaded the saved game of one person first. Here a line of the menu chooses it.
- A championship needs two people: the Amiga showed the same menu again without a word.
- How to go back, to save and to load.

**What is different on purpose**

- On the Amiga the space bar brakes with the boost. Here it is the button of the joystick, for those who drive with the arrows; the key which brakes with the boost is Backspace, unless you choose another one.
- The first menu has a line to quit. The Amiga was switched off instead.
- Escape is remembered until the car touches the road. On the Amiga it had to be held.
- The seasons are saved in files, not on a disk.
- The race slows down as on the Amiga when there is much to draw, but little by little: the small jolts from one update to the next one are left out. Without `--amiga`, the clouds of dust beside the road do not slow it down either. On the Amiga they made the updates longer, 0.19 second on average and up to 0.44: this was a lack of pictures per second.
- The black pauses while the Amiga unpacks a picture, up to 0.4 second, are not reproduced, and the picture of a track comes at once.
- Below the pictures of the tracks, the copy of the disk used here shows a line written by those who removed its protection. It was replaced by the instructions.
- Without `--amiga`, the edges of the road are smooth and may be one pixel away from those of the original.

## What could not be checked

- **A real Amiga.** All the measures come from emulators: one of the 68000 for the values and the pictures, vAmiga for the times and the sounds.
- **By ear.** The sounds were compared as curves.
- **The view without `--amiga`**: the original has nothing to compare it with. It is made from the same shapes. A search through 240 races found no part of the road which appears between two updates and is in neither of them.
- **The race between two computers**, which is missing here.
- **The number of random numbers drawn while a menu waits**: it depends on how long the player waits, on the Amiga too.
