/**************************************************************************

    season.cpp - Plays whole seasons through the menus, without any window

    See menus.h.  Whole seasons of the original are also played again with the same
    random numbers.

    season DATA EMPTY_FOLDER SEASONS_OF_THE_ORIGINAL

 **************************************************************************/

#include <fstream>
#include <set>
#include <sstream>
#include "../src/AmigaMath.h"
#include "menus.h"

static std::string pictures;
static std::string folder;

static void Play( FakeHost &host, const std::string &saves )
{
	PlayMenus(host, pictures, folder + saves);
}

// Loading picture, menu, name, portraits
static void Begin( FakeHost &host )
{
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(Text("Ab 1"));
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_FIRE);
}

// Every driver meets each of the two others twice, once on each track
static void TestRounds( void )
{
	Season season;
	season.NewGame("x");
	for (int d = 0; d < NUM_DIVISIONS; d++)
	{
		std::multiset<std::pair<int, int> > meetings;
		std::set<std::pair<std::pair<int, int>, int> > on_track;
		for (int race = 0; race < RACES_PER_SEASON; race++)
		{
			int a, b;
			season.Pair(d, race, &a, &b);
			CHECK(a != b);
			const std::pair<int, int> pair(std::min(a, b), std::max(a, b));
			meetings.insert(pair);
			on_track.insert(std::make_pair(pair, Season::Track(d, race & 1)));
		}
		CHECK(on_track.size() == RACES_PER_SEASON);
		const std::set<std::pair<int, int> > pairs(meetings.begin(), meetings.end());
		CHECK(pairs.size() == 3);
	}
	int points = 0, raced = 0;
	while (!season.Finished())
		season.PlayRound(true, false);
	for (int i = 0; i < NUM_DRIVERS; i++)
	{
		points += season.Points(i);
		raced += season.raced[i];
		CHECK(season.raced[i] == 4);
	}
	CHECK(points == RACES_PER_SEASON * NUM_DIVISIONS * 3);
	CHECK(season.wins[PLAYER_DRIVER] == 4);
	CHECK(season.best_laps[PLAYER_DRIVER] == 0);
}

static char Figure( int value )
{
	return "0123456789ab"[value];
}

static std::string Row( const int *values )
{
	std::string row;
	for (int i = 0; i < NUM_DRIVERS; i++)
		row += Figure(values[i]);
	return row;
}

static std::string State( const Season &season )
{
	std::ostringstream state;
	state << (season.league == SUPER_LEAGUE) << ' ' << season.division << ' ' << season.holes_left << ' ' << Row(season.driver_at);
	return state.str();
}

static void TestOriginal( const char *file )
{
	std::ifstream in(file);
	std::string line, kind;
	Season season;
	int seasons = 0;

	while (std::getline(in, line))
	{
		std::istringstream values(line);
		std::ostringstream ours;
		values >> kind;
		if (kind == "season")
		{
			int super;
			std::string places;
			values >> super >> season.division >> season.holes_left >> places;		// the races have made holes
			season.StartSeason();
			CHECK(line == "season " + State(season));
			seasons++;
		}
		else if (kind == "round")
		{
			int next, won, best_lap;
			values >> std::hex >> random_state.value >> next >> won >> best_lap;
			random_state.next = static_cast<uint8_t>(next);
			const RaceResult result = season.PlayRound(won != 0, best_lap != 0);
			ours << ' ' << Figure(result.winner) << ' ' << Figure(result.best_lap) << ' ' << Row(season.raced) << ' ' << Row(season.wins)
				 << ' ' << Row(season.best_laps) << ' ' << Row(season.standings);
			std::getline(values, line);
			CHECK(line == ours.str());
		}
		else if (kind == "end")
		{
			values >> season.holes_left;
			const Season::Changes changes = season.EndSeason();
			ours << ' ' << State(season) << ' ' << changes.player_promoted;
			std::getline(values, line);
			CHECK(line == ours.str());
		}
	}
	CHECK(seasons == 60);
}

// Winning everything: one division per season, then the super league, then champion
static void TestWinner( void )
{
	static const int tracks[NUM_DIVISIONS][2] = { {0, 2}, {1, 3}, {6, 7}, {4, 5} };
	FakeHost host;
	Begin(host);
	host.keys.push_back(Digit(3));
	host.fires_left = 100000;
	host.race = []( const RaceSetup &, int number )
	{
		if (number == 4 * 9)
			throw QuitGame();
		return Won();
	};
	Play(host, "/winner");
	CHECK(host.races.size() == 4 * 9 + 1);
	for (size_t i = 0; i < host.races.size(); i++)
	{
		const RaceSetup &r = host.races[i];
		const int season = static_cast<int>(i) / 4, division = (season < 8) ? season % 4 : 3;
		CHECK(r.league == ((season < 4) ? STANDARD_LEAGUE : SUPER_LEAGUE));
		CHECK(r.track == tracks[division][0] || r.track == tracks[division][1]);
		CHECK(r.opponent >= 0 && r.opponent < PLAYER_DRIVER);
		CHECK(r.holes_left == MAX_HOLES);
	}

	HallOfFame hall;
	CHECK(SaveFolder(folder + "/winner").LoadHallOfFame(&hall));
	for (int league = 0; league < 2; league++)
		for (int track = 0; track < NUM_LEAGUE_TRACKS; track++)
		{
			CHECK(hall.tracks[league][track].lap.name == "Ab 1");
			CHECK(hall.tracks[league][track].lap.time == 5000);
			CHECK(hall.tracks[league][track].race.time == 15100);
		}
}

// Promoted once, then beaten everywhere: back to division 4; the holes stay in division 3
static void TestLoser( void )
{
	FakeHost host;
	Begin(host);
	host.keys.push_back(Digit(3));
	host.fires_left = 100000;
	host.race = []( const RaceSetup &setup, int number )
	{
		if (number == 12)
			throw QuitGame();
		if (number < 4)
			return Won();
		RaceOutcome outcome;
		outcome.wrecked = (number & 1) != 0;
		outcome.holes_left = setup.holes_left - 1;
		return outcome;
	};
	Play(host, "/loser");
	CHECK(host.races.size() == 13);
	for (size_t i = 0; i < host.races.size(); i++)
	{
		const RaceSetup &r = host.races[i];
		const bool third = (i >= 4) && (i < 8);
		CHECK(third ? (r.track == 1 || r.track == 3) : (r.track == 0 || r.track == 2));
	}
	CHECK(host.races[5].holes_left == MAX_HOLES - 1);
	CHECK(host.races[7].holes_left == MAX_HOLES - 3);
	CHECK(host.races[8].holes_left == MAX_HOLES);
}

static void TestPractice( void )
{
	FakeHost host;
	Begin(host);
	host.keys.push_back(Digit(2));		// practise
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(Digit(1));		// division 1
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(Digit(2));		// second track
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_LEFT);		// turns the preview
	host.keys.push_back(KEY_RIGHT);
	host.keys.push_back(KEY_FIRE);
	host.race = []( const RaceSetup &, int ) { return Won(); };
	Play(host, "/practice");
	CHECK(host.races.size() == 1);
	CHECK(host.races[0].track == 5);
	CHECK(host.races[0].opponent == -1);
	HallOfFame hall;
	CHECK(!SaveFolder(folder + "/practice").LoadHallOfFame(&hall));	// only the seasons count for it
}

// By the first menu, by Escape there, and by Escape in the main menu
static void TestQuit( void )
{
	const KeyPress ways[3][4] =
	{
		{ KEY_FIRE, Digit(4), KEY_FIRE, KEY_NONE },
		{ KEY_FIRE, KEY_ESCAPE, Digit(2), KEY_FIRE },
		{ KEY_ESCAPE, Digit(3), KEY_FIRE, KEY_NONE }
	};

	for (int way = 0; way < 3; way++)
	{
		FakeHost host;
		if (way == 2)
			Begin(host);
		for (int i = 0; i < 4; i++)
			if (ways[way][i].key != KEY_NONE)
				host.keys.push_back(ways[way][i]);
		host.fires_left = 5;
		Play(host, "/quit");
		CHECK(host.keys.empty());
		CHECK(host.fires_left == 5);	// it did not wait for anything more
	}
}

static void TestAbandon( void )
{
	FakeHost host;
	Begin(host);
	host.keys.push_back(Digit(3));
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_ABANDON);	// on the first card
	host.keys.push_back(Digit(2));
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_FIRE);		// changes
	host.keys.push_back(KEY_FIRE);		// portraits
	host.keys.push_back(KEY_FIRE);		// season
	host.keys.push_back(KEY_FIRE);		// card
	host.keys.push_back(KEY_FIRE);		// preview
	host.race = []( const RaceSetup &, int ) -> RaceOutcome { throw QuitGame(); };
	Play(host, "/abandon");
	CHECK(host.races.size() == 1);
	CHECK(host.races[0].track == 0 || host.races[0].track == 2);
}

// A won season is played again from its beginning, then given up for another player
static void TestReplay( void )
{
	FakeHost host;
	Begin(host);
	Press(host, 3);
	host.fires_left = 100;
	host.race = [&host]( const RaceSetup &setup, int number )
	{
		RaceOutcome outcome = Won();
		if (number == 3)
		{
			host.keys.assign(6, KEY_FIRE);		// picture, result, standings, changes, picture, portraits
			Press(host, 4);
			Press(host, 3);
			Press(host, 1);
			host.keys.push_back(KEY_FIRE);		// portraits
			Press(host, 3);
		}
		else if (number == 4)
		{
			CHECK(setup.track == 0 || setup.track == 2);
			outcome = RaceOutcome();
			host.keys.assign(3, KEY_FIRE);		// picture, result, standings
			host.keys.push_back(KEY_ABANDON);
			host.keys.push_back(KEY_FIRE);
			host.keys.push_back(KEY_FIRE);		// changes
			host.keys.push_back(KEY_FIRE);		// portraits
			Press(host, 4);
			Press(host, 3);
			Press(host, 2);
			host.keys.push_back(KEY_FIRE);		// single player
			host.keys.push_back(Text("Other"));
			host.keys.push_back(KEY_FIRE);
			host.keys.push_back(KEY_FIRE);		// portraits
			Press(host, 3);
		}
		else if (number == 5)
		{
			CHECK(host.keys.empty());
			outcome.lap_time = 4000;
			host.fires_left = 1;
		}
		return outcome;
	};
	Play(host, "/replay");
	CHECK(host.races.size() == 6);
	HallOfFame hall;
	CHECK(SaveFolder(folder + "/replay").LoadHallOfFame(&hall));
	CHECK(hall.tracks[0][host.races[5].track].lap.name == "Other");
	CHECK(hall.tracks[0][host.races[5].track].race.name == "Ab 1");
}

// A won season saved in the twelfth place, loaded and saved again through the menus
static void TestSaves( void )
{
	SaveFolder saves(folder + "/saves");
	Season season;
	season.NewGame("Ab 1");
	while (!season.Finished())
		season.PlayRound(true, true);
	season.EndSeason();
	season.holes_left = 7;
	CHECK(season.division == 1);
	CHECK(saves.Save(11, "GAME", season));
	const std::vector<SaveSlot> slots = saves.List();
	CHECK(slots.size() == NUM_SAVE_SLOTS);
	CHECK(slots[11].name == "GAME");
	CHECK(slots[0].name.empty());

	FakeHost second;
	Begin(second);
	second.keys.push_back(Digit(4));	// files
	second.keys.push_back(KEY_FIRE);
	second.keys.push_back(Digit(1));	// load: nothing has been loaded yet, the first place is chosen
	second.keys.push_back(KEY_FIRE);
	second.keys.push_back(KEY_FIRE);	// it is free
	second.keys.push_back(KEY_RIGHT);
	second.keys.push_back(KEY_DOWN);
	second.keys.push_back(KEY_FIRE);
	second.keys.push_back(KEY_FIRE);	// portraits
	second.keys.push_back(Digit(4));	// saved again, in the place which follows
	second.keys.push_back(KEY_FIRE);
	second.keys.push_back(Digit(2));
	second.keys.push_back(KEY_FIRE);
	second.keys.push_back(KEY_FIRE);	// it needs a name
	second.keys.push_back(Text("x"));
	second.keys.push_back(KEY_FIRE);
	second.keys.push_back(KEY_FIRE);	// portraits
	second.keys.push_back(Digit(3));
	second.fires_left = 3;
	second.race = []( const RaceSetup &, int ) -> RaceOutcome { throw QuitGame(); };
	Play(second, "/saves");
	CHECK(second.races.size() == 1);
	if (!second.races.empty())
	{
		CHECK(second.races[0].track == 1 || second.races[0].track == 3);
		CHECK(second.races[0].holes_left == 7);
	}
	CHECK(saves.List()[12].name == "X");
	CHECK(saves.FirstChoice(false) == 11);
	CHECK(saves.FirstChoice(true) == 13);
}

// A name which begins with HALL is for the records: loading them keeps the best times of both
static void TestHall( void )
{
	SaveFolder saves(folder + "/hall");
	HallOfFame here, there;
	const auto set = []( Record *record, int time, const char *name ) { record->time = time; record->name = name; };
	set(&here.tracks[0][2].lap, 5000, "Here");
	set(&here.tracks[0][2].race, 15000, "Here");
	set(&here.tracks[1][7].lap, 4000, "Here");
	set(&there.tracks[0][2].lap, 4999, "There");
	set(&there.tracks[0][2].race, 15000, "There");	// not better
	set(&there.tracks[1][7].lap, 4001, "There");
	set(&there.tracks[1][7].race, 12000, "There");
	CHECK(saves.SaveHallOfFame(here));
	CHECK(saves.Save(0, "HALL 1", there.Write()));

	FakeHost host;
	Begin(host);
	Press(host, 4);
	Press(host, 1);
	host.keys.push_back(KEY_FIRE);		// the main menu follows at once, without the portraits
	Press(host, 4);
	Press(host, 2);
	host.keys.push_back(Text("hall "));
	host.keys.push_back(KEY_FIRE);
	Press(host, 3);
	host.fires_left = 3;
	host.race = []( const RaceSetup &, int ) -> RaceOutcome { throw QuitGame(); };
	Play(host, "/hall");
	CHECK(host.keys.empty());
	CHECK(host.races.size() == 1);
	CHECK(saves.List()[0].name == "HALL_1");
	CHECK(saves.List()[1].name == "HALL");	// the space at the end is not kept

	HallOfFame both, saved;
	std::string text;
	CHECK(saves.LoadHallOfFame(&both));
	CHECK(both.tracks[0][2].lap.time == 4999 && both.tracks[0][2].lap.name == "There");
	CHECK(both.tracks[0][2].race.time == 15000 && both.tracks[0][2].race.name == "Here");
	CHECK(both.tracks[1][7].lap.time == 4000 && both.tracks[1][7].lap.name == "Here");
	CHECK(both.tracks[1][7].race.time == 12000 && both.tracks[1][7].race.name == "There");
	CHECK(saves.Load(1, &text) && saved.Read(text) && saved.Write() == both.Write());
	Season season;
	CHECK(!saves.Load(1, &season));
}

static void TestDamagedFiles( void )
{
	Season season, read;
	season.NewGame("Ab 1");
	const std::string good = season.Write();
	CHECK(read.Read(good));
	CHECK(read.Write() == good);
	for (size_t i = 0; i < good.size(); i++)
	{
		Season other;
		std::string bad = good.substr(0, i);
		CHECK(!other.Read(bad) || (other.Write() == good));
		bad = good;
		bad[i] = static_cast<char>(255 - bad[i]);
		if (other.Read(bad))
		{
			int seen = 0;
			for (int p = 0; p < NUM_DRIVERS; p++)
				seen |= 1 << other.driver_at[p];
			CHECK(seen == (1 << NUM_DRIVERS) - 1);
			CHECK(other.division >= 0 && other.division < NUM_DIVISIONS);
		}
	}
	// a second list of drivers counts instead of the first one, and is checked as well
	CHECK(read.Read(good + "positions 0 1 2 3 4 5 6 7 8 9 10 11\n") && read.Write() == good);
	CHECK(!read.Read(good + "positions 99 1 2 3 4 5 6 7 8 9 10 11\n"));
	CHECK(!read.Read(good + "positions 0 1 2 3 4 5 6 7 8 9 10 10\n"));
	HallOfFame hall;
	hall.tracks[1][7].lap.name = "Ab 1";
	hall.tracks[1][7].lap.time = 6012;
	HallOfFame hall_read;
	CHECK(hall_read.Read(hall.Write()));
	CHECK(hall_read.tracks[1][7].lap.name == "Ab 1" && hall_read.tracks[1][7].lap.time == 6012);
	CHECK(!hall_read.Read("lap 0 0 5 x"));
	CHECK(FormatTime(6012) == "1:00.12");
	CHECK(FormatTime(NO_TIME) == "-------");
}

int main( int argc, char **argv )
{
	if (argc < 4)
		return 2;
	pictures = std::string(argv[1]) + "/pictures";
	folder = argv[2];
	TestRounds();
	TestOriginal(argv[3]);
	TestWinner();
	TestLoser();
	TestPractice();
	TestAbandon();
	TestReplay();
	TestQuit();
	TestSaves();
	TestHall();
	TestDamagedFiles();
	printf("%-14s %s\n", "seasons", failures ? "FAILED" : "good");
	return failures ? 1 : 0;
}
