/**************************************************************************

    Season.h - Rules of the single player league, as in the Amiga version

    Four divisions of three drivers.  A season is six races in each division,
    every driver meeting each of the two others twice, once on each track of
    the division.  2 points for the race, 1 for the best lap.  At the end the
    winner of each division changes places with the last driver of the one above.

 **************************************************************************/

#ifndef _SEASON
#define _SEASON

#include <string>
#include <vector>

#define NUM_DRIVERS				(12)
#define PLAYER_DRIVER			(11)
#define NUM_DIVISIONS			(4)
#define DRIVERS_PER_DIVISION	(3)
#define RACES_PER_SEASON		(6)
#define NUM_LEAGUE_TRACKS		(8)
#define NAME_LENGTH				(12)
#define MAX_HOLES				(10)
#define LAPS_PER_RACE			(3)

// Times are in hundredths of a second
#define NO_TIME					(9 * 60 * 100)

#define NUM_SAVE_SLOTS			(30)
#define SLOTS_PER_COLUMN		(10)
#define SAVE_NAME_LENGTH		(8)

enum League { STANDARD_LEAGUE = 0, SUPER_LEAGUE = 1 };

struct Record
{
	std::string name;	// empty: no record yet
	int time;

	Record() : time(NO_TIME) {}
};

struct TrackRecords
{
	Record lap, race;
};

class HallOfFame
{
public:
	TrackRecords tracks[2][NUM_LEAGUE_TRACKS];	// [league][track]

	void Merge( const HallOfFame &other );		// keeps the best times of both
	std::string Write( void ) const;
	bool Read( const std::string &text );
};

struct RaceResult
{
	int first, second;		// the two drivers
	int winner, best_lap;
};

class Season
{
public:
	Season();

	// A division is numbered from the bottom: 0 is division 4 and 3 is division 1
	void NewGame( const std::string &player_name );
	void StartSeason( void );		// also when a season has ended: its results are forgotten

	const std::string &DriverName( int driver ) const;
	static int DivisionNumber( int division ) { return NUM_DIVISIONS - division; }
	static int FirstPosition( int division ) { return (NUM_DIVISIONS - 1 - division) * DRIVERS_PER_DIVISION; }
	static int Track( int division, int which );				// which: 0 or 1

	int RaceTrack( void ) const { return Track(division, race & 1); }
	void Pair( int of_division, int of_race, int *first, int *second ) const;
	int Opponent( void ) const;		// of the player in this race, or -1 if he is not racing

	// Runs the race of this round in the four divisions and returns the one of the player's division.
	// player_won and player_best_lap only count when he is racing
	RaceResult PlayRound( bool player_won, bool player_best_lap );
	void Standings( int of_division, int order[DRIVERS_PER_DIVISION] ) const;
	bool Finished( void ) const { return race >= RACES_PER_SEASON; }

	struct Changes
	{
		int promoted, relegated;	// drivers, or -1
		bool player_promoted;		// shows the picture with the trophy
		bool to_super_league;
		bool champion;				// already in the super league and first in division 1
	};
	Changes EndSeason( void );

	std::string Write( void ) const;
	bool Read( const std::string &text );

	std::string player;
	int driver_at[NUM_DRIVERS];		// position -> driver; 0 is the first of division 1
	int standings[NUM_DRIVERS];		// the same, in the order of the results so far
	League league;
	int division;					// the player's
	int holes_left;					// whole places left on the roll cage, out of MAX_HOLES
	int race;						// 0 to 5
	int raced[NUM_DRIVERS], wins[NUM_DRIVERS], best_laps[NUM_DRIVERS];

	int Points( int driver ) const { return wins[driver] * 2 + best_laps[driver]; }

private:
	void SortDivision( int of_division );
};

std::string FormatTime( int time );					// "m:ss.hh", or "-------" without a time
bool CleanName( const std::string &name, size_t longest );	// not empty, and only letters which can be drawn

// Saved games
struct SaveSlot
{
	std::string name;	// empty: free
};

class SaveFolder
{
public:
	explicit SaveFolder( const std::string &folder ) : folder(folder) {}

	static std::string Default( void );			// ~/.local/share/stuntcarracer

	std::vector<SaveSlot> List( void ) const;	// NUM_SAVE_SLOTS entries
	int FirstChoice( bool saving ) const;		// the game loaded last, or the slot after the one saved last
	bool Save( int slot, const std::string &name, const std::string &game ) const;
	bool Load( int slot, std::string *game ) const;
	bool Save( int slot, const std::string &name, const Season &season ) const { return Save(slot, name, season.Write()); }
	bool Load( int slot, Season *season ) const;

	bool SaveHallOfFame( const HallOfFame &hall ) const;
	bool LoadHallOfFame( HallOfFame *hall ) const;

	bool SaveKeys( const std::string &keys ) const;			// see Keys.h
	bool LoadKeys( std::string *keys ) const;

private:
	std::string SlotFile( int slot ) const;
	void KeepChoices( int load, int save ) const;
	bool Write( const std::string &file, const std::string &text ) const;
	static bool Read( const std::string &file, std::string *text );

	std::string folder;
};

extern const char *const league_track_names[NUM_LEAGUE_TRACKS];

#endif	/* _SEASON */
