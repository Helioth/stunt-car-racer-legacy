/**************************************************************************

    RaceView.cpp - The view of the driver during a race

 **************************************************************************/

#include <math.h>
#include <algorithm>
#include <vector>
#include "Cockpit.h"
#include "Display.h"
#include "Driving.h"
#include "Opponent.h"
#include "RaceView.h"
#include "Road.h"

#define LONGEST_MOVE	(1.5 * SQUARE_UNITS)	// more than this: the crane has moved the car

#define EYE_HEIGHT		(0x780)
#define EYE_HEIGHT_LOW	(0x280)					// when the road presses the wheels very much
#define PRESSED_HARD	(0x500)

#define NEAREST_CAR		(10)
#define FARTHEST_CAR	(3200)
#define SHADOW_LEFT		(28)
#define SHADOW_RIGHT	(228)

static ViewState last_view, new_view;
static bool still = true;

static void LookFromTheSeat( ViewState *view )
{
	const int pressed = car.pressed_average;
	const int eye = ((pressed < PRESSED_HARD) ? EYE_HEIGHT + pressed : EYE_HEIGHT_LOW + pressed * 2) - ((car.x_angle < 0) ? car.x_angle >> 1 : 0);

	view->x = car.x / 4096.0;
	view->z = car.z / 4096.0;
	view->height = car.y / 2048.0 + eye / 16.0;
	view->whole_height = (car.y >> 11) + (eye >> 4);
	view->x_angle = car.x_angle;
	view->y_angle = car.y_angle;
	view->z_angle = car.z_angle_in_view;
	view->section = car.section;
	view->segment = car.in_section / 256.0;
	view->beyond_edge = (abs(car.from_centre) < ROAD_WIDTH_UNITS / 2) ? 0 : (car.from_centre < 0) ? -1 : 1;
	view->from_centre = abs(car.from_centre);
	view->left_of_centre = (car.from_centre < 0);
	view->wheel_off_road = (car.off_road_wheels != 0);
	view->off_map = car.far_from_track;
	view->no_road_near = car.no_road_near;
	view->hanging = (car.chains != 0);
	view->super_league = road.super_league;
	view->bridge_slope = BridgeSlope();
}

static bool InFront( double ahead )
{
	return (ahead >= NEAREST_CAR) && (ahead < FARTHEST_CAR);
}

static void LookAtOpponent( ViewOpponent *view )
{
	if (!opponent.racing)
		return;

	OpponentPlace places[VIEW_WHEELS];
	const int16_t *height = opponent.height;
	const int lean = (height[OPP_REAR_RIGHT] - height[OPP_REAR_LEFT]) >> 1;
	const int heights[VIEW_WHEELS] = { height[OPP_REAR_LEFT], height[OPP_REAR_RIGHT], height[OPP_FRONT] - lean, height[OPP_FRONT] + lean };

	PlaceOpponentsWheels(car.y_angle, places);
	view->section = opponent.section;
	view->segment = opponent.in_section / 256.0;
	view->ahead = opponent.behind ? -opponent.distance : opponent.distance;
	view->shown = InFront(view->ahead);
	view->shadow = !opponent.on_steep_road && (opponent.road_x >= SHADOW_LEFT) && (opponent.road_x <= SHADOW_RIGHT);
	view->in_the_air = opponent.in_the_air;
	for (int i = 0; i < VIEW_WHEELS; i++)
	{
		ViewWheel &wheel = view->wheels[i];
		wheel.x = places[i].x;
		wheel.z = places[i].z;
		wheel.height = heights[i];
		wheel.road_height = places[i].road_height;
	}
}

void ResetRaceView( void )
{
	still = true;
}

void UpdateRaceView( void )
{
	last_view = new_view;
	new_view = ViewState();
	LookFromTheSeat(&new_view);
	LookAtOpponent(&new_view.opponent);
	new_view.road = FindRoadInView(new_view);
	// the Amiga does not show how the crane takes the car: one picture on the ground, the next one under it
	const bool taken = new_view.hanging && !last_view.hanging;
	if (still || taken || (fabs(new_view.x - last_view.x) + fabs(new_view.z - last_view.z) > LONGEST_MOVE))
		last_view = new_view;
	still = false;
}

void GetRaceView( float tick_part, ViewState *state )
{
	MixViews(last_view, new_view, tick_part, state);
}

void DrawRaceView( float tick_part, const AmigaColour palette[] )
{
	static std::vector<ViewShape> shapes;
	ViewState state;

	GetRaceView(tick_part, &state);
	BuildTrackView(state, shapes, false);
	PresentTrackView(shapes, palette);
}

void PaintRaceView( AmigaScreen &canvas )
{
	static std::vector<ViewShape> shapes;
	static AmigaScreen view;

	BuildTrackView(new_view, shapes, true);
	PaintTrackView(shapes, view);
	for (int y = VIEW_Y; y < VIEW_Y + VIEW_HEIGHT; y++)
		for (int x = VIEW_X; x < VIEW_X + VIEW_WIDTH; x++)
			if (canvas.pixels[y][x] == AMIGA_TRANSPARENT)
				canvas.pixels[y][x] = view.pixels[y][x];
}

DrawingWork CountRaceView( void )
{
	static std::vector<ViewShape> shapes;

	BuildTrackView(new_view, shapes, true);
	return CountTrackView(shapes);
}


/*	======================================================================================= */
/*	In between two states																	*/
/*	======================================================================================= */

static double Mixed( double from, double to, double part )
{
	return from + (to - from) * part;
}

// The short way round
static double MixedAngle( double from, double to, double part )
{
	const double turn = to - from;
	return from + (turn - VIEW_UNITS_PER_TURN * floor(turn / VIEW_UNITS_PER_TURN + 0.5)) * part;
}

#define SEGMENT_LENGTH	(32.0)		// in road.distance

// The same place on the track, from its first section, in segments
static double AlongTrack( int section, double segment )
{
	return road.distance[section] / SEGMENT_LENGTH + segment;
}

static void MixPlaces( int from_section, double from_segment, double part, int *section, double *segment )
{
	const double length = road.length / SEGMENT_LENGTH, from = AlongTrack(from_section, from_segment);
	double move = AlongTrack(*section, *segment) - from;
	move -= length * floor(move / length + 0.5);
	double place = from + move * part;
	place -= length * floor(place / length);

	int i = road.sections - 1;
	while ((i > 0) && (place < AlongTrack(i, 0.0)))
		i--;
	*section = i;
	*segment = std::min(place - AlongTrack(i, 0.0), SectionOf(i).segments - 1 / 256.0);
}

void MixViews( const ViewState &from, const ViewState &to, double part, ViewState *state )
{
	ViewState &s = *state;

	// what is either true or false changes half way
	s = to;
	if (part < 0.5)
	{
		s.beyond_edge = from.beyond_edge;
		s.left_of_centre = from.left_of_centre;
		s.wheel_off_road = from.wheel_off_road;
		s.off_map = from.off_map;
		s.no_road_near = from.no_road_near;
		s.hanging = from.hanging;
		s.opponent.shadow = from.opponent.shadow;
		s.opponent.in_the_air = from.opponent.in_the_air;
	}

	s.between = true;
	s.before = from.road;
	s.after = to.road;

	// a car which passes us is not shown before it is in front
	s.opponent.ahead = Mixed(from.opponent.ahead, to.opponent.ahead, part);
	s.opponent.shown = (from.opponent.shown || to.opponent.shown) && InFront(s.opponent.ahead);

	s.from_centre = Mixed(from.from_centre, to.from_centre, part);
	s.bridge_slope = Mixed(from.bridge_slope, to.bridge_slope, part);
	s.x = Mixed(from.x, to.x, part);
	s.z = Mixed(from.z, to.z, part);
	s.height = Mixed(from.height, to.height, part);
	s.x_angle = MixedAngle(from.x_angle, to.x_angle, part);
	s.y_angle = MixedAngle(from.y_angle, to.y_angle, part);
	s.z_angle = MixedAngle(from.z_angle, to.z_angle, part);
	MixPlaces(from.section, from.segment, part, &s.section, &s.segment);
	MixPlaces(from.opponent.section, from.opponent.segment, part, &s.opponent.section, &s.opponent.segment);
	for (int i = 0; i < VIEW_WHEELS; i++)
	{
		const ViewWheel &a = from.opponent.wheels[i], &b = to.opponent.wheels[i];
		ViewWheel &wheel = s.opponent.wheels[i];
		wheel.x = Mixed(a.x, b.x, part);
		wheel.z = Mixed(a.z, b.z, part);
		wheel.height = Mixed(a.height, b.height, part);
		wheel.road_height = Mixed(a.road_height, b.road_height, part);
	}
}
