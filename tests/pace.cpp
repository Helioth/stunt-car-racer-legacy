/**************************************************************************

    pace.cpp - Do the races last as long as on an Amiga 500?

    pace RECORD TIMES DATA

    RECORD: a race of tests/reference/races.  TIMES: how long each of its updates has
    lasted with the original, in hundredths of a picture of the screen (1/49.92 s).

 **************************************************************************/

#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include <string>
#include "../src/Cockpit.h"
#include "../src/Pace.h"
#include "../src/Race.h"
#include "../src/RaceView.h"
#include "../src/Road.h"

#define WHOLE_RACE		(0.03)		// the largest difference, a part of the time of the race
#define A_FEW_UPDATES	(1.0)		// the average one, in pictures, when the jolts are left out
#define EVENNESS		(0.25)

int main( int argc, char **argv )
{
	static AmigaScreen screen;
	char line[400];
	int road, league, opponent, holes, updates = 0;
	double here = 0.0, original = 0.0, even_here = 0.0, even_original = 0.0, square = 0.0;

	if (argc < 4)
		return 2;
	FILE *record = fopen(argv[1], "r"), *times = fopen(argv[2], "r");
	if (!record || !times)
	{
		perror(record ? argv[2] : argv[1]);
		return 1;
	}
	const std::string data(argv[3]);
	if (!screen.LoadPictures(data + "/pictures") || !LoadCockpit(data + "/pictures") || !LoadRoads((data + "/roads.bin").c_str()))
		return 1;
	if (!fgets(line, sizeof(line), record) || (sscanf(line, "%d %d %d %d", &road, &league, &opponent, &holes) != 4) || !OpenRoad(road, league != 0))
		return 1;
	StartRace(opponent, holes);
	ResetRaceView();
	UpdateRaceView();

	RacePace pace(!getenv("NO_DUST"));		// the original counts the dust as well
	int hundredths;
	while (fgets(line, sizeof(line), record) && (fscanf(times, "%d", &hundredths) == 1))
	{
		int input, leave;
		if (sscanf(line, "%d %d", &input, &leave) != 2)
			return 1;
		UpdateRace(input, leave != 0);
		UpdateRaceView();
		const double length = pace.NextUpdate().length * AMIGA_PICTURES_PER_SECOND, expected = hundredths / 100.0;
		if (getenv("SHOW"))
			printf("%d %.2f %.2f\n", updates, length, expected);
		here += length;
		original += expected;
		even_here = updates ? even_here + (length - even_here) * EVENNESS : length;
		even_original = updates ? even_original + (expected - even_original) * EVENNESS : expected;
		square += (even_here - even_original) * (even_here - even_original);
		updates++;
	}
	const double difference = here / original - 1.0, average = sqrt(square / std::max(updates, 1));
	const bool good = updates && (fabs(difference) < WHOLE_RACE) && (average < A_FEW_UPDATES);
	printf("%-14s %s   %d updates, %.1f seconds instead of %.1f (%+.1f %%), %.2f pictures from it on average\n", argv[1] + std::string(argv[1]).rfind('/') + 1,
		   good ? "good" : "FAILED", updates, here / AMIGA_PICTURES_PER_SECOND, original / AMIGA_PICTURES_PER_SECOND, difference * 100.0, average);
	fclose(record);
	fclose(times);
	return good ? 0 : 1;
}
