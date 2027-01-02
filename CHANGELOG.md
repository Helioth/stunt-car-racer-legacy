# Changelog

## Version 1.1.0

- **The game also runs on macOS**, from version 10.15: one application for the Macs with a processor of Apple and for those with one of Intel. It uses all the pixels of a Retina screen, and Ctrl, Cmd and F, or the green button, fill the screen.
- On Linux and on Windows nothing changes.

## Version 1.0.1

- The speed bar starts again from the left when the car is faster than the end of the dial, as on the Amiga. In version 1.0.0 it stayed full: with the boost, one no longer saw the car gain speed.
- A saved game which has been damaged, or changed by hand, can no longer make the program read or write outside of its memory. The games saved by the program itself were never concerned.

## Version 1.0.0

First version: the Amiga game of 1989, for Linux and Windows.

- **Single player**: the season in four divisions, the super league, practice, the hall of fame, saved games.
- **Multiplayer**: the championship for two to eight people, one after the other on the same computer.
- **The same race as on the Amiga**: car, opponents, damage and times are calculated with the same numbers, at the same pace, and compared with the original ([how](docs/PORT.md#comparing)). A few errors of the original are corrected ([which ones](docs/PORT.md#what-is-not-the-same)).
- The road is drawn in the definition of the screen, up to 60 pictures per second, or with the pixels of the Amiga (`--amiga`).
- **What the Amiga did not tell is on the screen**: the keys, which each player can choose from the main menu, the two meanings of *Replay*, how to give up a race or a season, how to end a pause.
- Keyboard, gamepad or joystick.
- One package for each system, built and tested by GitHub: an AppImage for Linux, a ZIP archive for Windows.

*Computer Link*, the race between two computers joined by a cable, is missing.
