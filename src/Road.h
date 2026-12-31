/**************************************************************************

    Road.h - The eight tracks, as the original stores them

    A track is a loop of sections, one per square of a map of 16 x 16.  Each
    section has a shape (straight, diagonal, curve), one of four directions and
    a list of heights for each side of the road.

 **************************************************************************/

#ifndef _ROAD
#define _ROAD

#include <stdint.h>

#define ROADS				(8)
#define DRAW_BRIDGE_ROAD	(5)
#define SKI_JUMP_ROAD		(4)
#define ROLLER_COASTER_ROAD	(7)

#define MAX_SECTIONS		(100)
#define NO_SECTION			(0xff)
#define ROAD_WIDTH_UNITS	(0x180)		// 0x800 per square
#define SQUARE_UNITS		(0x800)
#define MAP_SQUARES			(16)
#define MAP_CENTRE			(8)			// square around which the places are calculated
#define SEGMENT_UNITS		(0x100)		// along the road
#define FULL_POWER			(0x80)		// the opponent reaches the speed as fast as possible

struct Road
{
	int number;
	bool super_league;

	int sections;
	int start_section, near_start_line, half_lap_section, finish_section;
	int length;							// 8 per segment
	int damage_limit;					// updates in a row which can damage the car
	int boost;
	int top_speed, curve_speed;			// of the opponent, drawn at random for each race

	uint8_t square[MAX_SECTIONS];		// z and x on the map
	uint8_t shape[MAX_SECTIONS];		// direction, 0x10: followed backwards, shape
	uint8_t left_heights[MAX_SECTIONS], right_heights[MAX_SECTIONS];
	int16_t left_shift[MAX_SECTIONS], right_shift[MAX_SECTIONS];
	uint16_t distance[MAX_SECTIONS];	// from the first section, 8 per segment
	uint8_t speed[MAX_SECTIONS];		// asked to the opponent
	int forbidden_count;
	uint8_t forbidden[MAX_SECTIONS];	// the crane never puts the car on them
	uint8_t map[256];					// section of each square
};
extern Road road;

// All that is known of one section
struct Section
{
	int number;
	int shape;
	int angle;							// 0, 0x4000, 0x8000 or 0xc000
	bool backwards;						// the shape is followed from its end
	bool curve, diagonal, to_left;
	int bend;							// power of two for the lengths of the curves
	int ends;							// number of points along both sides
	int segments;
	int width_scale, length_scale;		// out of 256
	int steering;
	bool light_line_first;				// the lines along the road start with a light one
	bool words;							// how the heights are stored
	const uint8_t *left, *right;		// heights
	int left_shift, right_shift;
	const uint8_t *data;				// of the shape
};

bool LoadRoads( const char *file );
// same_speeds: the road of another race, whose opponent drives again as fast
bool OpenRoad( int number, bool super_league, const Road *same_speeds = 0 );

Section SectionOf( int number );
int NextSection( int number );
int PreviousSection( int number );
bool RoadIsFlat( int number );			// neither a curve nor a jump
bool CranePutsCarOn( int number );

// Points are counted from the start of the section, left then right
int RoadHeight( const Section &section, int point );	// 1 for 256 units of the car's height
int RoadHeightInFull( const Section &section, int point );

// The road is seen from the square of the car, turned to the nearest right angle
struct RoadViewer
{
	int square_x, square_z;
	int angle;
	int x, z;							// in the square, negative
};

struct RoadPlace
{
	int x, z;							// of the section's square
	int turn;							// of the section
};
RoadPlace PlaceOf( const Section &section, const RoadViewer &viewer );
void RoadPoint( const Section &section, const RoadPlace &place, int offset, int *x, int *z );
void ViewerInSection( const RoadPlace &place, int *x, int *z );
int ShapeWord( const Section &section, int offset );
int FirstPoint( const Section &section );				// offset of the points for RoadPoint

// The same points on the whole map: end 0 to segments, side 0 (left) or 1
void PointOnMap( const Section &section, int end, int side, int *x, int *z );
bool EndOfStripe( const Section &section, int end );	// the colour of the road changes there

// Height at x and z (0 to 255) between four points, 256 times finer
int SurfaceHeight( const int heights[4], int x, int z );

// The bridge of the Draw Bridge goes up and down.  Reset: at the start of a race
int BridgeSlope( void );
double RoadHeightWithBridge( const Section &section, int point, double slope );
void SetDrawBridge( void );
void MoveDrawBridge( int players_section, int opponents_section, bool skipped );

#endif	/* _ROAD */
