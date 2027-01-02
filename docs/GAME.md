# How to play

- [A race](#a-race)
- [The keys](#the-keys)
- [The dashboard](#the-dashboard)
- [Damage](#damage)
- [The season](#the-season)
- [Multiplayer](#multiplayer)
- [Practice and the hall of fame](#practice-and-the-hall-of-fame)
- [Saved games](#saved-games)

The controls are in the [README](../README.md#controls).

## A race

A crane lowers your car above the road, beside your opponent's. When *Drop start* is written, both cars are about to fall: accelerate. From then on the car accelerates by itself, until you brake. The race lasts three laps.

The road has no barriers. If you leave it, the crane picks you up, puts you back above the place where you left it, and waits for the boost button (*Press fire*). The clock does not wait.

Speed is what the game is about. Too slow, and you do not reach the other side of a gap; too fast, and you land hard or beside the road. In the air, only the speed at the take-off counts.

The boost makes the car accelerate much more. Its reserve depends on the track, and does not come back during a race.

Some opponents push you, some get in your way, some mostly like to drive on two wheels.

## The keys

The arrows and Space stand for the joystick of the Amiga and its button. They always work. The original also has five keys of its own, and each player can have different ones:

| | At first |
| --- | --- |
| Steer left, steer right | S, D |
| Accelerate + boost | Return |
| Brake + boost | Backspace |
| Brake | the key beside Return: `\` or `#` |

F1 in the main menu shows them. Choose a line, press Return, then the new key. If it had another use, the two keys change places. *The usual keys* gives back the first ones. The keys are kept with your name and come back when you type it again. In [Multiplayer](#multiplayer), the left and right arrows go from one player to the next.

You can also change them in the middle of a race, as on the Amiga: press P, then F1, and answer the five questions twice.

On the Amiga the space bar braked with the boost. If your fingers remember it, choose Space for *Brake + boost*: Shift still gives the boost alone.

## The dashboard

| Where | What |
| --- | --- |
| Left, first line | after `L`, the lap; after `B`, what remains of the boost, shown once some of it is used |
| Left, second line | the distance to your opponent, with a minus sign when he is behind you |
| Middle | the speed, in miles per hour. At 250 the yellow line starts again from the left: add 210 to what it then shows |
| Right, first line | the time of this lap |
| Right, second line | the best lap of the race |
| Left light, a flag | lit while you are winning |
| Right light, a stopwatch | lit when the best lap is yours |
| Above your head | the crack, which grows from left to right |

## Damage

Each hard landing makes the crack longer in the bar above your head. When it reaches the other side, the car is a wreck and the race is lost.

The crack is repaired before the next race. But the hardest shocks also make holes in the bar, and a crack crosses a hole at once. The holes stay with you from one race and from one season to the next. They are only repaired in division 4, or when you win the league.

## The season

Twelve drivers share four divisions, three in each. In a season you meet each of the two others of your division twice, once on each track. The winner of a race gets two points, and the best lap is worth one point. Between two drivers with the same points, the wins decide, then luck. At the end of the season the first of each division goes up, and the last one goes down.

| Division | Tracks |
| --- | --- |
| 4, where you start | The Little Ramp, The Hump Back |
| 3 | The Stepping Stones, The Big Ramp |
| 2 | The High Jump, The Roller Coaster |
| 1 | The Ski Jump, The Draw Bridge |

Win division 1 and you enter the super league: the same tracks again from division 4, with stronger engines and other colours.

F1 on the card of a race gives up the rest of the season.

## Multiplayer

Two to eight people play, one after the other on the same computer. Type a name, then *Enter another driver* or *Continue*. The line below, *Race in DIVISION 4*, chooses the tracks: any division, in the standard league or in the super league. Escape in the main menu shows it again, to change between two seasons.

A season has two rounds, one on each track of the division. In a round, everyone races once against the same driver of the computer: two points for beating him, one point for the best lap of the race. When all have raced, the best race time among the people is worth two points more, and their best lap one point more. There is no race time without three whole laps. The second round has another opponent.

In the table the points come first, then the wins, then the order of the names.

After the fourth season, which is announced as *Final season*, all start again from zero. The holes in the bar stay with each person until then. F1 on the card of a race gives up the rest of the round: the computer wins it.

## Practice and the hall of fame

*Practise* lets you drive alone on any track, for as long as you like. Nothing is kept from it, neither the times nor the damage.

The hall of fame keeps the best lap and the best race of the seasons on each track. It has one page for each league, and shows the one where you are.

Before a race, the arrows turn the picture of the track, to look at it from its four sides.

## Saved games

*Load/Save/Replay* keeps up to thirty games. Choose a place, type a name, press Return.

- The name of a championship of several people begins with `MP`.
- Under a name which begins with `HALL`, it is the hall of fame which is saved (in a championship, first erase the `MP`). Loading it, for instance on another computer, adds its times to yours: the best ones of both are kept.
- *Replay* needs no saved game. It goes back to the beginning of the last season or of the championship, or starts another game.

They are text files, with the hall of fame, in `~/.local/share/stuntcarracer` on Linux, in `~/Library/Application Support/stuntcarracer` on macOS and in `%APPDATA%\stuntcarracer` on Windows. Nothing else is written on your computer. Delete this folder to forget everything.
