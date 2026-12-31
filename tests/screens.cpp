/**************************************************************************

    screens.cpp - Draws every screen of the menus into files, for compare.py

    screens DATA OUT

 **************************************************************************/

#include "../src/Screens.h"
#include "pictures.h"

static AmigaScreen screen;
static std::string folder;

static void Write( const char *name )
{
	WritePicture(screen, screen.target, folder + "/" + name + ".ppm");
}

int main( int argc, char **argv )
{
	if (argc < 3)
		return 2;
	folder = argv[2];
	if (!screen.LoadPictures(std::string(argv[1]) + "/pictures"))
		return 1;

	Season season;
	HallOfFame hall;
	Screens screens(screen, season, hall);
	season.NewGame("helioth");

	std::vector<std::string> items;
	items.push_back("Single Player League"); items.push_back("Multiplayer"); items.push_back("Computer Link");
	screens.Menu(items, 0, false, false); Write("select");
	screens.Name(""); Write("name");
	screens.Name("helioth"); Write("name_typed");
	screens.Drivers(); Write("drivers");
	items.clear();
	items.push_back("Hall of Fame"); items.push_back("Practise"); items.push_back("Start the Racing Season"); items.push_back("Load/Save/Replay");
	screens.Menu(items, 1, false, true); Write("main");
	screens.Menu(items, 2, false, true); Write("main_season");
	items.clear();
	items.push_back("Load"); items.push_back("Save"); items.push_back("Replay"); items.push_back("Cancel");
	screens.Menu(items, 3, false, true); Write("files");
	items.clear();
	for (int i = 1; i <= 4; i++) items.push_back(std::string("Tracks in DIVISION ") + char('0' + i));
	screens.Menu(items, 3, false, false); Write("divisions");
	items.clear();
	items.push_back("Practise The LITTLE RAMP"); items.push_back("Practise The HUMP BACK"); items.push_back("Cancel");
	screens.Menu(items, 0, false, false); Write("tracks");
	screens.HallOfFameScreen(STANDARD_LEAGUE); Write("hall");
	screens.PreviewFrame(0); Write("preview");
	season.race = 2;
	screens.RaceCard(); Write("card");
	RaceResult r = { 9, 11, 9, 9 };
	season.raced[9] = 3; season.wins[9] = 2; season.best_laps[9] = 2;
	season.raced[10] = 2; season.wins[10] = 1; season.best_laps[10] = 1;
	season.raced[11] = 1;
	screens.Result(r, 2); Write("result");
	int order[3] = { 9, 10, 11 };
	screens.StandingsScreen(order); Write("standings");
	Season::Changes c = { 10, -1, false, false, false };
	screens.ChangesScreen(c, STANDARD_LEAGUE, 0); Write("changes");
	c = { PLAYER_DRIVER, 6, true, false, false };
	screens.ChangesScreen(c, STANDARD_LEAGUE, 1); Write("changes_both");
	c = { PLAYER_DRIVER, -1, true, true, false };
	screens.ChangesScreen(c, STANDARD_LEAGUE, 3); Write("changes_super");
	c = { -1, -1, false, false, true };
	screens.ChangesScreen(c, SUPER_LEAGUE, 3); Write("changes_champion");

	std::vector<SaveSlot> slots(NUM_SAVE_SLOTS);
	slots[0].name = "GAME";
	screens.Slots(true, slots, 1, "", ""); Write("slots_save");
	screens.Slots(false, slots, 0, "GAME", ""); Write("slots_load");

	hall.tracks[0][0].lap.name = hall.tracks[0][0].race.name = "helioth";
	hall.tracks[0][0].lap.time = 5622; hall.tracks[0][0].race.time = 17105;
	screens.NewRecord(0, STANDARD_LEAGUE, true, true); Write("record");
	season.race = 4;
	screens.RaceCard(); Write("card_records");
	hall.tracks[0][0].lap.time = 5000; hall.tracks[0][0].race.time = 15000;
	hall.tracks[0][2] = hall.tracks[0][0];
	screens.HallOfFameScreen(STANDARD_LEAGUE); Write("hall_records");
	for (int track = 0; track < NUM_LEAGUE_TRACKS; track++)
		hall.tracks[1][track] = hall.tracks[0][0];
	screens.HallOfFameScreen(SUPER_LEAGUE); Write("hall_super");
	return 0;
}
