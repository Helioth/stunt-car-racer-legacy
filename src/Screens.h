/**************************************************************************

    Screens.h - The menus and pictures of the Amiga version

    Each function draws a whole screen; it neither waits nor reads the keys.

 **************************************************************************/

#ifndef _SCREENS
#define _SCREENS

#include "AmigaScreen.h"
#include "Championship.h"
#include "Season.h"

class Screens
{
public:
	// championship: the people, when there are several of them.  They are the drivers PLAYER_DRIVER and more
	Screens( AmigaScreen &screen, const Season &season, const HallOfFame &hall, const Championship *championship = 0 ) :
		screen(screen), season(season), hall(hall), championship(championship) {}

	void Title( bool heading );				// the frame of the menus, without anything in it
	// "SELECT" and up to four lines.  heading: shows the division of the player.
	// corner, keys: on the right and on the left, keys which the Amiga had not, or did not tell
	void Menu( const std::vector<std::string> &items, int selected, bool pressed, bool heading, const char *corner = "", const char *keys = "" );
	void Name( const std::string &typed, const char *corner = "" );
	void Drivers( void );					// the twelve portraits
	void HallOfFameScreen( League league );
	void PreviewFrame( int track, bool instructions = true );	// everything but the track itself
	void RaceCard( const char *key = "", const char *what = "" );		// what a key does
	void NewRecord( int track, League league, bool lap, bool race );
	void Result( const RaceResult &result, int race_number );
	void StandingsScreen( const int order[DRIVERS_PER_DIVISION] );
	void ChangesScreen( const Season::Changes &changes, League old_league, int old_division );
	void Lines( const std::vector<std::string> &lines );	// a message, centred
	void Slots( bool saving, const std::vector<SaveSlot> &slots, int selected, const std::string &typed, const char *message,
				const char *keys = "" );

	// Game for several people, in ChampionshipScreens.cpp
	void ResultsTable( void );
	void TimesTable( void );				// of the round, after each race
	void BonusPoints( void );				// at the end of the round

private:
	void MenuPicture( void );
	void Corner( const char *text );
	void Heading( League league, int division );
	void RaceNumber( int row, int fine_y, int race_number );
	void TrackLine( int row, int track, int fine_y = 0 );
	void RecordLines( const TrackRecords &records, bool lap, bool race );
	void PortraitWithName( int driver, int x, int y, int shift = 0 );
	void ColourPortrait( int competitor, int x, int y );
	void TimesLines( int row, int fine_y, int bar_row );
	void TableLine( const std::string &line );
	const std::string &DriverName( int driver ) const;
	std::string Name13( int driver ) const;
	bool SeveralPeople( void ) const { return championship && !championship->Empty(); }

	AmigaScreen &screen;
	const Season &season;
	const HallOfFame &hall;
	const Championship *championship;
};

// text cut or filled up with spaces; value with spaces before it
std::string Pad( const std::string &text, size_t width );
std::string Number( int value, int width = 0 );

#endif	/* _SCREENS */
