/**************************************************************************

    Pace.cpp - How long the updates of a race last

    The costs come from 43,000 updates of the original, measured on an emulated
    Amiga 500 which is exact to the clock cycle: 36 races on the eight tracks.
    Each of these races lasts as long here, within 3 %.

 **************************************************************************/

#include <math.h>
#include <algorithm>
#include "Cockpit.h"
#include "Driving.h"
#include "Pace.h"
#include "Race.h"
#include "RaceView.h"

// In pictures of the screen, there are 49.92 per second
#define ALWAYS				(3.35)		// both cars, the sky, the ground, the wheels, the figures
#define PER_SHAPE			(0.044)
#define PER_ROAD_ROW		(0.0048)
#define PER_OTHER_ROW		(0.0108)
#define PER_LINE			(0.026)
#define PER_LINE_PIXEL		(0.0008)
#define PER_DUST_ROW		(0.022)
#define MESSAGE				(0.86)
#define FLAMES_OR_CHAINS	(0.25)

#define SHORTEST_UPDATE		(6.0)		// the original never shows two updates closer than that
#define REST_UNDER_CRANE	(3.4)
#define EVENNESS			(0.3)		// the small jolts of the original would show between two updates

static double CountWork( bool dust )
{
	const DrawingWork view = CountRaceView();
	double time = ALWAYS;

	time += view.shapes * PER_SHAPE + view.road_rows * PER_ROAD_ROW + view.other_rows * PER_OTHER_ROW;
	time += view.lines * PER_LINE + view.line_pixels * PER_LINE_PIXEL;
	if (dust)
		time += CountDustRows() * PER_DUST_ROW;
	if (race.shown_prompt != PROMPT_NONE)
		time += MESSAGE;
	if (car.boosting || car.chains)
		time += FLAMES_OR_CHAINS;
	return time;
}

RacePace::RacePace( bool dust ) : dust(dust), work(0.0), started(0.0), length(0.0), hanging(true)
{
}

// The original counts whole pictures of the screen, even if the first one had already begun
double RacePace::Draw( double time )
{
	const double end = std::max(started + time, SHORTEST_UPDATE), drawing = end - started;
	started = end - floor(end);
	return drawing;
}

UpdateTimes RacePace::NextUpdate( void )
{
	UpdateTimes times = UpdateTimes();
	const double last_work = work;
	const bool was_hanging = hanging;

	work = CountWork(dust);
	hanging = (car.chains != 0);
	if (hanging && !was_hanging)
	{
		// the car where it is, twice under the crane, then a rest
		times.silence = Draw(last_work);
		times.crane = times.silence + Draw(work);
		times.length = times.crane + Draw(work) + REST_UNDER_CRANE;
		started = fmod(started + REST_UNDER_CRANE, 1.0);
	}
	else
	{
		const double drawing = Draw(work);
		length = (length > 0.0) ? length + (drawing - length) * EVENNESS : drawing;
		times.length = length;
	}
	times.length /= AMIGA_PICTURES_PER_SECOND;
	times.silence /= AMIGA_PICTURES_PER_SECOND;
	times.crane /= AMIGA_PICTURES_PER_SECOND;
	return times;
}
