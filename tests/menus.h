/**************************************************************************

    menus.h - Plays the menus without any window

    The player is replaced by a list of keys, then by the fire button for ever;
    the races by results given by each test.

 **************************************************************************/

#ifndef _TEST_MENUS
#define _TEST_MENUS

#include <stdio.h>
#include <stdlib.h>
#include <deque>
#include <functional>
#include <string>
#include <vector>
#include "../src/FrontEnd.h"

static int failures = 0;

#define CHECK( condition ) \
	do { if (!(condition)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); } } while (0)

inline KeyPress Digit( int digit )
{
	KeyPress key(KEY_OTHER);
	key.digit = digit;
	key.text = static_cast<char>('0' + digit);
	return key;
}

inline KeyPress Text( const std::string &text )
{
	KeyPress key(KEY_OTHER);
	key.text = text;
	return key;
}

class FakeHost : public FrontEndHost
{
public:
	std::deque<KeyPress> keys;
	std::vector<RaceSetup> races;
	std::function<RaceOutcome( const RaceSetup &, int )> race;
	std::function<void( const AmigaScreen &, int )> look;	// what is shown when a key is given, and how many before it
	int fires_left;			// once the list of keys is empty

	FakeHost() : fires_left(0), time(0.0), asked(false), waited(false), previewed(-1), given(0), shown(0) {}

	void Frame( const AmigaScreen &screen )
	{
		shown = &screen;
		time += 1.0 / 50.0;
		waited = asked;
		if (time > 36000.0)
		{
			CHECK(!"the menus wait for ever");
			throw QuitGame();
		}
	}
	double Time( void ) { return time; }

	// A key is only given to someone who waits for it, not to the one who empties the queue
	bool NextKey( KeyPress *key )
	{
		if (!waited)
		{
			asked = true;
			return false;
		}
		asked = waited = false;
		if (look)
			look(*shown, given);
		given++;
		if (!keys.empty())
		{
			*key = keys.front();
			keys.pop_front();
			return true;
		}
		if (fires_left-- <= 0)
			throw QuitGame();
		*key = KeyPress(KEY_FIRE);
		return true;
	}
	void DrawPreview( AmigaScreen &, int track, League, int ) { previewed = track; }
	RaceOutcome Race( const RaceSetup &setup )
	{
		CHECK(setup.track == previewed);
		races.push_back(setup);
		return race(setup, static_cast<int>(races.size()) - 1);
	}

private:
	double time;
	bool asked, waited;
	int previewed, given;
	const AmigaScreen *shown;
};

inline void Press( FakeHost &host, int digit )
{
	host.keys.push_back(Digit(digit));
	host.keys.push_back(KEY_FIRE);
}

// Until the list of keys is empty, or "Quit the Game"
inline void PlayMenus( FakeHost &host, const std::string &pictures, const std::string &saves )
{
	FrontEnd front_end(host, pictures, saves);
	if (!front_end.Ready())
	{
		printf("no pictures in %s\n", pictures.c_str());
		exit(1);
	}
	try
	{
		front_end.Run();
	}
	catch (const QuitGame &)
	{
	}
}

inline RaceOutcome Won( void )
{
	RaceOutcome outcome;
	outcome.won = outcome.best_lap = true;
	outcome.lap_time = 5000;
	outcome.race_time = 15100;
	return outcome;
}

#endif	/* _TEST_MENUS */
