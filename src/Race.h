/**************************************************************************

    Race.h - One race, or practice alone on the track: the order in which things
             happen during an update, laps, clock, messages, end of the race

    The original does the same things in the same order (race.loop): with the same
    random numbers and the same keys, a race is the same to the last bit.

 **************************************************************************/

#ifndef _RACE
#define _RACE

#define RACE_NO_TIME		(54000)			// the same as NO_TIME of Season.h
#define RACE_NOT_SHOWN		(-1)			// the dashboard has not shown this time yet

enum RaceCar { PLAYER, OPPONENT, RACE_CARS };

enum RacePrompt
{
	PROMPT_NONE,
	PROMPT_DROP_START,
	PROMPT_PRESS_FIRE,
	PROMPT_WRECK,
	PROMPT_RACE_WON,
	PROMPT_RACE_LOST,
	PROMPT_LAPS_OVER
};

struct RaceState
{
	bool practice;				// alone on the track
	int updates;

	int lap[RACE_CARS];
	bool on_first_half[RACE_CARS];

	// Hundredths of a second, 13 per update however long it lasts: see Pace.h
	int clock[RACE_CARS];		// of the current lap
	int best_lap;				// of the race, whoever has done it
	bool best_lap_by_opponent;
	int shown_best_lap;			// on the dashboard: a little later for the player
	bool shown_best_by_player;	// light of the stop watch
	int player_best_lap;
	int player_total;
	int player_race_time;		// RACE_NO_TIME if the player has not finished
	int shown_time;				// on the dashboard: the clock, or for a while the lap which is over
	bool shown_time_in_full;	// with the hundredths
	int shown_lap_countdown;

	int laps_when_finished;		// 0 until one of the cars has done the race
	bool lost;
	bool wrecked;
	int end_countdown;			// WRECK, RACE WON... are blinking
	bool ending;				// as soon as the car is on the road
	bool odd_update;			// the end waits for one of them
	bool waits_for_fire;
	bool over;					// back to the menus

	RacePrompt prompt;
	bool white_prompt;
	RacePrompt shown_prompt;	// in the picture, which is drawn before the damage and the laps are known
	bool shown_in_white;

	bool winning;				// light of the chequered flag
	int distance;				// shown on the dashboard
	bool distance_known;		// from the first update
	bool opponent_behind;		// even at distance 0: the dashboard shows its sign
	int speed_bar;				// pixels
};
extern RaceState race;

// The road must be open.  opponent: 0 to 10, or -1 for practice.  place: 0 or 1 when several people
// play, see RaceSetup in FrontEnd.h
void StartRace( int opponent, int holes_left, int place = -1 );

// input: what the player asks for, see Driving.h.  leave: the player wants to go back
// to the menus, which is only possible on the road or under the crane
void UpdateRace( int input, bool leave );
void PressFire( void );			// at the end
void PauseRace( bool paused );
int SpeedBar( int speed );		// its length in pixels

#endif	/* _RACE */
