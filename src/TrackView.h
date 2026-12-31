/**************************************************************************

    TrackView.h - What the driver sees: sky, mountains, road and opponent, as
                  flat shapes in the order in which they are painted

 **************************************************************************/

#ifndef _TRACK_VIEW
#define _TRACK_VIEW

#include <bitset>
#include <vector>
#include "AmigaScreen.h"

#define VIEW_UNITS_PER_TURN		(65536.0)	// angles

struct ViewWheel
{
	double x, z;			// on the map
	double height;			// of the car
	double road_height;		// under it
};

enum ViewWheelNumber { VIEW_REAR_LEFT, VIEW_REAR_RIGHT, VIEW_FRONT_LEFT, VIEW_FRONT_RIGHT, VIEW_WHEELS };

struct ViewOpponent
{
	double ahead;			// along the road, 32 for each segment, less than 0 behind us
	bool shown;
	bool shadow;
	bool in_the_air;		// painted after the piece of road under it
	int section;			// place on the track, in segments from the start of the section
	double segment;
	ViewWheel wheels[VIEW_WHEELS];
};

enum { SURFACE = 2, ROAD_KINDS };	// or LEFT, RIGHT: the walls

// A point every eight pixels
#define GRID_STEP		(8)
#define GRID_COLUMNS	(32)
#define GRID_ROWS		(16)
typedef std::bitset<GRID_COLUMNS * GRID_ROWS> GridPoints;

// What an update shows of the road
struct RoadInView
{
	GridPoints covered[ROAD_KINDS];
	int nearest_edges;			// which are drawn: a bit for each
};

struct ViewState
{
	double x, z, height;	// of the eye
	int whole_height;		// the same as the original rounds it, for whole_pixels
	double x_angle, y_angle, z_angle;
	int section;			// place of the player on the track
	double segment;
	int beyond_edge;		// -1: left of the road, 1: right, 0: on it
	double from_centre;		// of the road, without its sign
	bool left_of_centre;
	bool wheel_off_road;
	bool off_map;			// far from any road, once at least since the crane
	bool no_road_near;		// the place on the road is the last one which was known
	bool hanging;			// from the crane
	RoadInView road;		// see FindRoadInView
	bool between;			// two updates
	RoadInView before, after;
	bool super_league;
	double bridge_slope;	// see BridgeSlope
	ViewOpponent opponent;
};

// Where things are on the 256x128 picture: x to the right, y downwards
struct ViewPoint
{
	double x, y;
};

enum ViewShapeKind
{
	VIEW_LINE,				// between two points, one pixel wide
	VIEW_SHAPE,				// its corners turn clockwise
	VIEW_STRIPE				// a whole part of the road, which may be hidden by itself
};

struct ViewShape
{
	ViewShapeKind kind;
	int colour;
	std::vector<ViewPoint> points;
};

// When the edges of the nearest parts of the road are out of the picture, it is not easy to know whether
// the picture is inside or beside.  The original decides at each update, with rules which make parts appear
// and disappear; between two updates we do as before or after, otherwise the road would sometimes flash
RoadInView FindRoadInView( const ViewState &state );

// whole_pixels: rounds the positions like the original, to compare pictures
void BuildTrackView( const ViewState &state, std::vector<ViewShape> &shapes, bool whole_pixels );

// Paints the shapes in the window of the picture, pixel by pixel
void PaintTrackView( const std::vector<ViewShape> &shapes, AmigaScreen &canvas );

// How much there is to draw, besides the sky and the ground.  See Pace.h
struct DrawingWork
{
	int shapes;
	int road_rows, other_rows;	// rows of pixels: the road and its walls; the mountains and the other car
	int lines, line_pixels;
};
DrawingWork CountTrackView( const std::vector<ViewShape> &shapes );

#endif	/* _TRACK_VIEW */
