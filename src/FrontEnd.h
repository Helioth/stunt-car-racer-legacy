/**************************************************************************

    FrontEnd.h - The game of the Amiga version: menus, seasons of one person or
                 of several people, practice, hall of fame, saved games

    The game is told in the same order as the original program: each function
    draws a screen, waits for the player and goes on.  What belongs to the
    machine (window, keys, races) is behind FrontEndHost, so that the whole
    game can also be played by a test without a window.

 **************************************************************************/

#ifndef _FRONT_END
#define _FRONT_END

#include <string>
#include <vector>
#include "AmigaScreen.h"
#include "Championship.h"
#include "Screens.h"
#include "Season.h"

enum FrontEndKey
{
	KEY_NONE = 0,
	KEY_UP = 256,
	KEY_DOWN,
	KEY_LEFT,
	KEY_RIGHT,
	KEY_FIRE,			// Space or Return
	KEY_ESCAPE,
	KEY_ERASE,
	KEY_ABANDON,		// F1
	KEY_OTHER
};

struct KeyPress
{
	int key;			// FrontEndKey
	int digit;			// 1 to 9 for the figures, whatever the keyboard; otherwise 0
	int driving;		// what it does during a race: DRIVE_... of Driving.h
	std::string text;	// what has been typed

	KeyPress( int key = KEY_NONE ) : key(key), digit(0), driving(0) {}
};

struct RaceSetup
{
	int track;
	League league;
	int opponent;		// -1: practice
	int holes_left;

	// Several people
	int place;			// of the opponent, 0 or 1 among those of the season, or -1
	bool same_speeds;	// he has already raced in this round, and drives as fast against everyone

	RaceSetup() : track(0), league(STANDARD_LEAGUE), opponent(-1), holes_left(MAX_HOLES), place(-1), same_speeds(false) {}
};

struct RaceOutcome
{
	bool won, best_lap;	// both FALSE for a race which has been abandoned
	bool wrecked;
	int lap_time;		// best lap of the player, or NO_TIME
	int race_time;		// or NO_TIME if he has not finished
	int holes_left;

	RaceOutcome() : won(false), best_lap(false), wrecked(false), lap_time(NO_TIME), race_time(NO_TIME), holes_left(MAX_HOLES) {}
};

// Thrown by the host when the window is closed, and by "Quit the Game"
struct QuitGame {};

class FrontEndHost
{
public:
	virtual ~FrontEndHost() {}
	virtual void Frame( const AmigaScreen &screen ) = 0;	// shows one picture and waits for the next one
	virtual double Time( void ) = 0;						// seconds
	virtual bool NextKey( KeyPress *key ) = 0;
	virtual void Driver( const std::string & ) {}			// who drives from now on, with his own keys
	virtual void ShowKeys( AmigaScreen &, const std::vector<std::string> & ) {}		// those of these players
	virtual void DrawPreview( AmigaScreen &screen, int track, League league, int view ) = 0;
	virtual RaceOutcome Race( const RaceSetup &setup ) = 0;
};

class FrontEnd
{
public:
	FrontEnd( FrontEndHost &host, const std::string &pictures, const std::string &save_folder );
	bool Ready( void ) const { return ready; }	// FALSE: the pictures are missing
	void Run( void );							// until QuitGame is thrown

private:
	enum { BACK = -1, SHOW_KEYS = -2 };

	void SelectGame( void );
	bool EnterName( std::string *name );
	void Portraits( void );
	void ShowDrivers( void );
	void MainMenu( void );
	bool Leave( void );
	void Practise( void );
	void PlaySeason( void );
	bool ShowRaceCard( void );
	bool Files( void );
	bool Replay( void );
	bool ChooseSlot( bool saving );
	bool LoadHall( int slot );
	std::string NameFor( const SaveSlot &slot ) const;
	bool NameSuits( const std::string &name ) const;
	void HallOfFamePage( void );
	bool Preview( int track, League league );
	RaceOutcome RaceOnTrack( int track, League league, int opponent );
	void KeepRecords( const RaceOutcome &outcome, int track, League league, bool *lap, bool *race );
	void Picture( const char *name );
	void Message( const std::vector<std::string> &lines );
	void Quit( void );

	// Several people: Multiplayer.cpp
	bool EnterCompetitors( void );
	std::string DivisionLine( void ) const;
	void ChooseDivision( void );
	void PlayChampionship( void );
	bool ChampionshipRace( void );
	void ResultsTable( void );
	bool LoadGame( int slot );

	int Menu( const std::vector<std::string> &items, int selected, bool heading, const char *corner = "", const char *keys = "" );
	void ShowKeys( void );
	void ShowTitle( bool heading );
	void Fade( void );
	void FadeIn( void );
	void FadeOut( const char *next );
	KeyPress WaitKey( void );
	KeyPress WaitJoystick( void );
	void WaitFire( void );
	void Wait( double seconds );
	void WaitUntil( double time );
	void DropKeys( void );

	FrontEndHost &host;
	AmigaScreen screen;
	Season season, season_start;
	Championship championship;		// empty when only one person plays
	HallOfFame hall;
	SaveFolder saves;
	Screens screens;
	bool ready;
	int practised;			// the last track, 0 or 1 in its division; -1 after a season
};

#endif	/* _FRONT_END */
