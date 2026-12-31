/**************************************************************************

    FrontEnd.cpp - The game of the Amiga version: menus, season of one person,
                   practice, hall of fame, saved games

 **************************************************************************/

#include <ctype.h>
#include <string.h>
#include <algorithm>
#include "AmigaMath.h"
#include "Driving.h"
#include "FrontEnd.h"
#include "TrackPreview.h"

// Seconds, measured on the original
#define FADE_STEP_TIME		(0.04)		// two pictures of the Amiga
#define FADE_OUT_TIME		(0.6)		// at least
#define UNPACK_TIME			(0.12)		// before a picture comes
#define DRAW_TIME			(0.15)		// before a text is written on it
#define PRESSED_TIME		(0.33)
#define CHOSEN_TIME			(0.44)		// some of the choices take longer
#define RELEASE_TIME		(0.11)		// before the fire button is taken into account
#define LOADING_TIME		(6.0)

static std::vector<std::string> List( const char *a, const char *b = 0, const char *c = 0, const char *d = 0 )
{
	const char *const all[4] = { a, b, c, d };
	std::vector<std::string> list;
	for (int i = 0; i < 4; i++)
		if (all[i])
			list.push_back(all[i]);
	return list;
}

FrontEnd::FrontEnd( FrontEndHost &h, const std::string &pictures, const std::string &save_folder ) :
	host(h), saves(save_folder), screens(screen, season, hall, &championship), ready(false), practised(0)
{
	ready = screen.LoadPictures(pictures);
	saves.LoadHallOfFame(&hall);
}


/*	======================================================================================= */
/*	Waiting																					*/
/*	======================================================================================= */

void FrontEnd::DropKeys( void )
{
	KeyPress key;
	while (host.NextKey(&key)) {}
}

void FrontEnd::WaitUntil( double time )
{
	do
		host.Frame(screen);
	while (host.Time() < time);
}

void FrontEnd::Wait( double seconds )
{
	WaitUntil(host.Time() + seconds);
}

KeyPress FrontEnd::WaitKey( void )
{
	KeyPress key;
	while (!host.NextKey(&key))
		host.Frame(screen);
	return key;
}

// The original draws a number each time it looks at the joystick: the results of the other drivers
// and the race of the opponent depend on how long the player waits
KeyPress FrontEnd::WaitJoystick( void )
{
	KeyPress key;
	while (!host.NextKey(&key))
	{
		host.Frame(screen);
		Random();
	}
	return key;
}

void FrontEnd::WaitFire( void )
{
	Wait(RELEASE_TIME);
	DropKeys();
	for (;;)
	{
		const int key = WaitJoystick().key;
		if (key == KEY_FIRE || key == KEY_ESCAPE)
			return;
	}
}

void FrontEnd::Fade( void )
{
	for (double next = host.Time() + FADE_STEP_TIME; screen.FadeStep(); next += FADE_STEP_TIME)
		WaitUntil(next);
}

// The screen has a single colour and the new picture has been drawn
void FrontEnd::FadeIn( void )
{
	Wait(UNPACK_TIME);
	Fade();
}

// To the first colour of the picture which follows
void FrontEnd::FadeOut( const char *next )
{
	const double end = host.Time() + FADE_OUT_TIME;

	screen.FadeOut(screen.Picture(next).palette[0]);
	Fade();
	WaitUntil(end);
}

void FrontEnd::Picture( const char *name )
{
	FadeOut(name);
	screen.Show(name);
	FadeIn();
	WaitFire();
}

// The frame of the menus comes with nothing in it but the division of the player
void FrontEnd::ShowTitle( bool heading )
{
	FadeOut("title");
	screens.Title(heading);
	FadeIn();
	Wait(DRAW_TIME);
}

void FrontEnd::Message( const std::vector<std::string> &lines )
{
	screens.Lines(lines);
	DropKeys();
	WaitKey();
}


/*	======================================================================================= */
/*	Menus																					*/
/*	======================================================================================= */

// keys: in the other corner, for a menu which also leads to the keys
int FrontEnd::Menu( const std::vector<std::string> &items, int selected, bool heading, const char *corner, const char *keys )
{
	const int last = static_cast<int>(items.size()) - 1;

	screens.Menu(items, selected, false, heading, corner, keys);
	DropKeys();
	for (;;)
	{
		const KeyPress key = WaitJoystick();
		if (key.digit >= 1 && key.digit <= last + 1)
			selected = key.digit - 1;
		else if (key.key == KEY_UP && selected > 0)
			selected--;
		else if (key.key == KEY_DOWN && selected < last)
			selected++;
		else if (key.key == KEY_ESCAPE)
			return BACK;
		else if (key.key == KEY_ABANDON && *keys)
			return SHOW_KEYS;
		else if (key.key == KEY_FIRE)
		{
			screens.Menu(items, selected, true, heading, corner, keys);
			Wait(PRESSED_TIME);
			return selected;
		}
		screens.Menu(items, selected, false, heading, corner, keys);
	}
}

// The Amiga had no need for it: one switched it off
void FrontEnd::Quit( void )
{
	FadeOut("title");
	throw QuitGame();
}

void FrontEnd::Run( void )
{
	screen.Show("loading");
	FadeIn();
	KeyPress key;
	for (const double end = host.Time() + LOADING_TIME; host.Time() < end && !host.NextKey(&key); )
		host.Frame(screen);

	for (;;)
		SelectGame();
}

void FrontEnd::SelectGame( void )
{
	std::string name;

	StartRandom();
	for (int i = 0; i < NUM_DRIVERS; i++)
		Random();
	ShowTitle(false);

	for (;;)
		switch (Menu(List("Single Player League", "Multiplayer", "Computer Link", "Quit the Game"), 0, false))
		{
		case BACK:
			if (Menu(List("Continue", "Quit the Game"), 0, false) == 1)
				Quit();
			break;
		case 3:
			Quit();
			break;
		case 0:
			name.clear();
			if (EnterName(&name))
			{
				championship.Leave();
				season = Season();
				season.NewGame(name);
				season_start = season;
				practised = 0;
				Portraits();
				KeepRandom();
				MainMenu();
				return;
			}
			break;
		case 1:
			season = Season();
			if (EnterCompetitors())
			{
				season_start = season;
				practised = 0;
				ResultsTable();
				KeepRandom();
				MainMenu();
				return;
			}
			break;
		default:
			Message(List("The link between two computers", "is not in this version.", "", "Press any key to continue"));
			break;
		}
}

// Letters, figures, dot, slash, colon, and a space which is not the first
static void AddTyped( const KeyPress &key, size_t longest, std::string *name )
{
	for (size_t i = 0; i < key.text.size(); i++)
	{
		const unsigned char c = static_cast<unsigned char>(key.text[i]);
		const bool good = (c < 128) && (isalnum(c) || (c && strchr("./:", c)) || (c == ' ' && !name->empty()));
		if (good && name->size() < longest)
			*name += static_cast<char>(c);
	}
}

// typed: what is already there, then the name.  Returns FALSE when the player goes back
bool FrontEnd::EnterName( std::string *typed )
{
	std::string &name = *typed;

	screens.Name(name, "Esc Back");
	DropKeys();
	for (;;)
	{
		const KeyPress key = WaitKey();
		if (key.key == KEY_ESCAPE)
			return false;
		if (key.key == KEY_ERASE)
		{
			if (!name.empty())
				name.erase(name.size() - 1);
		}
		else if (key.key == KEY_FIRE && key.text.empty())
		{
			if (!name.empty())
				return true;
		}
		else
			AddTyped(key, NAME_LENGTH, &name);
		screens.Name(name, "Esc Back");
	}
}

void FrontEnd::Portraits( void )
{
	FadeOut("people");
	screens.Drivers();
	FadeIn();
	WaitFire();
	ShowTitle(true);
}

// Where everyone is: the portraits of the four divisions, or the table of several people
void FrontEnd::ShowDrivers( void )
{
	if (championship.Empty())
		Portraits();
	else
		ResultsTable();
}

void FrontEnd::MainMenu( void )
{
	for (;;)
	{
		const int usual = (practised < 0) ? 2 : 1;		// what the player has done last
		switch (Menu(List("Hall of Fame", "Practise", "Start the Racing Season", "Load/Save/Replay"), usual, true, "Esc Quit", "F1 Keys"))
		{
		case BACK:
			if (Leave())
				return;
			break;
		case SHOW_KEYS:
			ShowKeys();
			break;
		case 0:
			HallOfFamePage();
			break;
		case 1:
			Practise();
			break;
		case 2:
			if (championship.Empty())
				PlaySeason();
			else
				PlayChampionship();
			break;
		case 3:
			Wait(CHOSEN_TIME);
			if (!Files())
				return;
			break;
		}
	}
}

// The Amiga only asked for them during a pause, and nothing told it
void FrontEnd::ShowKeys( void )
{
	std::vector<std::string> names;
	for (int i = 0; i < championship.Count(); i++)
		names.push_back(championship.people[i].name);
	if (names.empty())
		names.push_back(season.player);
	host.ShowKeys(screen, names);
}

// Escape in the main menu.  Returns TRUE to start another game
bool FrontEnd::Leave( void )
{
	if (championship.Empty())
		switch (Menu(List("Continue", "Start another Game", "Quit the Game"), 0, false))
		{
		case 1:
			return true;
		case 2:
			Quit();
		}
	else
		switch (Menu({ "Continue", DivisionLine(), "Start another Game", "Quit the Game" }, 0, false))
		{
		case 1:
			ChooseDivision();
			break;
		case 2:
			return true;
		case 3:
			Quit();
		}
	return false;
}

// Of the league where the player is
void FrontEnd::HallOfFamePage( void )
{
	FadeOut("hallfame");
	screens.HallOfFameScreen(season.league);
	FadeIn();
	WaitFire();
	ShowTitle(true);
}


/*	======================================================================================= */
/*	Tracks and races																		*/
/*	======================================================================================= */

// Returns FALSE when the player goes back
bool FrontEnd::Preview( int track, League league )
{
	host.Driver(championship.Empty() ? season.player : championship.Racer().name);
	FadeOut("preview");
	screens.PreviewFrame(track, false);
	FadeIn();
	DropKeys();
	for (int view = 0;;)
	{
		screens.PreviewFrame(track, true);
		host.DrawPreview(screen, track, league, view);
		const KeyPress key = WaitJoystick();
		if (key.key == KEY_LEFT || (key.driving & DRIVE_LEFT))
			view = (view + 1) % NUM_PREVIEW_VIEWS;
		else if (key.key == KEY_RIGHT || (key.driving & DRIVE_RIGHT))
			view = (view + NUM_PREVIEW_VIEWS - 1) % NUM_PREVIEW_VIEWS;
		else if (key.key == KEY_FIRE || key.key == KEY_ESCAPE)
		{
			FadeOut("title");
			return key.key == KEY_FIRE;
		}
	}
}

RaceOutcome FrontEnd::RaceOnTrack( int track, League league, int opponent )
{
	RaceSetup setup;
	setup.track = track;
	setup.league = league;
	setup.opponent = opponent;
	if (championship.Empty())
		setup.holes_left = season.holes_left;
	else if (opponent < 0)
		setup.holes_left = championship.PracticeHoles();
	else
	{
		setup.holes_left = championship.Racer().holes_left;
		setup.place = championship.OpponentPlace();
		setup.same_speeds = (championship.turn != 0);
	}
	return host.Race(setup);
}

// Neither records nor holes are kept
void FrontEnd::Practise( void )
{
	const int division = Menu(List("Tracks in DIVISION 1", "Tracks in DIVISION 2", "Tracks in DIVISION 3", "Tracks in DIVISION 4"),
							  Season::DivisionNumber(season.division) - 1, false, "Esc Back");
	if (division == BACK)
		return;
	const int tracks[2] = { Season::Track(NUM_DIVISIONS - 1 - division, 0), Season::Track(NUM_DIVISIONS - 1 - division, 1) };
	for (;;)
	{
		const int choice = Menu(List((std::string("Practise The ") + league_track_names[tracks[0]]).c_str(),
									 (std::string("Practise The ") + league_track_names[tracks[1]]).c_str(), "Cancel"),
								std::max(practised, 0), false);
		if (choice == BACK || choice == 2)
			return;
		practised = choice;
		Wait(CHOSEN_TIME);
		if (Preview(tracks[choice], season.league))
			RaceOnTrack(tracks[choice], season.league, -1);
		ShowTitle(true);
	}
}

// Every lap of a season counts, even in a race which is lost
void FrontEnd::KeepRecords( const RaceOutcome &outcome, int track, League league, bool *lap, bool *race )
{
	TrackRecords &records = hall.tracks[league][track];
	const std::string &name = championship.Empty() ? season.player : championship.Racer().name;

	*lap = outcome.lap_time < records.lap.time;
	*race = outcome.race_time < records.race.time;
	if (*lap)
	{
		records.lap.time = outcome.lap_time;
		records.lap.name = name;
	}
	if (*race)
	{
		records.race.time = outcome.race_time;
		records.race.name = name;
	}
	if (*lap || *race)
		saves.SaveHallOfFame(hall);
}

// Returns FALSE when the player gives up the season
bool FrontEnd::ShowRaceCard( void )
{
	for (;;)
	{
		screens.RaceCard("F1", "Abandon");
		Wait(RELEASE_TIME);
		DropKeys();
		int key;
		do
			key = WaitJoystick().key;
		while (key != KEY_FIRE && key != KEY_ESCAPE && key != KEY_ABANDON);
		if (key == KEY_FIRE)
			return true;
		// F1 then fire, as on the Amiga: only the question is new
		const std::string what = championship.Empty() ? "season" : "round";
		if (Menu({ "Continue the " + what, "Abandon the " + what }, (key == KEY_ABANDON) ? 1 : 0, true) == 1)
			return false;
	}
}

void FrontEnd::PlaySeason( void )
{
	season.StartSeason();
	season_start = season;
	championship.last_racer = 0;
	practised = -1;

	for (bool abandoned = false; !season.Finished();)
	{
		const int opponent = season.Opponent(), race_number = season.race, track = season.RaceTrack();

		while (opponent >= 0 && !abandoned)
		{
			abandoned = !ShowRaceCard();
			if (abandoned || Preview(track, season.league))
				break;
			ShowTitle(true);
		}
		if (opponent < 0 || abandoned)
		{
			season.PlayRound(false, false);
			continue;
		}

		bool lap, race;
		const RaceOutcome outcome = RaceOnTrack(track, season.league, opponent);
		season.holes_left = std::min(season.holes_left, outcome.holes_left);
		KeepRecords(outcome, track, season.league, &lap, &race);
		const RaceResult result = season.PlayRound(outcome.won, outcome.best_lap);

		Picture(outcome.won ? "won" : outcome.wrecked ? "wreck" : "lost");
		ShowTitle(true);
		if (lap || race)
		{
			screens.NewRecord(track, season.league, lap, race);
			WaitFire();
		}
		screens.Result(result, race_number);
		WaitFire();
		int order[DRIVERS_PER_DIVISION];
		season.Standings(season.division, order);
		screens.StandingsScreen(order);
		WaitFire();
	}

	const League old_league = season.league;
	const int old_division = season.division;
	const Season::Changes changes = season.EndSeason();
	screens.ChangesScreen(changes, old_league, old_division);
	WaitFire();
	if (changes.player_promoted)
		Picture("promotion");
	Portraits();
	season.StartSeason();		// the results are forgotten
}


/*	======================================================================================= */
/*	Saved games																				*/
/*	======================================================================================= */

// Returns FALSE when the player starts another game
bool FrontEnd::Files( void )
{
	const int choice = Menu(List("Load", "Save", "Replay", "Cancel"), 3, true);

	if (choice == 2)
		return Replay();
	if (choice != BACK)
		Wait(CHOSEN_TIME);
	if ((choice == 0 || choice == 1) && ChooseSlot(choice == 1))
		ShowDrivers();
	return true;
}

// The Amiga went back to the beginning of the season without a question, or started another game if one held F1
bool FrontEnd::Replay( void )
{
	switch (Menu(List(championship.Empty() ? "Replay the last Season" : "Replay the Championship", "Start another Game", "Cancel"), 0, true))
	{
	case 0:
		season = season_start;
		if (!championship.Empty())
		{
			championship.Restart();
			practised = 0;
		}
		ShowDrivers();
		break;
	case 1:
		return false;
	}
	return true;
}

// Under such a name one saves the Hall of Fame.  Only the manual of the Amiga told it
static bool IsHall( const std::string &name )
{
	return name.compare(0, 4, "HALL") == 0;
}

bool FrontEnd::LoadHall( int slot )
{
	std::string text;
	HallOfFame other;

	if (!saves.Load(slot, &text) || !other.Read(text))
		return false;
	hall.Merge(other);
	saves.SaveHallOfFame(hall);
	return true;
}

// The name of a championship says what it is, and only a championship has such a name
#define CHAMPIONSHIP_SAVE	"MP"

bool FrontEnd::NameSuits( const std::string &name ) const
{
	return IsHall(name) || (name.compare(0, 2, CHAMPIONSHIP_SAVE) == 0) != championship.Empty();
}

// What is already written when a place has been chosen for a saved game
std::string FrontEnd::NameFor( const SaveSlot &slot ) const
{
	return (slot.name.empty() && !championship.Empty()) ? CHAMPIONSHIP_SAVE : slot.name;
}

// Returns TRUE when a game has been loaded or saved.  The Amiga showed the portraits after Escape too
bool FrontEnd::ChooseSlot( bool saving )
{
	const char *const keys = !saving ? "Fire to load          Esc Back" : championship.Empty() ? "Name then Return      Esc Back" :
		"MP name then Return   Esc Back";
	const char *const usual = saving ? "HALL saves the Hall of Fame" : "";
	const std::vector<SaveSlot> slots = saves.List();
	int selected = saves.FirstChoice(saving);
	std::string typed = NameFor(slots[selected]), message = usual;

	screens.Slots(saving, slots, selected, typed, message.c_str(), keys);
	DropKeys();
	for (;;)
	{
		const KeyPress key = WaitKey();
		const bool typing = saving && (key.key == KEY_ERASE || !key.text.empty());
		if (!typing)
			message = usual;
		if (key.key == KEY_ESCAPE)
			return false;
		else if (key.key == KEY_UP)
			selected = (selected + NUM_SAVE_SLOTS - 1) % NUM_SAVE_SLOTS;
		else if (key.key == KEY_DOWN)
			selected = (selected + 1) % NUM_SAVE_SLOTS;
		else if (key.key == KEY_LEFT && selected >= SLOTS_PER_COLUMN)
			selected -= SLOTS_PER_COLUMN;
		else if (key.key == KEY_RIGHT && selected < NUM_SAVE_SLOTS - SLOTS_PER_COLUMN)
			selected += SLOTS_PER_COLUMN;
		else if (!saving)
		{
			if (key.key == KEY_FIRE && !slots[selected].name.empty())
			{
				if (LoadHall(selected))
					return false;
				if (LoadGame(selected))
					return true;
				message = "Incorrect data found";
			}
		}
		else if (key.key == KEY_ERASE)
		{
			if (!typed.empty())
				typed.erase(typed.size() - 1);
		}
		else if (key.key != KEY_FIRE || typing)
		{
			AddTyped(key, SAVE_NAME_LENGTH, &typed);
			std::transform(typed.begin(), typed.end(), typed.begin(), []( char c ) { return static_cast<char>(toupper(c)); });
		}
		else if (typed.empty())
			message = "Type in file name";
		else if (!NameSuits(typed))
			message = championship.Empty() ? "MP is for several drivers" : "Its name begins with MP";
		else if (saves.Save(selected, typed, IsHall(typed) ? hall.Write() : championship.Empty() ? season.Write() :
							championship.Write(season.division, season.league)))
			return !IsHall(typed);
		else
			message = "Disc error";
		if (key.key >= KEY_UP && key.key <= KEY_RIGHT)
			typed = NameFor(slots[selected]);
		screens.Slots(saving, slots, selected, typed, message.c_str(), keys);
	}
}
