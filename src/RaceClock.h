/**************************************************************************

    RaceClock.h - A race as time goes by: its updates, its pauses, its sounds
                  and its pictures

 **************************************************************************/

#ifndef _RACE_CLOCK
#define _RACE_CLOCK

#include "AmigaScreen.h"
#include "Controls.h"
#include "Keys.h"
#include "Pace.h"

// The colours come from black, then go back to it and stay so for a while
#define RACE_FADE_IN		(14 / AMIGA_PICTURES_PER_SECOND)
#define RACE_FADE_OUT		(30 / AMIGA_PICTURES_PER_SECOND)

// Time goes on by steps: the updates of the race, which last as long as on the Amiga,
// and the pictures of its screen for the engine and the wheels
class RaceClock
{
public:
	// amiga_view: with the pixels of the Amiga, and only the pictures which it showed.
	// start: when the race begins, in seconds
	RaceClock( AmigaScreen &canvas, bool amiga_view, double start );

	void Advance( double seconds );
	bool StandsStill( void ) const { return crane && !shown; }		// the picture stays while the crane takes the car
	bool IsOver( void ) const;

	// The whole picture, in the window.  since_start and since_end: seconds, for the fades.  since_end: < 0 before
	void Draw( double since_start, double since_end );

private:
	void WaitInPause( double seconds, const RaceControls &controls );
	void Update( void );
	void ShowUpdate( void );
	void StopSounds( void );
	bool UpdateIsOver( void ) const { return time >= next_update; }
	float Part( void ) const;				// since the last update: 0 to 1

	AmigaScreen &canvas;
	const bool amiga_view;
	RacePace pace;
	double time, last_update, next_update, next_step;
	double silence, under_crane;
	bool crane;					// it takes the car during this update
	bool shown;					// the last update
	bool engine_runs;
	bool leave;					// asked by the player, until the car touches the road
	bool paused;
	KeyQuestions questions;		// asked during the pause
};

#endif	/* _RACE_CLOCK */
