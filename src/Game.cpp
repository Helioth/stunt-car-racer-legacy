/**************************************************************************

    Game.cpp - What the menus ask for: pictures, keys, races

 **************************************************************************/

#include <algorithm>
#include <chrono>
#include <thread>
#include "Cockpit.h"
#include "Controls.h"
#include "Damage.h"
#include "Display.h"
#include "Driving.h"
#include "Game.h"
#include "Race.h"
#include "RaceClock.h"
#include "RaceView.h"
#include "TrackPreview.h"

#define LONGEST_PICTURE		(0.25)		// seconds.  The race waits when the computer is busy for longer

bool Game::Load( const std::string &data )
{
	return LoadRoads((data + "/roads.bin").c_str()) && canvas.LoadPictures(data + "/pictures") && LoadCockpit(data + "/pictures");
}

void Game::Frame( const AmigaScreen &screen )
{
	ReadControls();
	BeginPicture();
	PresentAmigaScreen(screen);
	EndPicture();
}

double Game::Time( void )
{
	return Seconds();
}

bool Game::NextKey( KeyPress *key )
{
	return NextMenuKey(key);
}

void Game::Driver( const std::string &name )
{
	driver = name;
	UseKeys(keys.Of(name));
}

void Game::ShowKeys( AmigaScreen &screen, const std::vector<std::string> &names )
{
	::ShowKeys(*this, screen, keys, names);
}

void Game::DrawPreview( AmigaScreen &screen, int track, League league, int view )
{
	OpenRoad(track, league == SUPER_LEAGUE);
	DrawTrackPreview(screen, view);
}

RaceOutcome Game::Race( const RaceSetup &setup )
{
	OpenRoad(setup.track, setup.league == SUPER_LEAGUE, setup.same_speeds ? &last_road : NULL);
	last_road = road;
	StartRace(setup.opponent, setup.holes_left, setup.place);
	ResetRaceView();
	UpdateRaceView();
	TakeDriving();
	TakeRaceControls();
	Play();
	keys.Set(driver, KeysInUse());		// he may have chosen others during a pause
	PlayCarSound(SOUND_SILENCE, 0);
	ForgetMenuKeys();

	RaceOutcome outcome;
	outcome.won = !race.practice && !race.lost;
	outcome.best_lap = !race.practice && !race.best_lap_by_opponent && (race.laps_when_finished != 0);
	outcome.wrecked = race.wrecked;
	outcome.lap_time = race.player_best_lap;
	outcome.race_time = race.player_race_time;
	outcome.holes_left = roll_cage.holes_left;
	return outcome;
}

void Game::Play( void )
{
	RaceClock clock(canvas, amiga_view, RACE_FADE_IN);
	const double start = Seconds();
	double last = start, end = 0.0;

	while (!end || (last < end + RACE_FADE_OUT))
	{
		const double now = Seconds();
		ReadControls();
		clock.Advance(std::min(now - last, LONGEST_PICTURE));
		last = now;
		if (clock.StandsStill())
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
			continue;
		}
		if (clock.IsOver() && !end)
			end = now;
		BeginPicture();
		clock.Draw(now - start, end ? now - end : -1.0);
		EndPicture();
	}
}

void Game::Check( void )
{
	canvas.Show("title");
	for (int i = 0; i < 5; i++)
		Frame(canvas);
	OpenRoad(0, false);
	StartRace(0, 0);
	ResetRaceView();
	UpdateRaceView();
	RaceClock clock(canvas, amiga_view, 0.0);
	for (int i = 0; i < 60; i++)
	{
		clock.Advance(0.05);
		BeginPicture();
		clock.Draw(i * 0.05, -1.0);
		EndPicture();
	}
}
