/**************************************************************************

    Season.cpp - Rules of the single player league, as in the Amiga version

 **************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "AmigaMath.h"
#include "Season.h"

namespace fs = std::filesystem;

#define LARGEST_FILE	(100000)
#define CHOICES_FILE	"/last_slots.txt"

/*	========= */
/*	Constants */
/*	========= */

const char *const league_track_names[NUM_LEAGUE_TRACKS] =
{
	"LITTLE RAMP", "STEPPING STONES", "HUMP BACK", "BIG RAMP",
	"SKI JUMP", "DRAW BRIDGE", "HIGH JUMP", "ROLLER COASTER"
};

static const char *const driver_names[NUM_DRIVERS - 1] =
{
	"Hot Rod", "Whizz Kid", "Bad Guy", "The Dodger", "Big Ed", "Max Boost",
	"Dare Devil", "High Flyer", "Bully Boy", "Jumping Jack", "Road Hog"
};

// Tracks of each division, from division 4 to division 1
static const int division_tracks[NUM_DIVISIONS * 2] = { 0, 2, 1, 3, 6, 7, 4, 5 };

// Who meets whom, by place in the division at the start of the season
static const int first_of_pair[RACES_PER_SEASON]  = { 0, 0, 0, 0, 1, 1 };
static const int second_of_pair[RACES_PER_SEASON] = { 1, 1, 2, 2, 2, 2 };


/*	======================================================================================= */
/*	Season																					*/
/*	======================================================================================= */

Season::Season()
{
	NewGame("");
}

void Season::NewGame( const std::string &player_name )
{
	player = player_name.substr(0, NAME_LENGTH);
	for (int i = 0; i < NUM_DRIVERS; i++)
		driver_at[i] = i;
	league = STANDARD_LEAGUE;
	division = 0;
	holes_left = MAX_HOLES;
	StartSeason();
}

void Season::StartSeason( void )
{
	race = 0;
	for (int i = 0; i < NUM_DRIVERS; i++)
	{
		raced[i] = wins[i] = best_laps[i] = 0;
		standings[i] = driver_at[i];
	}
}

const std::string &Season::DriverName( int driver ) const
{
	static std::string names[NUM_DRIVERS - 1];
	if (driver < 0 || driver >= PLAYER_DRIVER)
		return player;
	if (names[driver].empty())
		names[driver] = driver_names[driver];
	return names[driver];
}

int Season::Track( int of_division, int which )
{
	return division_tracks[of_division * 2 + which];
}

void Season::Pair( int of_division, int of_race, int *first, int *second ) const
{
	int position = FirstPosition(of_division);
	*first = driver_at[position + first_of_pair[of_race]];
	*second = driver_at[position + second_of_pair[of_race]];
}

int Season::Opponent( void ) const
{
	int first, second;
	Pair(division, race, &first, &second);
	if (first == PLAYER_DRIVER) return second;
	if (second == PLAYER_DRIVER) return first;
	return -1;
}

// The numbers are drawn in the same order as by the original: the same ones give the same season
RaceResult Season::PlayRound( bool player_won, bool player_best_lap )
{
	RaceResult result = { -1, -1, -1, -1 };
	int strength[NUM_DRIVERS];

	for (int i = NUM_DRIVERS - 1; i >= 0; i--)
		strength[i] = (NUM_DRIVERS - i) * 10 + (Random() & 0x3f);

	for (int d = 0; d < NUM_DIVISIONS; d++)
	{
		RaceResult r;
		Pair(d, race, &r.first, &r.second);
		++raced[r.first];
		++raced[r.second];

		// five times out of eight the winner also has the best lap
		const bool same = Random() < 160;
		if (r.first == PLAYER_DRIVER || r.second == PLAYER_DRIVER)
		{
			const int other = (r.first == PLAYER_DRIVER) ? r.second : r.first;
			r.winner = player_won ? PLAYER_DRIVER : other;
			r.best_lap = player_best_lap ? PLAYER_DRIVER : other;
		}
		else
		{
			bool first_wins = strength[r.first] > strength[r.second];
			if (strength[r.first] == strength[r.second])
				first_wins = (Random() & 1) == 0;
			r.winner = first_wins ? r.first : r.second;
			r.best_lap = (first_wins == same) ? r.first : r.second;
		}
		++wins[r.winner];
		++best_laps[r.best_lap];
		if (d == division)
			result = r;
		SortDivision(d);
	}
	++race;
	return result;
}

// Points, then wins, then luck.  The order found after the last race is the one which counts at the end
void Season::SortDivision( int of_division )
{
	int *const order = &standings[FirstPosition(of_division)];

	std::copy(&driver_at[FirstPosition(of_division)], &driver_at[FirstPosition(of_division) + DRIVERS_PER_DIVISION], order);
	for (bool swapped = true; swapped; )
	{
		swapped = false;
		for (int i = 0; i + 1 < DRIVERS_PER_DIVISION; i++)
		{
			const int a = order[i], b = order[i+1];
			bool swap = Points(a) < Points(b);
			if (Points(a) == Points(b))
				swap = (wins[a] == wins[b]) ? (Random() & 1) != 0 : wins[a] < wins[b];
			if (swap)
			{
				std::swap(order[i], order[i+1]);
				swapped = true;
			}
		}
	}
}

void Season::Standings( int of_division, int order[DRIVERS_PER_DIVISION] ) const
{
	for (int i = 0; i < DRIVERS_PER_DIVISION; i++)
		order[i] = standings[FirstPosition(of_division) + i];
}

Season::Changes Season::EndSeason( void )
{
	Changes changes = { -1, -1, false, false, false };

	std::copy(standings, standings + NUM_DRIVERS, driver_at);

	const int first = FirstPosition(division), last = first + DRIVERS_PER_DIVISION - 1;
	const bool top = (division == NUM_DIVISIONS - 1);
	const bool player_first = (driver_at[first] == PLAYER_DRIVER);

	if (!top)
		changes.promoted = driver_at[first];
	else if (player_first && league == STANDARD_LEAGUE)
	{
		changes.promoted = PLAYER_DRIVER;
		changes.to_super_league = true;
	}
	else if (player_first)
		changes.champion = true;
	changes.player_promoted = (changes.promoted == PLAYER_DRIVER);
	if (division != 0 && !changes.to_super_league && !changes.champion)
		changes.relegated = driver_at[last];

	if (changes.to_super_league)
	{
		// everything starts again from division 4
		league = SUPER_LEAGUE;
		for (int i = 0; i < NUM_DRIVERS; i++)
			driver_at[i] = i;
		division = 0;
		holes_left = MAX_HOLES;
		return changes;
	}

	for (int d = 0; d < NUM_DIVISIONS - 1; d++)
	{
		int position = FirstPosition(d), driver = driver_at[position];
		driver_at[position] = driver_at[position - 1];
		driver_at[position - 1] = driver;
	}
	if (changes.champion)
		holes_left = MAX_HOLES;
	else
	{
		for (int i = 0; i < NUM_DRIVERS; i++)
			if (driver_at[i] == PLAYER_DRIVER)
				division = NUM_DIVISIONS - 1 - i / DRIVERS_PER_DIVISION;
		if (division == 0)
			holes_left = MAX_HOLES;
	}
	return changes;
}


/*	======================================================================================= */
/*	Files: one value per line, with its name												*/
/*	======================================================================================= */

#define SEASON_HEADER	"Stunt Car Racer season 1"
#define HALL_HEADER		"Stunt Car Racer hall of fame 1"

static std::string WriteList( const char *name, const int *values, int count )
{
	std::ostringstream out;
	out << name;
	for (int i = 0; i < count; i++)
		out << ' ' << values[i];
	out << '\n';
	return out.str();
}

bool CleanName( const std::string &name, size_t longest )
{
	if (name.empty() || name.size() > longest) return false;
	for (size_t i = 0; i < name.size(); i++)
		if (name[i] < 32 || name[i] > 126) return false;
	return true;
}

std::string Season::Write( void ) const
{
	std::ostringstream out;
	int super = league;
	out << SEASON_HEADER "\n" << "player " << player << '\n';
	out << WriteList("super_league", &super, 1) << WriteList("division", &division, 1);
	out << WriteList("holes_left", &holes_left, 1) << WriteList("positions", driver_at, NUM_DRIVERS);
	return out.str();
}

bool Season::Read( const std::string &text )
{
	Season s;
	std::istringstream in(text);
	std::string line, name;
	int super = -1, count = 0, seen = 0;

	if (!std::getline(in, line) || line != SEASON_HEADER) return false;
	s.division = s.holes_left = -1;
	while (std::getline(in, line))
	{
		std::istringstream values(line);
		values >> name;
		if (name == "player")
			s.player = line.size() > 7 ? line.substr(7) : "";
		else if (name == "super_league") values >> super;
		else if (name == "division") values >> s.division;
		else if (name == "holes_left") values >> s.holes_left;
		else if (name == "positions")
		{
			seen = 0;	// a second list is checked like the first one
			for (count = 0; count < NUM_DRIVERS && values >> s.driver_at[count]; count++)
				if (s.driver_at[count] >= 0 && s.driver_at[count] < NUM_DRIVERS)
					seen |= 1 << s.driver_at[count];
		}
	}
	// every driver must be there once, and the player in the division he is said to be in
	if (!CleanName(s.player, NAME_LENGTH) || (super != 0 && super != 1) || count != NUM_DRIVERS ||
		seen != (1 << NUM_DRIVERS) - 1 || s.division < 0 || s.division >= NUM_DIVISIONS ||
		s.holes_left < 0 || s.holes_left > MAX_HOLES)
		return false;
	int position = 0;
	while (s.driver_at[position] != PLAYER_DRIVER) position++;
	if (position / DRIVERS_PER_DIVISION != NUM_DIVISIONS - 1 - s.division) return false;

	s.league = super ? SUPER_LEAGUE : STANDARD_LEAGUE;
	s.StartSeason();
	*this = s;
	return true;
}

void HallOfFame::Merge( const HallOfFame &other )
{
	for (int l = 0; l < 2; l++)
		for (int t = 0; t < NUM_LEAGUE_TRACKS; t++)
		{
			if (other.tracks[l][t].lap.time < tracks[l][t].lap.time)
				tracks[l][t].lap = other.tracks[l][t].lap;
			if (other.tracks[l][t].race.time < tracks[l][t].race.time)
				tracks[l][t].race = other.tracks[l][t].race;
		}
}

std::string HallOfFame::Write( void ) const
{
	std::ostringstream out;
	out << HALL_HEADER "\n";
	for (int l = 0; l < 2; l++)
		for (int t = 0; t < NUM_LEAGUE_TRACKS; t++)
			for (int kind = 0; kind < 2; kind++)
			{
				const Record &r = kind ? tracks[l][t].race : tracks[l][t].lap;
				if (!r.name.empty())
					out << (kind ? "race " : "lap ") << l << ' ' << t << ' ' << r.time << ' ' << r.name << '\n';
			}
	return out.str();
}

bool HallOfFame::Read( const std::string &text )
{
	HallOfFame h;
	std::istringstream in(text);
	std::string line, kind;

	if (!std::getline(in, line) || line != HALL_HEADER) return false;
	while (std::getline(in, line))
	{
		std::istringstream values(line);
		int l = -1, t = -1;
		Record r;
		if (!(values >> kind >> l >> t >> r.time)) return false;
		std::getline(values, r.name);
		if (!r.name.empty()) r.name.erase(0, 1);	// the space before it
		if ((kind != "lap" && kind != "race") || l < 0 || l > 1 || t < 0 || t >= NUM_LEAGUE_TRACKS ||
			r.time <= 0 || r.time > NO_TIME || !CleanName(r.name, NAME_LENGTH))
			return false;
		(kind == "race" ? h.tracks[l][t].race : h.tracks[l][t].lap) = r;
	}
	*this = h;
	return true;
}

std::string FormatTime( int time )
{
	char text[16];
	if (time <= 0 || time >= NO_TIME) return "-------";
	snprintf(text, sizeof(text), "%d:%02d.%02d", time / 6000, time / 100 % 60, time % 100);
	return text;
}

// Names of files are in UTF-8, whatever the system
static fs::path PathOf( const std::string &name )
{
	return fs::u8path(name);
}

std::string SaveFolder::Default( void )
{
#ifdef _WIN32
	const wchar_t *data = _wgetenv(L"APPDATA");
	return ((data ? fs::path(data) : fs::path(".")) / "stuntcarracer").u8string();
#elif defined(__APPLE__)
	const char *home = getenv("HOME");
	return std::string(home ? home : ".") + "/Library/Application Support/stuntcarracer";
#else
	const char *data = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
	if (data && data[0] == '/') return std::string(data) + "/stuntcarracer";
	return std::string(home ? home : ".") + "/.local/share/stuntcarracer";
#endif
}

std::string SaveFolder::SlotFile( int slot ) const
{
	char name[32];
	snprintf(name, sizeof(name), "/save%02d.txt", slot + 1);
	return folder + name;
}

bool SaveFolder::Write( const std::string &file, const std::string &text ) const
{
	// write beside, then replace: a failure must not lose the previous file
	const fs::path wanted = PathOf(file), temporary = PathOf(file + ".new");
	std::error_code error;

	fs::create_directories(PathOf(folder), error);
	std::ofstream f(temporary, std::ios::binary);
	f.write(text.data(), static_cast<std::streamsize>(text.size()));
	f.close();
	if (f)
		fs::rename(temporary, wanted, error);
	if (!f || error)
	{
		printf("Cannot write %s: %s\n", file.c_str(), error ? error.message().c_str() : "the disk refuses it");
		fs::remove(temporary, error);
		return false;
	}
	return true;
}

bool SaveFolder::Read( const std::string &file, std::string *text )
{
	std::ifstream f(PathOf(file), std::ios::binary);
	if (!f) return false;
	text->resize(LARGEST_FILE);
	f.read(&(*text)[0], LARGEST_FILE);
	text->resize(static_cast<size_t>(f.gcount()));
	text->erase(std::remove(text->begin(), text->end(), '\r'), text->end());		// an editor of Windows may have added them
	return true;
}

std::vector<SaveSlot> SaveFolder::List( void ) const
{
	std::vector<SaveSlot> slots(NUM_SAVE_SLOTS);
	for (int i = 0; i < NUM_SAVE_SLOTS; i++)
	{
		std::string text;
		if (Read(SlotFile(i), &text) && text.compare(0, 5, "name ") == 0)
			slots[i].name = text.substr(5, text.find('\n') - 5);
		std::string &name = slots[i].name;
		if (!CleanName(name, SAVE_NAME_LENGTH))
			name.clear();
		name.erase(name.find_last_not_of(' ') + 1);
		std::replace(name.begin(), name.end(), ' ', '_');	// as in the lists of the Amiga
	}
	return slots;
}

int SaveFolder::FirstChoice( bool saving ) const
{
	std::string text;
	int load = 0, save = 0;
	if (Read(folder + CHOICES_FILE, &text))
		std::istringstream(text) >> load >> save;
	const int slot = saving ? save : load;
	return (slot >= 0 && slot < NUM_SAVE_SLOTS) ? slot : 0;
}

void SaveFolder::KeepChoices( int load, int save ) const
{
	std::ostringstream text;
	text << load << ' ' << save << '\n';
	Write(folder + CHOICES_FILE, text.str());
}

bool SaveFolder::Save( int slot, const std::string &name, const std::string &game ) const
{
	if (slot < 0 || slot >= NUM_SAVE_SLOTS || !CleanName(name, SAVE_NAME_LENGTH)) return false;
	if (!Write(SlotFile(slot), "name " + name + "\n" + game)) return false;
	KeepChoices(FirstChoice(false), (slot + 1) % NUM_SAVE_SLOTS);
	return true;
}

bool SaveFolder::Load( int slot, std::string *game ) const
{
	if (slot < 0 || slot >= NUM_SAVE_SLOTS || !Read(SlotFile(slot), game)) return false;
	const size_t end = game->find('\n');
	if (end == std::string::npos) return false;
	game->erase(0, end + 1);
	KeepChoices(slot, FirstChoice(true));
	return true;
}

bool SaveFolder::Load( int slot, Season *season ) const
{
	std::string game;
	return Load(slot, &game) && season->Read(game);
}

bool SaveFolder::SaveHallOfFame( const HallOfFame &hall ) const
{
	return Write(folder + "/hall_of_fame.txt", hall.Write());
}

bool SaveFolder::LoadHallOfFame( HallOfFame *hall ) const
{
	std::string text;
	return Read(folder + "/hall_of_fame.txt", &text) && hall->Read(text);
}

bool SaveFolder::SaveKeys( const std::string &keys ) const
{
	return Write(folder + "/keys.txt", keys);
}

bool SaveFolder::LoadKeys( std::string *keys ) const
{
	return Read(folder + "/keys.txt", keys);
}
