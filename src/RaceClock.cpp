/**************************************************************************

    RaceClock.cpp - A race as time goes by

 **************************************************************************/

#include <string.h>
#include <algorithm>
#include "Cockpit.h"
#include "Display.h"
#include "Driving.h"
#include "Race.h"
#include "RaceClock.h"
#include "RaceDisplay.h"
#include "RaceView.h"
#include "Voices.h"

// In pictures of the screen of the Amiga
#define FADE_STEP			(2)
#define FADE_STEPS			(7)			// colours have 8 levels
#define BUTTON_REST			(5.6)		// PRESS FIRE does not mind the button before

RaceClock::RaceClock( AmigaScreen &canvas, bool amiga_view, double start ) : canvas(canvas), amiga_view(amiga_view), pace(amiga_view),
	time(0.0), last_update(0.0), next_update(start), next_step(start), silence(0.0), under_crane(0.0),
	crane(false), shown(false), engine_runs(false), leave(false), paused(false)
{
	ShowUpdate();
}

void RaceClock::Advance( double seconds )
{
	const RaceControls controls = TakeRaceControls();
	if (race.waits_for_fire || race.over)
	{
		time += seconds;
		leave = false;
		if (UpdateIsOver() && !shown)
			ShowUpdate();
		if (UpdateIsOver() && race.waits_for_fire)
		{
			StopSounds();
			if ((controls.fire || controls.leave) && (time >= next_update + BUTTON_REST / AMIGA_PICTURES_PER_SECOND))
				PressFire();
		}
		return;
	}
	if (paused)
		WaitInPause(seconds, controls);
	else if (controls.pause)
	{
		paused = true;
		PauseRace(true);
	}
	else
		leave |= controls.leave;
	if (paused)
		return;

	time += seconds;
	while (std::min(next_step, next_update) <= time)
		if (next_step < next_update)
		{
			TurnEngine();
			SetEngineSound(car.revs);
			TurnCockpitWheels();
			next_step += 1.0 / AMIGA_PICTURES_PER_SECOND;
		}
		else
		{
			if (!shown)
				ShowUpdate();
			Update();
			if (race.waits_for_fire || race.over)
			{
				leave = false;
				TakeRaceControls();
				return;
			}
		}
	if (crane && (time >= silence))
		StopSounds();
	if (crane && !shown && (time >= under_crane))
		ShowUpdate();
}

void RaceClock::WaitInPause( double seconds, const RaceControls &controls )
{
	if (questions.Asking())
	{
		questions.Wait(seconds);
		if (controls.leave)
			questions.Cancel();
	}
	else if (controls.choose_keys)
		questions.Start();
	else if (controls.pause || controls.go_on || controls.leave)
	{
		paused = false;
		leave = controls.leave;
		TakeDriving();			// what has been pressed during the pause does not count
		PauseRace(false);
	}
}

void RaceClock::Update( void )
{
	if (!engine_runs)
		PlayCarSound(SOUND_ENGINE, 48);
	engine_runs = true;
	UpdateRace(TakeDriving(), leave);
	UpdateRaceView();

	const UpdateTimes times = pace.NextUpdate();
	last_update = next_update;
	next_update += times.length;
	silence = last_update + times.silence;
	under_crane = last_update + times.crane;
	crane = (times.crane > 0.0);
	shown = false;
}

bool RaceClock::IsOver( void ) const
{
	return race.over && UpdateIsOver();
}

void RaceClock::StopSounds( void )
{
	if (engine_runs)
		PlayCarSound(SOUND_SILENCE, 0);
	engine_runs = false;
}


/*	======================================================================================= */
/*	Pictures																				*/
/*	======================================================================================= */

float RaceClock::Part( void ) const
{
	return UpdateIsOver() ? 1.0f : static_cast<float>(std::max(0.0, (time - last_update) / (next_update - last_update)));
}

// The Amiga shows an update once it has drawn it.  Between two of them, we already show what changes
void RaceClock::ShowUpdate( void )
{
	shown = true;
	if (!amiga_view)
		return;
	DrawRaceDisplay(canvas, false, 1.0f, false);
	PaintRaceView(canvas);
}

// Returns FALSE when the colours are the usual ones
static bool Fade( AmigaScreen &canvas, double since_start, double since_end )
{
	const AmigaColour black = { 0, 0, 0 };

	canvas.SetColours(canvas.Picture("car"));
	if (since_end >= 0.0)
		canvas.FadeOut(black);
	else if (since_start < RACE_FADE_IN)
		memset(canvas.palette, 0, sizeof(canvas.palette));
	else
		return false;
	const double pictures = ((since_end >= 0.0) ? since_end : since_start) * AMIGA_PICTURES_PER_SECOND;
	for (int step = 0; (step < FADE_STEPS) && (step * FADE_STEP <= pictures); step++)
		canvas.FadeStep();
	return true;
}

// The sprites go on turning over the last update, and are off during the fades
static void PresentAmigaView( AmigaScreen &canvas, bool fading )
{
	static uint8_t last_update[AMIGA_HEIGHT][AMIGA_WIDTH];

	memcpy(last_update, canvas.pixels, sizeof(last_update));
	if (!fading)
		DrawWheelSprites(canvas, 1.0f);
	PresentOverView(canvas);
	memcpy(canvas.pixels, last_update, sizeof(last_update));
}

void RaceClock::Draw( double since_start, double since_end )
{
	const float part = amiga_view ? 1.0f : Part();

	// with the pixels of the Amiga, ShowUpdate has already drawn the last update
	if (!amiga_view || paused)
		DrawRaceDisplay(canvas, paused, part, !amiga_view);
	if (paused)
		DrawPause(canvas, questions.Prompt(), questions.Asking() ? "Esc Cancel" : "P Go on   F1 Keys   Esc Leave");
	const bool fading = Fade(canvas, since_start, since_end);
	if (amiga_view)
	{
		if (paused)
			PaintRaceView(canvas);
		PresentAmigaView(canvas, fading);
	}
	else
	{
		DrawRaceView(part, canvas.palette);
		PresentOverView(canvas);
	}
}
