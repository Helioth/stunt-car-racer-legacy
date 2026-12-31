/**************************************************************************

    races.cpp - Drives again a race which has been recorded with the original

    races RECORD DATA OUT

    The first line of the record gives the road, the league, the opponent (-1 for
    practice) and the holes; each other line what the player did, then the values
    of race_values.h after this update.  Pictures go to OUT for compare.py.

 **************************************************************************/

#include <string.h>
#include "../src/Cockpit.h"
#include "../src/RaceDisplay.h"
#include "../src/RaceView.h"
#include "pictures.h"
#include "race_values.h"

#define TICKS_PER_UPDATE	(6)

static void WaitForUpdate( void )
{
	for (int i = 0; i < TICKS_PER_UPDATE; i++)
	{
		TurnEngine();
		TurnCockpitWheels();
	}
}

int main( int argc, char **argv )
{
	static AmigaScreen screen;
	char line[400], values[400];
	int road, league, opponent, holes, updates = 0;

	if (argc < 4)
		return 2;
	FILE *record = fopen(argv[1], "r");
	if (!record)
	{
		perror(argv[1]);
		return 1;
	}
	std::string name(argv[1]);
	name = name.substr(name.rfind('/') + 1);
	name = name.substr(0, name.rfind('.'));

	const std::string data(argv[2]);
	if (!screen.LoadPictures(data + "/pictures") || !LoadCockpit(data + "/pictures") || !LoadRoads((data + "/roads.bin").c_str()))
		return 1;
	if (!fgets(line, sizeof(line), record) || (sscanf(line, "%d %d %d %d", &road, &league, &opponent, &holes) != 4) || !OpenRoad(road, league != 0))
		return 1;
	StartRace(opponent, holes);
	ResetRaceView();
	UpdateRaceView();

	while (fgets(line, sizeof(line), record))
	{
		int input, leave, start;
		if (sscanf(line, "%d %d %n", &input, &leave, &start) != 2)
			return 1;
		line[strcspn(line, "\n")] = 0;
		WaitForUpdate();
		UpdateRace(input, leave != 0);
		UpdateRaceView();
		updates++;
		WriteValues(values, sizeof(values));
		if (strcmp(values, line + start))
		{
			printf("%-14s FAILED update %d\n  original %s\n  here     %s\n", name.c_str(), updates, line + start, values);
			return 1;
		}
		if (updates % PICTURE_STEP == 0)
		{
			char number[20];
			snprintf(number, sizeof(number), "_%d.ppm", updates);
			DrawRaceDisplay(screen, false, 1.0f);
			PaintRaceView(screen);
			WritePicture(screen, screen.Picture("car").palette, std::string(argv[3]) + "/" + name + number);
		}
	}
	fclose(record);
	if (!race.over && !race.waits_for_fire)
	{
		printf("%-14s FAILED the race is not over after %d updates\n", name.c_str(), updates);
		return 1;
	}
	printf("%-14s good   %d updates, all the same\n", name.c_str(), updates);
	return 0;
}
