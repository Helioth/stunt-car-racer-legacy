# Stunt Car Racer Legacy

**The Amiga racing game of 1989, for Linux and Windows.** The original program was read in its disassembled form, then written again in C++, rule by rule. The cars move with the same numbers as on the Amiga, down to the last bit.

![On the Roller Coaster, behind an opponent who climbs the first wall](docs/race.png)

A car hung from a crane, a road without barriers high above the ground, and a boost which is always tempting.

- The league with its four divisions, the super league, practice, the hall of fame and saved games.
- The championship for two to eight people, one after the other on the same computer.
- The road in the full definition of your screen, up to 60 pictures per second. The race itself keeps the pace of the Amiga.
- `--amiga` gives back the pixels of the original.
- Keyboard, gamepad or joystick.

![The main menu, the drivers of the league, the card of a race and the table of a championship](docs/menus.png)

*Computer Link*, the race between two computers joined by a cable, is the only part of the original which is missing.

## Installation

Download the package of your system from the [latest release](https://github.com/Helioth/stunt-car-racer-legacy/releases/latest). Nothing else has to be installed.

| | Linux, 64 bits | Windows 10 or 11, 64 bits |
| --- | --- | --- |
| Install | download the `.AppImage`, make it executable (`chmod +x`, or the properties of the file), start it | download the `.zip`, extract the whole folder, start `stuntcarracer.exe` |
| Update | replace the file | replace the folder |
| Remove | delete the file | delete the folder |

Your [saved games](docs/GAME.md#saved-games) are elsewhere: replacing or removing the game keeps them. The packages are not signed, so Windows may ask for a confirmation at the first start (*More information*, then *Run anyway*). `SHA256SUMS.txt` lets you check what you downloaded.

The Linux package needs a system of 2022 or later. It was started in Debian 12 and 13, Ubuntu 22.04, 24.04 and 26.04, Fedora 45, openSUSE Tumbleweed and Arch Linux, in containers with a virtual screen.

## Controls

| | Keyboard | Gamepad | Joystick |
| --- | --- | --- | --- |
| Steer | ← → | stick or cross | sideways |
| Accelerate | ↑ | right trigger, or stick upwards | forwards |
| Brake | ↓ | left trigger, or stick downwards | backwards |
| Boost | Space or Shift | A or X | any button |
| Pause | P | Start | |
| Leave the race | Escape | Back | |
| Full screen | F11, or Alt and Return | | |

The keyboard of the original has five more keys, which each player can choose: **F1 in the main menu shows and changes them**. At first these are S and D to steer, Return to accelerate with the boost, Backspace to brake with the boost, and the key beside Return to brake.

In the menus, the arrows or the figures choose, Space or Return confirms, Escape goes back. **To quit**, take *Quit the Game* in the first menu, or press Escape in the main menu.

| Option | |
| --- | --- |
| `-f`, `--fullscreen` | fill the screen |
| `-a`, `--amiga` | the pixels of the Amiga, and only the pictures which it showed |
| `-r`, `--rough` | no smooth edges, for a slow graphics card |
| `-s`, `--silent` | no sound |

## Documentation

| | |
| --- | --- |
| [docs/GAME.md](docs/GAME.md) | how to play: the dashboard, the league, the championship for several people, saved games |
| [docs/PORT.md](docs/PORT.md) | how the game was ported and compared with the original, and what is not the same |
| [CHANGELOG.md](CHANGELOG.md) | what changed in each version |

## Build

You need CMake and a compiler with C++17.

On Linux, with SDL 2 and OpenGL (these are the packages of Debian, Ubuntu and Linux Mint):

```bash
sudo apt install g++ make cmake libsdl2-dev libgl-dev
git clone https://github.com/Helioth/stunt-car-racer-legacy.git
cd stunt-car-racer-legacy
make
build/stuntcarracer
```

`sudo make install` adds the game to the menu of the desktop.

On Windows, with Visual Studio 2022. CMake fetches SDL 2:

```
cmake -S . -B build -A x64
cmake --build build --config Release
build\Release\stuntcarracer.exe
```

`make test`, or `ctest --test-dir build -C Release` on Windows, runs all the tests in a few seconds. They need Python 3 and Pillow. GitHub runs them on both systems at each push.

| Folder | |
| --- | --- |
| `src/` | the game |
| `data/` | pictures, tracks and sounds, extracted from the Amiga disk |
| `tests/` | what checks that the game is still the same as the original |
| `tools/` | the program which extracts the data, and the icon |
| `packaging/` | what makes the packages |

## Contributing

Bug reports and pull requests are welcome, one subject at a time, with the tests passing. The aim is the game of 1989, nothing more: a change of the race, of the rules or of the screens must bring it closer to the original, so tell how you know what the original does. Never attach the original program, its disk or a Kickstart.

## Licence

The program is under the [MIT licence](LICENSE). By Helioth.

*Stunt Car Racer* was written by Geoff Crammond and published by MicroStyle in 1989. Its name, and the pictures, tracks and sounds in `data/` and `tests/reference/`, belong to their owners: the MIT licence does not cover them. This project is made by an amateur, for no profit, and has no link with them. If you own these rights and want something changed or removed, please open an issue.
