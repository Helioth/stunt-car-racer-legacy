/**************************************************************************

    Game.h - What the menus ask for: pictures, keys, races

    Everything which depends on the computer is asked of Controls.h, Display.h
    and car_sound_player.

 **************************************************************************/

#ifndef _GAME
#define _GAME

#include <string>
#include "AmigaScreen.h"
#include "FrontEnd.h"
#include "Keys.h"
#include "Road.h"

class Game : public FrontEndHost
{
public:
	// amiga_view: see RaceClock.h
	Game( bool amiga_view, const std::string &save_folder ) : amiga_view(amiga_view), keys(save_folder) {}

	bool Load( const std::string &data );		// the folder of the data.  Before anything else

	void Frame( const AmigaScreen &screen );
	double Time( void );
	bool NextKey( KeyPress *key );
	void Driver( const std::string &name );
	void ShowKeys( AmigaScreen &screen, const std::vector<std::string> &names );
	void DrawPreview( AmigaScreen &screen, int track, League league, int view );
	RaceOutcome Race( const RaceSetup &setup );

	// A menu, then the start of a race: everything that a player needs is used once
	void Check( void );

private:
	void Play( void );

	const bool amiga_view;
	PlayersKeys keys;
	std::string driver;
	AmigaScreen canvas;
	Road last_road;
};

#endif	/* _GAME */
