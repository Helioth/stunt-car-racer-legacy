# Stunt Car Racer Legacy

**The Amiga racing game of 1989, for Linux, macOS and Windows.** The original program was read in its disassembled form, then written again in C++, rule by rule. The cars move with the same numbers as on the Amiga, down to the last bit.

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

| | Linux, 64 bits | macOS, processor of Apple or Intel | Windows 10 or 11, 64 bits |
| --- | --- | --- | --- |
| Install | download the `.AppImage`, make it executable (`chmod +x`, or the properties of the file), start it | download the `macos` `.zip`, open it, put the application into *Applications*, [start it](#the-first-start-on-a-mac) | download the `windows` `.zip`, extract the whole folder, start `stuntcarracer.exe` |
| Update | replace the file | replace the application | replace the folder |
| Remove | delete the file | delete the application | delete the folder |

Your [saved games](docs/GAME.md#saved-games) are elsewhere: replacing or removing the game keeps them. `SHA256SUMS.txt` lets you check what you downloaded.

The packages are not signed. Windows may ask for a confirmation at the first start: *More information*, then *Run anyway*. macOS refuses the first start of each version, until you allow it.

### The first start on a Mac

1. Start the game, and close the message with *Done*.
2. In *System Settings*, open *Privacy & Security*, scroll down to the name of the game and click *Open Anyway*.
3. Confirm with *Open Anyway*, then with your password. From then on the game starts like any other application.

### Where it was tried

- **Linux**: Debian 12 and 13, Ubuntu 22.04, 24.04 and 26.04, Fedora 45, openSUSE Tumbleweed and Arch Linux, in containers with a virtual screen. It needs a system of 2022 or later.
- **macOS**: versions 15, 26 and 27 with a processor of Apple, version 15 with one of Intel, on the virtual Macs of GitHub. It is made for macOS 10.15 and later.
- **Windows**: on the machines of GitHub, and with Wine on Linux.

The game has not been on a real Mac yet, and nobody has played for long on a real computer with Windows. If you do, please [tell how it runs](https://github.com/Helioth/stunt-car-racer-legacy/issues), even when all is well.

## Controls

| | Keyboard | Gamepad | Joystick |
| --- | --- | --- | --- |
| Steer | ← → | stick or cross | sideways |
| Accelerate | ↑ | right trigger, or stick upwards | forwards |
| Brake | ↓ | left trigger, or stick downwards | backwards |
| Boost | Space or Shift | A or X | any button |
| Pause | P | Start | |
| Leave the race | Escape | Back | |
| Full screen | F11, or Alt and Return. On a Mac: Ctrl, Cmd and F, or the green button | | |

The keyboard of the original has five more keys, which each player can choose: **F1 in the main menu shows and changes them**. At first these are S and D to steer, Return to accelerate with the boost, Backspace to brake with the boost, and the key beside Return to brake. On a Mac, Backspace is the key above Return, and F1 may need the Fn key.

In the menus, the arrows or the figures choose, Space or Return confirms, Escape goes back. **To quit**, take *Quit the Game* in the first menu, or press Escape in the main menu.

| Option | |
| --- | --- |
| `-f`, `--fullscreen` | fill the screen |
| `-a`, `--amiga` | the pixels of the Amiga, and only the pictures which it showed |
| `-r`, `--rough` | no smooth edges, for a slow graphics card |
| `-s`, `--silent` | no sound |

On a Mac, the terminal gives them in this way: `open -a "Stunt Car Racer Legacy" --args --amiga`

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

On macOS, with the command line tools of Xcode (`xcode-select --install`) and CMake (`brew install cmake`). It fetches SDL 2 and builds it with the game:

```bash
make
open build/stuntcarracer.app
```

`make install` puts the application into *Applications*.

On Windows, with Visual Studio 2022. CMake fetches SDL 2:

```
cmake -S . -B build -A x64
cmake --build build --config Release
build\Release\stuntcarracer.exe
```

`make test`, or `ctest --test-dir build -C Release` on Windows, runs all the tests in a few seconds. They need Python 3 and Pillow. GitHub runs them on the three systems at each push.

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
