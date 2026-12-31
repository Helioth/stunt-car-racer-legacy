/**************************************************************************

    Championship.h - Rules of the game for several people, as in the Amiga version

    Two to eight people take turns.  A season is two rounds, one on each track of
    the division.  In a round everyone races once, alone against the same driver
    of the computer: 2 points for the race, 1 for the best lap.  At the end of the
    round the best race time and the best lap of these people give the same points
    again.  After four seasons the points start again from zero.

    The division and the league belong to Season: the game for one person has the
    same ones.

 **************************************************************************/

#ifndef _CHAMPIONSHIP
#define _CHAMPIONSHIP

#include <string>
#include <vector>
#include "Season.h"

#define MIN_COMPETITORS			(2)
#define MAX_COMPETITORS			(8)
#define ROUNDS_PER_SEASON		(2)
#define SEASONS_IN_CHAMPIONSHIP	(4)
#define NOBODY					(-1)

struct Competitor
{
	std::string name;
	int raced, wins, best_laps;
	int holes_left;					// in the roll cage, never repaired before the end of the championship
	int lap_time, race_time;		// of this round, or NO_TIME

	int Points( void ) const { return wins * 2 + best_laps; }
};

class Championship
{
public:
	Championship();

	void NewGame( const std::vector<std::string> &names );
	void Restart( void );			// the same people, from zero
	void Leave( void ) { people.clear(); }
	bool Empty( void ) const { return people.empty(); }		// one person plays, by the rules of Season
	int Count( void ) const { return static_cast<int>(people.size()); }

	void StartSeason( int division );
	void StartRound( int number );
	bool RoundIsOver( void ) const { return turn >= Count(); }
	int Opponent( void ) const { return opponents[round]; }
	// The original numbers them 1, then 0: his luck and his side of the road come from it
	int OpponentPlace( void ) const { return ROUNDS_PER_SEASON - 1 - round; }
	int RaceNumber( void ) const { return round * Count() + turn; }		// 0 is the first one
	const Competitor &Racer( void ) const;		// between two rounds, the last one who has raced
	int Driver( void ) const { return PLAYER_DRIVER + turn; }		// number of the racer, after those of the computer
	// Practice takes the car of the last one who has raced.  The Amiga keeps his place in the table, not
	// his name: so does a championship which has been loaded since
	int PracticeHoles( void ) const;

	void EndRace( bool won, bool best_lap, int lap_time, int race_time, int holes_left );
	void AbandonRace( void );					// the computer wins it
	void NextTurn( void ) { turn++; }

	// Who has the best time of the round, or NOBODY.  The first one keeps it when it is only equalled
	int BestRace( void ) const;
	int BestLap( void ) const;
	void GiveBonus( void );
	void EndSeason( void );
	bool FinalSeason( void ) const { return season == SEASONS_IN_CHAMPIONSHIP - 1; }

	std::vector<int> Order( void ) const;		// of the tables

	// The Amiga forgot the season, the division and the league: a championship which had been saved
	// began its four seasons again, in division 4
	std::string Write( int division, League league ) const;
	bool Read( const std::string &text, int *division, League *league );

	std::vector<Competitor> people;		// in the order of the races
	int season, round, turn;			// from 0
	int opponents[ROUNDS_PER_SEASON];
	int last_draw;						// place in the division of the driver drawn last
	int last_racer;						// 0 when a season for one person comes after it
};

#endif	/* _CHAMPIONSHIP */
