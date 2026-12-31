/**************************************************************************

    TrackView.cpp - What the driver sees: sky, mountains and opponent

    Same shapes, same colours and same order as the original: the farthest first,
    each one painted over the previous ones.  The road is in RoadView.cpp.

 **************************************************************************/

#include <math.h>
#include <algorithm>
#include "Cockpit.h"
#include "Perspective.h"

#define HORIZON_HALF_WIDTH	(0x500)

struct Mountain
{
	int place, shape;
};


/*	======================================================================================= */
/*	Sky and mountains																		*/
/*	======================================================================================= */

static void AddSky( const Projection &view, Shapes &shapes )
{
	const double y = view.Horizon() - 8;
	const ViewPoint corner = { 0, 0 };

	AddQuad(shapes, GROUND, corner, Moved(corner, VIEW_WIDTH, 0), Moved(corner, VIEW_WIDTH, VIEW_HEIGHT), Moved(corner, 0, VIEW_HEIGHT));
	AddQuad(shapes, SKY, view.Turn(-HORIZON_HALF_WIDTH, y - 4 * HORIZON_HALF_WIDTH), view.Turn(HORIZON_HALF_WIDTH, y - 4 * HORIZON_HALF_WIDTH),
			view.Turn(HORIZON_HALF_WIDTH, y), view.Turn(-HORIZON_HALF_WIDTH, y));
}

#define MOUNTAIN_COLOUR		(5)
#define MOUNTAINS_ON_LEFT	(28)			// how far from the middle of the view they are drawn,
#define MOUNTAINS_ON_RIGHT	(16)			// in 256ths of a turn
#define WHEN_LEANING		(2)				// the original leaves out some of them

// Width, then the two summits
static const int mountain_shapes[14][5] =
{
	{ 0x180,0x4b,0x1c,0x104,0x10 }, { 0x100,0x7d,0x12,0xc0,0x1e }, { 0x180,0x64,0x14,0x136,0x25 }, { 0x100,0x46,0x18,0xd8,0x24 },
	{ 0x180,0xc8,0x27,0xf0,0x1f },  { 0x100,0x32,0x0c,0xa8,0x1a }, { 0x172,0x70,0x19,0xe6,0x14 },  { 0xfa,0x64,0x0c,0xbb,0x12 },
	{ 0x180,0xc6,0x1c,0x13b,0x18 }, { 0x100,0x23,0x28,0x6e,0x37 }, { 0x159,0x5c,0x2a,0xf0,0x1e },  { 0xfa,0x2d,0x0f,0x80,0x0b },
	{ 0x17c,0x88,0x2b,0xd2,0x23 },  { 0x100,0x4b,0x29,0x9b,0x37 }
};

static const Mountain mountains[32] =
{
	{ 0x05,0 }, { 0x0f,13 }, { 0x15,10 }, { 0x1f,11 }, { 0x25,12 }, { 0x2f,5 }, { 0x35,2 }, { 0x3f,3 },
	{ 0x45,0 }, { 0x4f,1 },  { 0x55,4 },  { 0x5f,5 },  { 0x65,2 },  { 0x6f,1 }, { 0x75,0 }, { 0x7f,5 },
	{ 0x85,2 }, { 0x8f,3 },  { 0x95,4 },  { 0x9f,5 },  { 0xa5,0 },  { 0xaf,9 }, { 0xb5,6 }, { 0xbf,7 },
	{ 0xc5,8 }, { 0xcf,5 },  { 0xd5,0 },  { 0xdf,3 },  { 0xe5,4 },  { 0xef,1 }, { 0xf5,2 }, { 0xff,5 }
};

static void AddMountains( const Projection &view, Shapes &shapes )
{
	const double y = view.Horizon();

	for (int i = 31; i >= 0; i--)
	{
		const double turn = Wrapped(mountains[i].place * 256 - view.Heading());
		const double away = view.WholePixels() ? ceil(turn / 256) : turn / 256;
		const int more = view.WholePixels() ? 0 : WHEN_LEANING;
		if ((away < -MOUNTAINS_ON_LEFT - more) || (away >= MOUNTAINS_ON_RIGHT + more))
			continue;
		const double x = view.Whole(turn / 8);
		const int *shape = mountain_shapes[mountains[i].shape];
		AddQuad(shapes, MOUNTAIN_COLOUR, view.Turn(x, y), view.Turn(x + shape[1], y - shape[2]),
				view.Turn(x + shape[3], y - shape[4]), view.Turn(x + shape[0], y));
	}
}


/*	======================================================================================= */
/*	Opponent's car: made from the places of its wheels on the screen						*/
/*	======================================================================================= */

#define WHEEL_RADIUS		(80)

struct CarEnd				// back or front of the car, seen from behind
{
	ViewPoint middle;		// between the wheels
	double across_x, across_y;		// from the middle to the right wheel
	double up_x, up_y;				// height of the body
};

static double Limited( double value )
{
	return std::max(-255.0, std::min(value, 255.0));
}

static CarEnd MakeEnd( const Projection &view, const ViewPoint &left, const ViewPoint &right )
{
	CarEnd end;
	const double x = view.Whole((right.x - left.x) / 2), y = view.Whole((right.y - left.y) / 2);

	end.middle = Moved(left, x, y);
	end.across_x = Limited(x);
	end.across_y = Limited(y);
	end.up_x = view.Whole(end.across_y / 2);
	end.up_y = view.Whole(-end.across_x / 2);
	return end;
}

// Part of a length, rounded towards zero
static double Part( const Projection &view, double length, int shift )
{
	const double part = view.Whole(fabs(length) / (1 << shift));
	return (length < 0) ? -part : part;
}

// The four corners of a body panel or of a wheel: bottom left, top left, top right, bottom right
static void AddCarQuad( Shapes &shapes, int colour, const ViewPoint corners[4] )
{
	AddQuad(shapes, colour, corners[0], corners[1], corners[2], corners[3]);
}

static void AddWheels( const Projection &view, const CarEnd &end, Shapes &shapes )
{
	const double width_x = Part(view, end.across_x, 1), width_y = Part(view, end.across_y, 1);

	for (int right = 0; right < 2; right++)
	{
		const double x = right ? end.across_x - width_x : -end.across_x;
		const double y = right ? end.across_y - width_y : -end.across_y;
		const ViewPoint corners[4] =
		{
			Moved(end.middle, x - end.up_x, y - end.up_y + 1), Moved(end.middle, x, y),
			Moved(end.middle, x + width_x + 1, y + width_y), Moved(end.middle, x + width_x - end.up_x + 1, y + width_y - end.up_y + 1)
		};
		AddCarQuad(shapes, 0, corners);
	}
}

void AddOpponent( const ViewState &state, const Projection &view, Shapes &shapes )
{
	const ViewWheel *wheels = state.opponent.wheels;
	ViewPoint places[VIEW_WHEELS], ground[VIEW_WHEELS];

	for (int i = 0; i < VIEW_WHEELS; i++)
	{
		places[i] = view.Point(wheels[i].x, wheels[i].z, wheels[i].height + WHEEL_RADIUS);
		ground[i] = view.Point(wheels[i].x, wheels[i].z, std::min(wheels[i].height, wheels[i].road_height) + WHEEL_RADIUS);
	}
	const CarEnd rear = MakeEnd(view, places[VIEW_REAR_LEFT], places[VIEW_REAR_RIGHT]);
	const CarEnd front = MakeEnd(view, places[VIEW_FRONT_LEFT], places[VIEW_FRONT_RIGHT]);

	if (state.opponent.shadow)
	{
		for (int i = 0; i < VIEW_WHEELS; i++)
		{
			const bool at_rear = (i < VIEW_FRONT_LEFT);
			const CarEnd &end = at_rear ? rear : front;
			ground[i] = Moved(ground[i], -end.up_x, (at_rear ? 1 : 0) - end.up_y);
		}
		AddQuad(shapes, SHADOW, ground[VIEW_REAR_LEFT], ground[VIEW_FRONT_LEFT], ground[VIEW_FRONT_RIGHT], ground[VIEW_REAR_RIGHT]);
	}
	AddWheels(view, front, shapes);

	// the body: narrower at the top of the back, open under the front
	const double rear_x = Part(view, rear.across_x, 1), rear_y = Part(view, rear.across_y, 1);
	const double low_x = Part(view, rear.up_x, 1), low_y = Part(view, rear.up_y, 1);
	const double roof_x = Part(view, rear.across_x, 2) + Part(view, rear.across_x, 3), roof_y = Part(view, rear.across_y, 2) + Part(view, rear.across_y, 3);
	const ViewPoint back[4] =
	{
		Moved(rear.middle, -rear_x - low_x, -rear_y - low_y + 1), Moved(rear.middle, rear.up_x - roof_x, rear.up_y - roof_y),
		Moved(rear.middle, rear.up_x + roof_x + 1, rear.up_y + roof_y), Moved(rear.middle, rear_x - low_x + 1, rear_y - low_y + 1)
	};
	const double front_x = Part(view, front.across_x, 1), front_y = Part(view, front.across_y, 1);
	const double nose_x = Part(view, front.up_x, 1), nose_y = Part(view, front.up_y, 1);
	const ViewPoint nose[4] =
	{
		Moved(front.middle, -front_x - nose_x, -front_y - nose_y + 1), Moved(front.middle, -front_x, -front_y),
		Moved(front.middle, front_x + 1, front_y), Moved(front.middle, front_x - nose_x + 1, front_y - nose_y + 1)
	};
	AddQuad(shapes, 12, nose[0], nose[1], back[1], back[0]);		// left
	AddQuad(shapes, 12, back[3], back[2], nose[2], nose[3]);		// right
	AddCarQuad(shapes, 10, back);
	AddQuad(shapes, 15, back[1], nose[1], nose[2], back[2]);		// top
	AddQuad(shapes, 9, back[0], back[3], nose[3], nose[0]);			// underneath
	AddWheels(view, rear, shapes);
}


/*	======================================================================================= */
/*	The whole view																			*/
/*	======================================================================================= */

void BuildTrackView( const ViewState &state, std::vector<ViewShape> &shapes, bool whole_pixels )
{
	const Projection view(state, whole_pixels);

	shapes.clear();
	AddSky(view, shapes);
	AddMountains(view, shapes);
	AddRoad(state, view, shapes);
}
