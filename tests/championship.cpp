/**************************************************************************

    championship.cpp - Plays championships of several people through the menus

    See menus.h.  Whole championships of the original are also played again with
    the same random numbers, and the screens which only several people see are
    drawn into files, for compare.py.

    championship DATA EMPTY_FOLDER CHAMPIONSHIPS_OF_THE_ORIGINAL PICTURES

 **************************************************************************/

#include <fstream>
#include <sstream>
#include "../src/AmigaMath.h"
#include "../src/Championship.h"
#include "../src/Screens.h"
#include "menus.h"
#include "pictures.h"

typedef std::vector<std::string> Names;

static std::string pictures;
static std::string folder;

static void Play( FakeHost &host, const std::string &saves )
{
	PlayMenus(host, pictures, folder + saves);
}

// Loading picture, menu, everybody, results table
static void Begin( FakeHost &host, const Names &names )
{
	host.keys.push_back(KEY_FIRE);
	Press(host, 2);
	for (size_t i = 0; i < names.size(); i++)
	{
		if (i > 0)
			host.keys.push_back(KEY_FIRE);		// enter another driver
		host.keys.push_back(Text(names[i]));
		host.keys.push_back(KEY_FIRE);
	}
	if (names.size() < MAX_COMPETITORS)
		Press(host, 2);
	host.keys.push_back(KEY_FIRE);
}

static RaceOutcome EndOfTheTest( const RaceSetup &, int )
{
	throw QuitGame();
}

#define CHECK_RACES( host, count ) \
	do { CHECK((host).races.size() == count); if ((host).races.size() != count) return; } while (0)


/*	======================================================================================= */
/*	Rules																					*/
/*	======================================================================================= */

static std::string State( void )
{
	char text[16];
	snprintf(text, sizeof(text), "%08lx%02x", static_cast<unsigned long>(random_state.value), random_state.next);
	return text;
}

static void SetState( const std::string &text )
{
	random_state.value = static_cast<uint32_t>(std::stoul(text.substr(0, 8), 0, 16));
	random_state.next = static_cast<uint8_t>(std::stoul(text.substr(8), 0, 16));
}

static std::string Table( const Championship &championship, bool holes )
{
	std::ostringstream table;
	for (const Competitor &c : championship.people)
	{
		table << ' ' << c.raced << '/' << c.wins << '/' << c.best_laps;
		if (holes)
			table << '/' << c.holes_left;
	}
	return table.str();
}

static std::string Order( const Championship &championship )
{
	std::string order = " ";
	for (int person : championship.Order())
		order += static_cast<char>('0' + person);
	return order;
}

static void TestOriginal( const char *file )
{
	std::ifstream in(file);
	std::string line, kind, before;
	Championship championship;
	int races = 0, seasons = 0;

	while (std::getline(in, line))
	{
		std::istringstream values(line);
		std::ostringstream ours;
		values >> kind;
		if (kind == "people")
		{
			int count;
			values >> count;
			championship.NewGame(Names(count, "x"));
		}
		else if (kind == "season")
		{
			int division, super, last;
			values >> division >> super >> last >> before;
			CHECK(championship.last_draw == last);
			SetState(before);
			championship.StartSeason(division);
			championship.StartRound(0);
			ours << "season " << division << ' ' << super << ' ' << last << ' ' << before << ' '
				 << championship.opponents[0] << ' ' << championship.opponents[1];
			CHECK(line == ours.str());
			seasons++;
		}
		else if (kind == "race")
		{
			int won, best_lap, lap_time, race_time, holes;
			values >> won >> best_lap >> lap_time >> race_time >> holes >> before;
			SetState(before);
			championship.EndRace(won != 0, best_lap != 0, lap_time, race_time, holes);
			ours << ' ' << State() << Table(championship, false) << Order(championship);
			std::getline(values, line);
			CHECK(line == ours.str());
			CHECK(championship.Racer().holes_left == holes);
			championship.NextTurn();
			races++;
		}
		else if (kind == "bonus")
		{
			CHECK(championship.RoundIsOver());
			championship.GiveBonus();
			CHECK(line == "bonus" + Table(championship, false) + Order(championship));
			if (championship.round == 0)
				championship.StartRound(1);
		}
		else if (kind == "end")
		{
			championship.EndSeason();
			ours << "end " << championship.season << Table(championship, true);
			CHECK(line == ours.str());
		}
	}
	CHECK(seasons == 42);
	CHECK(races == 420);
}

// A damaged file is refused or read as it is, but never leaves something which cannot be
static void TestDamagedFiles( void )
{
	Championship championship, read;
	int division = -1;
	League league = STANDARD_LEAGUE;

	championship.NewGame({ "Ann", "Bob 2", "ABCDEFGHIJKL" });
	championship.StartSeason(0);
	for (int round = 0; round < ROUNDS_PER_SEASON; round++)
	{
		championship.StartRound(round);
		for (; !championship.RoundIsOver(); championship.NextTurn())
			championship.EndRace(championship.turn != 1, true, 5000 + championship.turn, 15000, 9 - round);
		championship.GiveBonus();
	}
	championship.EndSeason();
	const std::string good = championship.Write(2, SUPER_LEAGUE);
	CHECK(read.Read(good, &division, &league));
	CHECK(division == 2 && league == SUPER_LEAGUE && read.season == 1);
	CHECK(read.Write(2, SUPER_LEAGUE) == good);
	CHECK(Table(read, true) == " 2/4/4/8 2/0/2/8 2/2/2/8");		// the first one keeps an equal race time

	Season season;
	season.NewGame("Ann");
	CHECK(!read.Read(season.Write(), &division, &league));
	CHECK(!season.Read(good));
	for (size_t i = 0; i < good.size(); i++)
	{
		std::string bad = good.substr(0, i);
		for (int kind = 0; kind < 2; kind++)
		{
			Championship other;
			division = 0;
			if (other.Read(bad, &division, &league))
			{
				CHECK(other.Count() >= MIN_COMPETITORS && other.Count() <= MAX_COMPETITORS);
				CHECK(division >= 0 && division < NUM_DIVISIONS);
				CHECK(other.season >= 0 && other.season < SEASONS_IN_CHAMPIONSHIP);
				for (const Competitor &c : other.people)
					CHECK(!c.name.empty() && c.raced >= 0 && c.holes_left >= 0 && c.holes_left <= MAX_HOLES);
			}
			else
				CHECK(other.Empty() && division == 0);
			bad = good;
			bad[i] = static_cast<char>(255 - bad[i]);
		}
	}
}


/*	======================================================================================= */
/*	Through the menus																		*/
/*	======================================================================================= */

// Four seasons in division 4, then everything begins again with the same people
static void TestSeasons( void )
{
	FakeHost host;
	Begin(host, { "Ann", "Bob", "Cid" });
	Press(host, 3);
	host.fires_left = 100000;
	host.race = []( const RaceSetup &setup, int number )
	{
		if (number == 24)
			throw QuitGame();
		RaceOutcome outcome = Won();
		outcome.lap_time -= number % 3;
		outcome.holes_left = std::max(0, setup.holes_left - number % 3);
		return outcome;
	};
	Play(host, "/seasons");
	CHECK_RACES(host, 25);
	for (int i = 0; i < static_cast<int>(host.races.size()); i++)
	{
		const RaceSetup &r = host.races[i];
		const int person = i % 3, second_round = i / 3 % 2;
		CHECK(r.league == STANDARD_LEAGUE);
		CHECK(r.track == (second_round ? 2 : 0));
		CHECK(r.opponent == (second_round ? 9 : 10));
		CHECK(r.place == (second_round ? 0 : 1));
		CHECK(r.same_speeds == (person != 0));
		CHECK(r.holes_left == ((i == 24) ? MAX_HOLES : std::max(0, MAX_HOLES - person * (i / 3))));
	}
	HallOfFame hall;
	CHECK(SaveFolder(folder + "/seasons").LoadHallOfFame(&hall));
	CHECK(hall.tracks[0][2].lap.name == "Cid" && hall.tracks[0][2].lap.time == 4998);
	CHECK(hall.tracks[0][2].race.name == "Ann" && hall.tracks[0][2].race.time == 15100);
}

// The eighth name is the last one.  A name has twelve letters at most
static void TestEightPeople( void )
{
	FakeHost host;
	Begin(host, { "a", "b", "c", "d", "e", "f", "g", "Abcdefghijkl and more" });
	Press(host, 3);
	host.fires_left = 1000;
	host.race = []( const RaceSetup &, int number )
	{
		if (number == 16)
			throw QuitGame();
		RaceOutcome outcome = Won();
		outcome.lap_time -= number;
		return outcome;
	};
	Play(host, "/eight");
	CHECK_RACES(host, 17);
	HallOfFame hall;
	CHECK(SaveFolder(folder + "/eight").LoadHallOfFame(&hall));
	CHECK(hall.tracks[0][0].lap.name == "Abcdefghijkl" && hall.tracks[0][0].lap.time == 5000 - 7);
	CHECK(hall.tracks[0][2].lap.time == 5000 - 15);
}

// A championship needs two people.  Escape goes one step back, to the last name, and leaves at the first one
static void TestNames( void )
{
	FakeHost host;
	host.keys.push_back(KEY_FIRE);
	Press(host, 2);
	host.keys.push_back(KEY_ESCAPE);		// the first menu again
	Press(host, 2);
	host.keys.push_back(Text("Ann"));
	host.keys.push_back(KEY_FIRE);
	Press(host, 2);							// refused
	host.keys.push_back(Text("x"));			// after the message
	host.keys.push_back(KEY_ESCAPE);
	host.keys.push_back(Text("e"));
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_FIRE);			// another driver...
	host.keys.push_back(KEY_ESCAPE);		// or not yet
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(Text("Bob"));
	host.keys.push_back(KEY_FIRE);
	Press(host, 2);
	host.keys.push_back(KEY_FIRE);
	Press(host, 3);
	host.fires_left = 10;
	host.race = []( const RaceSetup &, int number ) { return number ? EndOfTheTest(RaceSetup(), 0) : Won(); };
	Play(host, "/names");
	CHECK(host.keys.empty());
	CHECK_RACES(host, 2);
	HallOfFame hall;
	CHECK(SaveFolder(folder + "/names").LoadHallOfFame(&hall));
	CHECK(hall.tracks[0][0].lap.name == "Anne");
}

// The computer wins what is left of the round, then the other round is raced
static void TestAbandon( void )
{
	FakeHost host;
	Begin(host, { "Ann", "Bob", "Cid" });
	Press(host, 3);
	host.fires_left = 2;
	host.race = [&host]( const RaceSetup &, int number )
	{
		if (number == 1)
			throw QuitGame();
		RaceOutcome outcome;
		host.keys.assign(4, KEY_FIRE);			// picture, result, table, times
		host.keys.push_back(KEY_ABANDON);
		host.keys.push_back(KEY_FIRE);
		host.keys.push_back(KEY_FIRE);			// bonus
		host.keys.push_back(KEY_FIRE);			// table
		host.fires_left = 2;
		return outcome;
	};
	Play(host, "/abandon");
	CHECK(host.keys.empty());
	CHECK_RACES(host, 2);
	CHECK(host.races[1].track == 2 && host.races[1].opponent == 9 && !host.races[1].same_speeds);
}

// Practice takes the car of the last race and keeps nothing
static void TestPractice( void )
{
	FakeHost host;
	Begin(host, { "Ann", "Bob" });
	Press(host, 3);
	host.fires_left = 3;
	host.race = [&host]( const RaceSetup &setup, int number )
	{
		RaceOutcome outcome = Won();
		outcome.holes_left = setup.holes_left - 1 - number;
		if (number == 3)
		{
			host.keys.assign(5, KEY_FIRE);		// picture, result, table, times, bonus
			host.keys.push_back(KEY_FIRE);		// table
			Press(host, 2);
			host.fires_left = 3;				// division, track, preview
		}
		else if (number == 4)
		{
			outcome.lap_time = 1000;
			host.fires_left = 0;
		}
		else
			host.fires_left = 100;
		return outcome;
	};
	Play(host, "/practice");
	CHECK_RACES(host, 5);
	CHECK(host.races[3].holes_left == MAX_HOLES - 2);
	CHECK(host.races[4].opponent == -1 && host.races[4].place == -1 && !host.races[4].same_speeds);
	CHECK(host.races[4].holes_left == MAX_HOLES - 2 - 4);
	HallOfFame hall;
	CHECK(SaveFolder(folder + "/practice").LoadHallOfFame(&hall));
	CHECK(hall.tracks[0][0].lap.time == 5000);
}

static void CheckRace( const FakeHost &host, size_t race, int first_track, League league, int first_opponent, int holes_left )
{
	CHECK_RACES(host, race + 1);
	const RaceSetup &r = host.races[race];
	CHECK(r.track == first_track);
	CHECK(r.league == league);
	CHECK(r.opponent >= first_opponent && r.opponent < first_opponent + DRIVERS_PER_DIVISION);
	CHECK(r.holes_left == holes_left);
}

// Chosen with the names, then in the Escape menu.  The saved game keeps it.  Replay goes back to the first one
static void TestDivision( void )
{
	SaveFolder saves(folder + "/division");
	FakeHost host;
	host.keys.push_back(KEY_FIRE);
	Press(host, 2);
	host.keys.push_back(Text("Ann"));
	host.keys.push_back(KEY_FIRE);
	Press(host, 3);							// Race in DIVISION 4
	Press(host, 2);
	Press(host, 2);							// super league
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(Text("Bob"));
	host.keys.push_back(KEY_FIRE);
	Press(host, 2);
	host.keys.push_back(KEY_FIRE);
	Press(host, 4);
	Press(host, 2);
	host.keys.push_back(KEY_ERASE);			// it must begin with "MP"
	host.keys.push_back(Text("A"));
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_ERASE);
	host.keys.push_back(Text("pa"));
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_ESCAPE);
	Press(host, 2);							// Race in SUPER DIVISION 2
	Press(host, 1);
	Press(host, 1);
	Press(host, 3);
	host.fires_left = 2;
	host.race = EndOfTheTest;
	Play(host, "/division");
	CHECK(host.keys.empty());
	CheckRace(host, 0, Season::Track(3, 0), STANDARD_LEAGUE, Season::FirstPosition(3), MAX_HOLES);
	CHECK(saves.List()[0].name == "MPA");

	FakeHost second;
	Begin(second, { "x", "y", "z" });
	Press(second, 4);
	Press(second, 1);
	second.keys.push_back(KEY_FIRE);
	second.keys.push_back(KEY_FIRE);
	Press(second, 3);
	second.keys.push_back(KEY_FIRE);
	second.keys.push_back(KEY_FIRE);
	second.race = [&second]( const RaceSetup &, int number )
	{
		if (number == 1)
			throw QuitGame();
		RaceOutcome outcome;
		outcome.holes_left = 1;
		second.keys.assign(4, KEY_FIRE);		// picture, result, table, times
		for (int round = 0; round < ROUNDS_PER_SEASON; round++)
		{
			second.keys.push_back(KEY_ABANDON);
			second.keys.push_back(KEY_FIRE);
			second.keys.push_back(KEY_FIRE);
			second.keys.push_back(KEY_FIRE);
		}
		second.keys.push_back(KEY_ESCAPE);		// not for long
		Press(second, 2);
		Press(second, 1);
		Press(second, 1);
		Press(second, 4);
		Press(second, 3);
		second.keys.push_back(KEY_FIRE);		// the championship again
		second.keys.push_back(KEY_FIRE);
		Press(second, 3);
		second.fires_left = 2;
		return outcome;
	};
	Play(second, "/division");
	CHECK(second.keys.empty());
	CHECK_RACES(second, 2);
	CHECK(second.races[0].track == Season::Track(2, 0) && second.races[0].league == SUPER_LEAGUE);
	CheckRace(second, 1, Season::Track(2, 0), SUPER_LEAGUE, Season::FirstPosition(2), MAX_HOLES);
}

static void Practise( FakeHost &host )
{
	Press(host, 2);
	Press(host, 4);
	Press(host, 1);
	host.keys.push_back(KEY_FIRE);		// preview
	Press(host, 3);
}

// The cursor starts from the last file which has been loaded
static void Load( FakeHost &host, int lines_down )
{
	Press(host, 4);
	Press(host, 1);
	host.keys.insert(host.keys.end(), lines_down, KEY_DOWN);
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_FIRE);		// table
}

// The car of the last place which has raced, in the table which has just been loaded
static void TestPracticeAfterLoad( void )
{
	SaveFolder saves(folder + "/cars");
	Championship championship;
	Season season;

	championship.NewGame({ "a", "b", "c", "d", "e" });
	for (int i = 0; i < 5; i++)
		championship.people[i].holes_left = 9 - i;
	CHECK(saves.Save(0, "MPFIVE", championship.Write(0, STANDARD_LEAGUE)));
	championship.NewGame({ "f", "g" });
	championship.people[0].holes_left = championship.people[1].holes_left = 1;
	CHECK(saves.Save(1, "MPTWO", championship.Write(0, STANDARD_LEAGUE)));
	season.NewGame("Solo");
	season.holes_left = 2;
	CHECK(saves.Save(2, "SOLO", season));

	FakeHost host;
	Begin(host, { "x", "y", "z" });
	Load(host, 0);
	Practise(host);			// nobody has raced
	Press(host, 3);
	for (int round = 0; round < ROUNDS_PER_SEASON; round++)
	{
		host.keys.push_back(KEY_ABANDON);
		host.keys.insert(host.keys.end(), 3, KEY_FIRE);		// yes, bonus, table
	}
	Practise(host);			// the fifth one was the last
	Load(host, 1);
	Practise(host);			// there are only two people
	Load(host, 1);
	Practise(host);			// a game for one person changes nothing
	host.race = []( const RaceSetup &, int ) { return Won(); };
	Play(host, "/cars");
	CHECK(host.keys.empty());
	CHECK_RACES(host, 4);
	CHECK(host.races[0].holes_left == 9 && host.races[1].holes_left == 5);
	CHECK(host.races[2].holes_left == MAX_HOLES && host.races[3].holes_left == MAX_HOLES);
}

// From a championship to a game for one person and back, by the saved games
static void TestSaves( void )
{
	SaveFolder saves(folder + "/games");
	Championship championship;
	Season season;
	int division;
	League league;

	championship.NewGame({ "Ann", "Bob" });
	championship.people[0].holes_left = 4;
	championship.season = 3;
	CHECK(saves.Save(0, "MPA", championship.Write(1, STANDARD_LEAGUE)));
	season.NewGame("Solo");
	std::swap(season.driver_at[11], season.driver_at[1]);		// in division 1
	season.division = 3;
	season.league = SUPER_LEAGUE;
	season.holes_left = 6;
	CHECK(saves.Save(1, "SOLO", season));

	// one person loads the championship and plays its last season; then all begins again
	FakeHost host;
	host.keys.assign(2, KEY_FIRE);
	host.keys.push_back(Text("Other"));
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_FIRE);
	Press(host, 4);
	Press(host, 2);
	host.keys.push_back(KEY_RIGHT);
	host.keys.push_back(Text("MPB"));		// not for one person
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_ESCAPE);
	Press(host, 4);
	Press(host, 1);
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_FIRE);
	Press(host, 3);
	host.fires_left = 1000;
	host.race = []( const RaceSetup &, int number ) { return (number == 4) ? EndOfTheTest(RaceSetup(), 0) : Won(); };
	Play(host, "/games");
	CHECK_RACES(host, 5);
	CHECK(host.races[0].place == 1 && host.races[0].track == Season::Track(1, 0));
	CHECK(host.races[0].holes_left == 4 && host.races[1].holes_left == MAX_HOLES);
	CHECK(host.races[4].holes_left == MAX_HOLES);
	CHECK(saves.List()[2 + SLOTS_PER_COLUMN].name.empty());

	// a championship takes the division and the league of the person, but nobody else
	FakeHost second;
	Begin(second, { "x", "y", "z" });
	Press(second, 4);
	Press(second, 1);
	second.keys.push_back(KEY_DOWN);
	second.keys.push_back(KEY_FIRE);
	second.keys.push_back(KEY_FIRE);
	Press(second, 4);
	Press(second, 2);
	second.keys.push_back(KEY_DOWN);
	second.keys.push_back(KEY_DOWN);
	second.keys.push_back(Text("c"));
	second.keys.push_back(KEY_FIRE);
	second.keys.push_back(KEY_FIRE);
	Press(second, 3);
	second.fires_left = 2;
	second.race = EndOfTheTest;
	Play(second, "/games");
	CHECK(second.keys.empty());
	CheckRace(second, 0, Season::Track(3, 0), SUPER_LEAGUE, Season::FirstPosition(3), MAX_HOLES);
	std::string text;
	CHECK(saves.List()[4].name == "MPC");
	CHECK(saves.Load(4, &text) && championship.Read(text, &division, &league));
	CHECK(championship.Count() == 3 && championship.people[2].name == "z" && division == 3 && league == SUPER_LEAGUE);
}

// By the menu which Escape opens
static void TestLeave( void )
{
	FakeHost host;
	Begin(host, { "Ann", "Bob" });
	host.keys.push_back(KEY_ESCAPE);
	host.keys.push_back(KEY_ESCAPE);		// stays
	host.keys.push_back(KEY_ESCAPE);
	Press(host, 3);							// another game
	host.keys.push_back(KEY_ESCAPE);
	host.keys.push_back(KEY_FIRE);			// continue
	Press(host, 2);
	host.keys.push_back(Text("Cid"));
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(Text("Dan"));
	host.keys.push_back(KEY_FIRE);
	Press(host, 2);
	host.keys.push_back(KEY_FIRE);
	host.keys.push_back(KEY_ESCAPE);
	Press(host, 4);
	host.fires_left = 5;
	Play(host, "/leave");
	CHECK(host.keys.empty());
	CHECK(host.fires_left == 5);		// it did not wait for anything more
}


/*	======================================================================================= */
/*	Screens																					*/
/*	======================================================================================= */

// Championships which have been played on the original too: which of its screens are in tests/reference/screens,
// counted from the first card
static const struct { int people, screen; const char *name; } looks[] =
{
	{ 2, -3, "start" }, { 2, 3, "record" }, { 2, 4, "result" }, { 2, 7, "card" }, { 2, 14, "table" }, { 2, 26, "lost" }, { 2, 28, "times" },
	{ 2, 29, "bonus" }, { 2, 118, "final" },
	{ 3, 3, "record" }, { 3, 18, "times" }, { 3, 19, "bonus" },		// in the super league
	{ 4, 25, "bonus" }, { 5, 31, "bonus" }, { 6, 37, "bonus" }, { 7, 43, "bonus" },
	{ 8, 49, "bonus" }, { 8, 75, "result4" }, { 8, 81, "result5" }, { 8, 87, "result6" }, { 8, 94, "result7" }, { 8, 97, "card" },
	{ 8, 100, "result8" }, { 8, 101, "table" }, { 8, 102, "times" }
};

static void DrawScreens( int people, const std::string &drawn )
{
	const Names everybody = { "Ann", "Bob 2", "ABCDEFGHIJKL", "dora", "Ed.", "Flo:Gus", "h", "Abcdefgh/ 99" };
	FakeHost host;
	int written = 0;

	Begin(host, Names(everybody.begin(), everybody.begin() + people));
	if (people == 3)
	{
		host.keys.push_back(KEY_ESCAPE);		// SUPER DIVISION 1
		Press(host, 2);
		Press(host, 1);
		Press(host, 2);
	}
	Press(host, 3);
	host.fires_left = 1000;
	const int first_card = static_cast<int>(host.keys.size());
	host.look = [&]( const AmigaScreen &screen, int key )
	{
		for (const auto &look : looks)
			if (look.people == people && look.screen == key - first_card)
			{
				std::ostringstream name;
				name << drawn << "/people" << people << '_' << look.name << ".ppm";
				WritePicture(screen, screen.target, name.str());
				written++;
			}
	};
	host.race = [people]( const RaceSetup &setup, int number )
	{
		const int person = number % people, round = number / people % 2, season = number / people / 2;
		if (season == 4)
			throw QuitGame();
		RaceOutcome outcome;
		outcome.lap_time = 4800 + 37 * ((person * 5 + round * 3 + season) % 8);
		outcome.holes_left = std::max(0, setup.holes_left - person % 3);
		outcome.wrecked = ((person + 2 * round + season) % 7 == 3);
		if (!outcome.wrecked)
		{
			outcome.race_time = 3 * outcome.lap_time + 250;
			outcome.won = ((person + round + season) % 3 != 0);
			outcome.best_lap = ((person * 2 + round + season) % 5 < 2);
		}
		return outcome;
	};
	std::ostringstream saves;
	saves << "/people" << people;
	Play(host, saves.str());
	for (const auto &look : looks)
		written -= (look.people == people);
	CHECK(written == 0);
}

int main( int argc, char **argv )
{
	if (argc < 5)
		return 2;
	pictures = std::string(argv[1]) + "/pictures";
	folder = argv[2];
	TestOriginal(argv[3]);
	TestDamagedFiles();
	TestSeasons();
	TestEightPeople();
	TestNames();
	TestAbandon();
	TestPractice();
	TestPracticeAfterLoad();
	TestDivision();
	TestSaves();
	TestLeave();
	for (int people = MIN_COMPETITORS; people <= MAX_COMPETITORS; people++)
		DrawScreens(people, argv[4]);
	printf("%-14s %s\n", "championships", failures ? "FAILED" : "good");
	return failures ? 1 : 0;
}
