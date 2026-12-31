/**************************************************************************

    Race.cpp - One race, or practice alone on the track

 **************************************************************************/

#include <algorithm>
#include "AmigaMath.h"
#include "Cockpit.h"
#include "Damage.h"
#include "Driving.h"
#include "Opponent.h"
#include "Race.h"

#define UPDATE_TIME				(13)	// hundredths of a second
#define LONGEST_CLOCK			(10 * 6000)
#define COUNTED_UPDATES			(238)	// out of 256, for the countdowns
#define LAP_AFTER_THE_RACE		(4)
#define SHOW_LAP_UPDATES		(27)
#define FINISH_UPDATES			(44)
#define HIDDEN_UPDATES			(3)		// the last ones, before the last message
#define WRECK_UPDATES			(60)
#define LANDING_UPDATES			(6)		// the last ones wait until the car is on the road
#define WRECK_HEIGHT			(0x200)
#define CRANE_LEVEL				(0x200)	// height under which the car stays flat

#define SPEED_BAR_START			(0x1100)
#define SPEED_BAR_WIDTH			(128)

RaceState race;
static int updates_part;				// of COUNTED_UPDATES
static int crane_prompt;				// the last one


/*	======================================================================================= */
/*	Laps																					*/
/*	======================================================================================= */

// The minutes stop at 9.  The dashboard only changes with the seconds
static void AddTime( int car_number, int time )
{
	int &clock = race.clock[car_number];
	const int second = clock / 100;

	clock += time;
	const bool next_second = (clock / 100 != second);
	if (clock >= LONGEST_CLOCK)
		clock -= 6000;
	if (next_second && (car_number == PLAYER) && race.lap[PLAYER] && !race.shown_lap_countdown)
	{
		race.shown_time = clock;
		race.shown_time_in_full = false;
	}
}

static void ShowBestLap( void )
{
	race.shown_best_lap = race.best_lap;
	race.shown_best_by_player = !race.best_lap_by_opponent;
}

static void EndOfPlayersLap( int time )
{
	race.player_best_lap = std::min(race.player_best_lap, time);
	race.player_total += time;
	if (race.lap[PLAYER] == LAP_AFTER_THE_RACE)
		race.player_race_time = race.player_total;
	race.shown_time = time;
	race.shown_time_in_full = true;
	race.shown_lap_countdown = SHOW_LAP_UPDATES;
}

static void StartOfNewLap( int car_number )
{
	const bool player = (car_number == PLAYER);
	const int section = player ? car.section : opponent.section;

	if (player && car.far_from_track)
		return;
	if (race.on_first_half[car_number])
	{
		if (section == road.half_lap_section)
			race.on_first_half[car_number] = false;
		return;
	}
	if (section != road.finish_section)
		return;

	race.on_first_half[car_number] = true;
	if (++race.lap[car_number] > 1)
	{
		// the part of the update after the line belongs to the next lap
		const int distance = player ? car.in_section : opponent.in_section;
		if (!(distance & 0xff00))
			AddTime(car_number, ((0xff - LowByte(distance)) * UPDATE_TIME) >> 8);

		const int time = race.clock[car_number];
		if (player)
			EndOfPlayersLap(time);
		if (time < race.best_lap)
		{
			race.best_lap = time;
			race.best_lap_by_opponent = !player;
			if (!player)
			{
				race.shown_lap_countdown = 0;
				ShowBestLap();
			}
		}
	}
	race.clock[car_number] = 0;
}

static void TestEndOfRace( int car_number )
{
	if (race.laps_when_finished || (race.lap[car_number] != LAP_AFTER_THE_RACE))
		return;
	race.laps_when_finished = LAP_AFTER_THE_RACE;
	if (!race.end_countdown)
		race.end_countdown = FINISH_UPDATES;
	race.winning = PlayerIsWinning(race.lap[PLAYER], race.lap[OPPONENT]);
	if (!race.winning)
		race.lost = true;
	race.prompt = !race.winning ? PROMPT_RACE_LOST : race.practice ? PROMPT_LAPS_OVER : PROMPT_RACE_WON;
}

static void CountDownToEnd( void )
{
	if (race.ending || !race.end_countdown)
		return;
	race.white_prompt = (race.end_countdown >> 2) & 1;
	if (!car.chains && !car.touching_road && (race.end_countdown < LANDING_UPDATES))
		return;
	if (!driving_rules.skipped && (--race.end_countdown == 0))
		race.ending = true;
}

static void UpdateLaps( void )
{
	// Most of the countdowns skip about one update out of fourteen
	updates_part += COUNTED_UPDATES;
	driving_rules.skipped = (updates_part < 256);
	updates_part &= 0xff;

	if (race.shown_lap_countdown && (--race.shown_lap_countdown == 0))
		ShowBestLap();
	if (!race.practice)
	{
		AddTime(OPPONENT, UPDATE_TIME);
		StartOfNewLap(OPPONENT);
	}
	AddTime(PLAYER, UPDATE_TIME);
	StartOfNewLap(PLAYER);
	TestEndOfRace(OPPONENT);
	TestEndOfRace(PLAYER);
	if (car.flat_only)
		CountDownToEnd();
	CountDownToEnd();
}


/*	======================================================================================= */
/*	One update																				*/
/*	======================================================================================= */

static void ShowPrompt( void )
{
	const bool hidden = race.ending || (race.end_countdown && (race.end_countdown < HIDDEN_UPDATES));

	race.shown_prompt = (hidden && (race.prompt != PROMPT_PRESS_FIRE)) ? PROMPT_NONE : race.prompt;
	race.shown_in_white = race.white_prompt;
}

static void MoveOnRoad( void )
{
	const bool on_road = FindRoadUnderCar();
	MoveOpponent(on_road);
	UpdateCockpit();
	ShowPrompt();
}

// In the original it falls back to its beginning when a car of the super league is faster than its end
static void UpdateSpeedBar( void )
{
	const int bar = (std::max(car.speed - SPEED_BAR_START, 0) * 183) >> 15;
	race.speed_bar = std::min(bar, SPEED_BAR_WIDTH - 1);
}

static void UpdateDistance( void )
{
	if (race.updates & 3)
		return;
	race.distance = (opponent.distance + (opponent.distance >> 2)) >> 2;
	race.distance_known = true;
	race.opponent_behind = opponent.behind;
	if (!race.laps_when_finished)
		race.winning = PlayerIsWinning(race.lap[PLAYER], race.lap[OPPONENT]);
}

static void WreckCar( void )
{
	if (race.end_countdown || race.ending)
		return;
	race.wrecked = true;
	race.end_countdown = WRECK_UPDATES;
	race.prompt = PROMPT_WRECK;
	car.wreck_height = WRECK_HEIGHT;
}

// The last message replaces the others, and all of them go away when the crane drops the car
static void ShowCranePrompt( void )
{
	if (car.prompt != crane_prompt)
		race.prompt = (car.prompt == CRANE_DROP_START) ? PROMPT_DROP_START : (car.prompt == CRANE_PRESS_FIRE) ? PROMPT_PRESS_FIRE : PROMPT_NONE;
	crane_prompt = car.prompt;
}

static void EndUpdate( void )
{
	race.updates++;
	race.odd_update = !race.odd_update;
}

static void HangCarFromCrane( int section )
{
	SetCarBeforeRestart(section);
	ClearSparks();
	MoveOnRoad();
	UpdateLaps();
	EndUpdate();
	MoveCar();
	MoveOnRoad();
	UpdateLaps();
	race.updates++;
	UpdateSpeedBar();
	race.odd_update = !race.odd_update;
	car.ready = true;
	UpdateEngine();
}

// What has not been won before the end is lost
static void LoseTheRest( void )
{
	if (!race.laps_when_finished)
		race.lost = race.best_lap_by_opponent = true;
}

static void EndRace( void )
{
	race.over = true;
	KeepRandom();
}

static bool CraneTakesCar( void )
{
	if (car.chains || !car.off_track || !car.touching_road)
		return false;
	if (car.road_level < CRANE_LEVEL)
		car.flat_only = true;
	if (--car.wait_for_crane >= 0)
		return false;
	car.wait_for_crane = 0;
	return !race.end_countdown && !race.ending;
}

void UpdateRace( int input, bool leave )
{
	if (race.waits_for_fire || race.over)
		return;

	race.updates++;
	ControlCar(input);
	MoveCar();
	ShowCranePrompt();
	UpdateEngine();
	MoveOnRoad();
	MoveDrawBridge(car.section, opponent.section, driving_rules.skipped);
	UpdateSpeedBar();
	if (UpdateDamage())
		WreckCar();
	UpdateLaps();
	UpdateDistance();

	if (race.ending && race.odd_update && !race.shown_lap_countdown && (car.chains || car.touching_road))
	{
		LoseTheRest();
		race.prompt = PROMPT_PRESS_FIRE;
		ShowPrompt();
		race.waits_for_fire = true;
		if ((roll_cage.smash == SMASH_UPDATES) && roll_cage.holes_left)		// the pieces of the last one stay
			roll_cage.smash--;
		car.revs_change = -8;
		car.wheel_rotation &= 0xff;
	}
	race.odd_update = !race.odd_update;
	if (race.waits_for_fire)
		return;
	if (CraneTakesCar())
		HangCarFromCrane(car.restart_section);
	else if (leave && (car.chains || (!car.off_track && car.touching_road)))
	{
		LoseTheRest();
		EndRace();
	}
}

// The engine starts again as at the beginning of the race
void PauseRace( bool paused )
{
	if (paused)
	{
		PlayCarSound(SOUND_SILENCE, 0);
		car.revs_change = 0;
	}
	else
	{
		PlayCarSound(SOUND_ENGINE, 48);
		UpdateEngine();
	}
}

void PressFire( void )
{
	if (race.waits_for_fire)
		EndRace();
}

void StartRace( int number, int holes_left, int place )
{
	StartRandom();
	race = RaceState();
	race.practice = (number < 0);
	race.best_lap = race.player_best_lap = race.player_race_time = RACE_NO_TIME;
	race.shown_best_lap = race.shown_time = RACE_NOT_SHOWN;
	updates_part = 0;
	crane_prompt = CRANE_SAYS_NOTHING;
	driving_rules.practice = race.practice;
	driving_rules.skipped = false;

	SetDrawBridge();
	ResetDamage(holes_left);
	ResetCar();
	ResetCockpit();
	ResetOpponent(std::max(number, 0), (place < 0) ? std::max(number, 0) : place, !race.practice);
	DropOpponent();
	HangCarFromCrane(road.start_section);
}
