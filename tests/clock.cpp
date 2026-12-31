/**************************************************************************

    clock.cpp - A race is the same whatever the number of pictures per second

    clock RECORD DATA

    Drives a race of tests/reference/races through the clock of the game: with few
    and with many pictures per second, evenly or not, and with the pixels of the
    Amiga.  Each update must have the values of the original, and the race must last
    as long each time.  Then a pause in the middle: nothing moves, and the race does
    not hurry afterwards.

 **************************************************************************/

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>
#include "../src/Cockpit.h"
#include "../src/RaceClock.h"
#include "../src/RaceView.h"
#include "../src/Road.h"
#include "race_values.h"

#define WAIT_BEFORE		(0.28)
#define LONGEST_RACE	(1000.0)
#define PAUSE			(5.0)		// seconds
#define FEWEST			(5)			// updates in a second
#define MOST			(8)

struct RecordedUpdate { int input, leave; std::string values; };

static std::vector<RecordedUpdate> record;
static size_t updates;				// which have begun
static int asked;					// updates too, even when nobody compares them
static bool same, race_goes_on;
static RaceControls pressed;
static int sounds_on, sounds_off;


/*	======================================================================================= */
/*	Instead of the keyboard																	*/
/*	======================================================================================= */

const KeySet usual_keys = KeySet();
void UseKeys( const KeySet & ) {}
const KeySet &KeysInUse( void ) { return usual_keys; }
bool SameKey( int a, int b ) { return a == b; }
std::string KeyName( int ) { return "X"; }
int TakePressedKey( void ) { return NO_KEY; }

static void CompareUpdate( void )
{
	char values[400];

	if (!updates || !same)
		return;
	WriteValues(values, sizeof(values));
	if (record[updates - 1].values == values)
		return;
	same = false;
	printf("  update %d\n  original %s\n  here     %s\n", static_cast<int>(updates), record[updates - 1].values.c_str(), values);
}

// The clock asks for it once, at the beginning of an update.  The one before is over
int TakeDriving( void )
{
	asked++;
	if (!race_goes_on)
		return 0;
	CompareUpdate();
	if (updates >= record.size())
	{
		printf("  the race does not end after %d updates\n", static_cast<int>(updates));
		same = false;
		return 0;
	}
	return record[updates++].input;
}

RaceControls TakeRaceControls( void )
{
	RaceControls controls = pressed;
	pressed = RaceControls();
	if (race_goes_on && (updates < record.size()))
		controls.leave |= (record[updates].leave != 0);
	return controls;
}

static void CountSound( CarSound sound, int, int )
{
	sounds_on += (sound == SOUND_ENGINE);
	sounds_off += (sound == SOUND_SILENCE);
}


/*	======================================================================================= */
/*	Races																					*/
/*	======================================================================================= */

struct Pictures
{
	const char *name;
	double per_second;				// 0: anything
	bool amiga_view, pause;
};

// The random numbers are no longer those of the record afterwards, on the Amiga as well
static bool TestPause( RaceClock &clock )
{
	const RaceState before = race;

	race_goes_on = false;
	asked = 0;
	pressed.pause = true;
	for (double time = 0.0; time < PAUSE; time += 0.02)
		clock.Advance(0.02);
	pressed.choose_keys = true;		// the questions, which nobody answers
	clock.Advance(0.02);
	pressed.leave = true;
	clock.Advance(0.02);
	const bool waited = !asked && !memcmp(&before, &race, sizeof(race));

	pressed.go_on = true;
	clock.Advance(0.0);
	asked = 0;
	for (int i = 0; i < 50; i++)
		clock.Advance(0.02);
	if (!waited || (asked < FEWEST) || (asked > MOST))
		printf("  the race %s during the pause, %d updates in the next second\n", waited ? "has waited" : "has not waited", asked);
	return waited && (asked >= FEWEST) && (asked <= MOST);
}

// Returns the time which the race has lasted, or 0
static double Drive( AmigaScreen &canvas, const Pictures &pictures, int opponent, int holes )
{
	static const RandomState first_numbers = { 0x3b3b1e49, 0x3b };		// when the game has just been started

	srand(1);
	random_state = first_numbers;
	KeepRandom();
	updates = 0;
	same = race_goes_on = true;
	sounds_on = sounds_off = 0;
	pressed = RaceControls();
	StartRace(opponent, holes);
	ResetRaceView();
	UpdateRaceView();

	RaceClock clock(canvas, pictures.amiga_view, WAIT_BEFORE);
	double time = 0.0, over = 0.0;
	while (same && !clock.IsOver() && (time < LONGEST_RACE))
	{
		double step = pictures.per_second ? 1.0 / pictures.per_second : 0.001 + 0.2 * rand() / RAND_MAX;
		if (record.back().leave)
			step = std::min(step, 0.1);		// the player leaves during the last update, and not during the one after
		if (pictures.pause && (updates == record.size() / 2))
			return TestPause(clock) ? time : 0.0;
		clock.Advance(step);
		time += step;
		if (!race.waits_for_fire && !race.over)
			continue;
		race_goes_on = false;
		if (!over)
		{
			CompareUpdate();
			over = time;
		}
		pressed.fire = true;		// held down: PRESS FIRE is shown for a while all the same
	}
	if (same && (updates != record.size()))
	{
		printf("  %d updates instead of %d\n", static_cast<int>(updates), static_cast<int>(record.size()));
		same = false;
	}
	// after a race which the player leaves, the game goes back to the menus and stops everything
	if (same && (sounds_on != sounds_off + (record.back().leave ? 1 : 0)))
	{
		printf("  the engine begins %d times and stops %d times\n", sounds_on, sounds_off);
		same = false;
	}
	return same ? over : 0.0;
}

int main( int argc, char **argv )
{
	static AmigaScreen canvas;
	static const Pictures pictures[] =
	{
		{ "144 per second",		144.0,	false,	false },
		{ "60",					60.0,	false,	false },
		{ "24",					24.0,	false,	false },
		{ "5",					5.0,	false,	false },
		{ "uneven",				0.0,	false,	false },
		{ "of the Amiga",		60.0,	true,	false },
		{ "until a pause",		60.0,	false,	true }
	};
	char line[400];
	int road, league, opponent, holes, failures = 0;
	double usual = 0.0;

	if (argc < 3)
		return 2;
	FILE *file = fopen(argv[1], "r");
	if (!file)
	{
		perror(argv[1]);
		return 1;
	}
	const std::string data(argv[2]);
	if (!canvas.LoadPictures(data + "/pictures") || !LoadCockpit(data + "/pictures") || !LoadRoads((data + "/roads.bin").c_str()))
		return 1;
	if (!fgets(line, sizeof(line), file) || (sscanf(line, "%d %d %d %d", &road, &league, &opponent, &holes) != 4) || !OpenRoad(road, league != 0))
		return 1;
	while (fgets(line, sizeof(line), file))
	{
		RecordedUpdate update;
		int start;
		if (sscanf(line, "%d %d %n", &update.input, &update.leave, &start) != 2)
			return 1;
		line[strcspn(line, "\n")] = 0;
		update.values = line + start;
		record.push_back(update);
	}
	fclose(file);

	car_sound_player = CountSound;
	for (const Pictures &these : pictures)
	{
		const double time = Drive(canvas, these, opponent, holes);
		if (!usual)
			usual = time;
		// the last update is seen at the next picture.  The dust only slows down the race of the Amiga
		const double accuracy = these.per_second ? 1.0 / these.per_second : 0.25;
		const bool good = (time > 0.0) && (these.amiga_view || these.pause || (fabs(time - usual) < accuracy + 0.01));
		printf("%-16s %s   %.2f seconds\n", these.name, good ? "good" : "FAILED", time);
		failures += !good;
	}
	return failures ? 1 : 0;
}
