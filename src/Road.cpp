/**************************************************************************

    Road.cpp - The eight tracks, as the original stores them

    data/roads.bin is a copy of the tables of the game: the shapes of the
    sections, the lists of heights and the packed description of each track.

 **************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "AmigaMath.h"
#include "Files.h"
#include "Road.h"

// Tables of roads.bin
#define SHAPES				(0x000)		// places of the other data
#define HEIGHT_LISTS		(0x020)
#define PACKED_ROADS		(0x120)
#define CRANE_SHAPES		(0x140)		// 0x80: not on this shape
#define ROADS_BIN_BYTES		(0xeaa)
#define PLACE_BASE			(0xb100)

// Shape of a section
#define SHAPE_NUMBER		(0x0f)
#define SHAPE_BACKWARDS		(0x10)
#define SAME_HEIGHTS		(0x20)		// on both sides
#define SHAPE_ANGLE			(0xc0)
#define REPEAT				(0x0f)		// instead of a shape
#define FIRST_FLAT_SHAPE	(12)		// shape 0 with well-known heights

#define BRIDGE_HEIGHTS		(95)		// four lists in a row which change as the bridge moves
#define BRIDGE_WORDS		(36)
#define BRIDGE_STRIPE		(16)
#define BRIDGE_FIRST		(51)		// sections of the bridge
#define BRIDGE_END			(56)
#define BRIDGE_CYCLE		(32)		// updates

Road road;
static struct
{
	int slope;
	int seen_slope;				// one update earlier: the picture is drawn before the bridge moves
	int count;							// updates
	bool held;							// a car is on it
} bridge;
static uint8_t data[ROADS_BIN_BYTES + 256];		// some room for a damaged file

static const uint8_t *DataAt( int table, int index )
{
	const uint8_t *place = &data[table + index * 2];
	const int offset = (place[1] << 8 | place[0]) - PLACE_BASE;
	return &data[(offset >= 0) && (offset < ROADS_BIN_BYTES) ? offset : 0];
}

bool LoadRoads( const char *file )
{
	FILE *f = OpenToRead(file);
	if (!f)
		return false;
	const size_t bytes = fread(data, 1, ROADS_BIN_BYTES, f);
	fclose(f);
	return (bytes == ROADS_BIN_BYTES);
}


/*	======================================================================================= */
/*	Sections																				*/
/*	======================================================================================= */

Section SectionOf( int number )
{
	Section s;
	const int shape = road.shape[number];

	s.number = number;
	s.shape = shape & SHAPE_NUMBER;
	s.angle = (shape & SHAPE_ANGLE) << 8;
	s.backwards = (shape & SHAPE_BACKWARDS) != 0;
	s.data = DataAt(SHAPES, s.shape);

	const uint8_t *more = s.data + s.data[0];
	s.curve = (s.data[1] & 0x80) != 0;
	s.diagonal = !s.curve && (s.data[1] & 0x40);
	s.bend = s.data[1] & 3;
	s.ends = more[0];
	s.segments = more[0] / 2 - 1;
	s.to_left = (more[1] & 1) != 0;
	s.width_scale = more[2];
	s.length_scale = more[3];
	s.steering = more[6];

	s.words = (road.left_heights[number] & 0x80) != 0;
	s.light_line_first = (road.right_heights[number] & 0x80) != 0;
	s.left = DataAt(HEIGHT_LISTS, road.left_heights[number] & 0x7f);
	s.right = DataAt(HEIGHT_LISTS, road.right_heights[number] & 0x7f);
	s.left_shift = road.left_shift[number];
	s.right_shift = road.right_shift[number];
	return s;
}

int NextSection( int number )
{
	return (number + 1 < road.sections) ? number + 1 : 0;
}

int PreviousSection( int number )
{
	return (number > 0) ? number - 1 : road.sections - 1;
}

bool RoadIsFlat( int number )
{
	return !(data[CRANE_SHAPES + (road.shape[number] & SHAPE_NUMBER)] & 0x80);
}

bool CranePutsCarOn( int number )
{
	return RoadIsFlat(number) && !memchr(road.forbidden, number, road.forbidden_count);
}

static int StoredHeight( const uint8_t *list, bool words, int end )
{
	if (words)
		return (list[end * 2] & 0x7f) << 8 | list[end * 2 + 1];
	return (list[end] & 0x0f) << 8 | ((list[end] << 1) & 0xe0);
}

int RoadHeightInFull( const Section &section, int point )
{
	const bool right = point & 1;
	return Word(StoredHeight(right ? section.right : section.left, section.words, point >> 1) +
				(right ? section.right_shift : section.left_shift));
}

int RoadHeight( const Section &section, int point )
{
	return RoadHeightInFull(section, point) >> 5;
}

int SurfaceHeight( const int heights[4], int x, int z )
{
	const int near_side = (heights[1] - heights[0]) * x + heights[0] * 256;
	const int far_side = (heights[3] - heights[2]) * x + heights[2] * 256;
	const int slope = far_side - near_side;
	int rise;

	if (abs(slope) < 0x8000)
		rise = (slope < 0) ? -((-slope * z) & ~0xff) : slope * z;
	else
	{
		const int eighth = Word(slope >> 3);
		rise = ((eighth < 0) ? -((-eighth * z) & ~0xff) : eighth * z) * 8;
	}
	return (rise >> 8) + near_side;
}


/*	======================================================================================= */
/*	Seen from the car																		*/
/*	======================================================================================= */

RoadPlace PlaceOf( const Section &section, const RoadViewer &viewer )
{
	const int x = (road.square[section.number] & 0x0f) - viewer.square_x;
	const int z = (road.square[section.number] >> 4) - viewer.square_z;
	RoadPlace place;
	int right, ahead;

	switch (viewer.angle)
	{
	case 0:				right = x;	ahead = z;	break;
	case RIGHT_ANGLE:	right = -z;	ahead = x;	break;
	case HALF_TURN:		right = -x;	ahead = -z;	break;
	default:			right = z;	ahead = -x;	break;
	}
	place.x = Word(right * SQUARE_UNITS + viewer.x);
	place.z = Word(ahead * SQUARE_UNITS + viewer.z);
	place.turn = (viewer.angle - section.angle) & 0xc000;
	return place;
}

int ShapeWord( const Section &section, int offset )
{
	return Word(section.data[offset + 1] << 8 | section.data[offset]);
}

int FirstPoint( const Section &section )
{
	return section.data[0] + 7;
}

void RoadPoint( const Section &section, const RoadPlace &place, int offset, int *x, int *z )
{
	const int right = ShapeWord(section, offset), ahead = ShapeWord(section, offset + 2);

	switch (place.turn)
	{
	case 0:
		*x = Word(place.x + right);
		*z = Word(place.z + ahead);
		break;
	case RIGHT_ANGLE:
		*x = Word(place.x + SQUARE_UNITS - ahead);
		*z = Word(place.z + right);
		break;
	case HALF_TURN:
		*x = Word(place.x + SQUARE_UNITS - right);
		*z = Word(place.z + SQUARE_UNITS - ahead);
		break;
	default:
		*x = Word(place.x + ahead);
		*z = Word(place.z + SQUARE_UNITS - right);
		break;
	}
}

void PointOnMap( const Section &section, int end, int side, int *x, int *z )
{
	static const RoadViewer map = { MAP_CENTRE, MAP_CENTRE, 0, 0, 0 };
	const int point = section.backwards ? section.ends - 1 - end * 2 - side : end * 2 + side;

	RoadPoint(section, PlaceOf(section, map), FirstPoint(section) + point * 4, x, z);
	*x += MAP_CENTRE * SQUARE_UNITS;
	*z += MAP_CENTRE * SQUARE_UNITS;
}

bool EndOfStripe( const Section &section, int end )
{
	return (section.left[section.words ? end * 2 : end] & 0x80) != 0;
}

void ViewerInSection( const RoadPlace &place, int *x, int *z )
{
	switch (place.turn)
	{
	case 0:
		*x = Word(-place.x);
		*z = Word(-place.z);
		break;
	case RIGHT_ANGLE:
		*x = Word(-place.z);
		*z = Word(SQUARE_UNITS + place.x);
		break;
	case HALF_TURN:
		*x = Word(SQUARE_UNITS + place.x);
		*z = Word(SQUARE_UNITS + place.z);
		break;
	default:
		*x = Word(SQUARE_UNITS + place.z);
		*z = Word(-place.x);
		break;
	}
}


/*	======================================================================================= */
/*	Unpacking a track																		*/
/*	======================================================================================= */

// Limits of the speeds of the opponent: random bits, then what is added to them
static const uint8_t speed_limits[2][4][ROADS] =
{
	{
		{ 0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07 },
		{ 0x41,0x3a,0x3e,0x41,0x48,0x51,0x48,0x4f },
		{ 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 },		// in the curves
		{ 0x48,0x41,0x45,0x48,0x4f,0x58,0x4f,0x56 }
	},
	{
		{ 0x07,0x03,0x03,0x03,0x03,0x03,0x07,0x03 },
		{ 0x66,0x57,0x57,0x59,0x59,0x69,0x62,0x64 },
		{ 0x07,0x03,0x03,0x03,0x03,0x01,0x03,0x03 },
		{ 0x61,0x55,0x53,0x56,0x58,0x5b,0x5a,0x62 }
	}
};

static int SquareAfter( int square, int shape )
{
	switch (shape & SHAPE_ANGLE)
	{
	case 0x00:	return (square + 0x10) & 0xff;
	case 0x40:	return (square + 0x01) & 0xff;
	case 0x80:	return (square - 0x10) & 0xff;
	default:	return (square - 0x01) & 0xff;
	}
}

// The road is followed backwards: the opponent slows down before the places which
// need a given speed
static void AskSpeeds( int zones, const uint8_t *zone )
{
	int speed = 0x7c, full_power = 0;

	for (int i = road.sections - 1; i >= 0; i--)
	{
		int z = zones - 1;
		while ((z >= 0) && (zone[z * 2] != i))
			z--;
		if (z >= 0)
		{
			road.speed[i] = zone[z * 2 + 1];
			if (road.speed[i] & FULL_POWER)
				full_power = 3;
			speed = road.speed[i] & ~FULL_POWER;
			continue;
		}

		int here;
		if (RoadIsFlat(i))
		{
			if (speed + 10 < 0x80)
				speed += 10;
			here = speed;
		}
		else
		{
			here = road.curve_speed;
			speed = road.curve_speed - 10;
		}
		if (full_power)
		{
			full_power--;
			here |= FULL_POWER;
		}
		road.speed[i] = static_cast<uint8_t>(here);
	}
}

bool OpenRoad( int number, bool super_league, const Road *same_speeds )
{
	static const uint8_t flat_heights[FIRST_FLAT_SHAPE / 2] = { 3, 4, 4, 3 };

	if ((number < 0) || (number >= ROADS))
		return false;
	const uint8_t *packed = DataAt(PACKED_ROADS, number);
	const uint8_t *end = &data[ROADS_BIN_BYTES];

	road = Road();
	road.number = number;
	road.super_league = super_league;
	road.sections = *packed++;
	if ((road.sections == 0) || (road.sections > MAX_SECTIONS))
		return false;
	road.start_section = *packed++;
	road.near_start_line = *packed++;
	road.half_lap_section = *packed++;
	road.finish_section = NextSection(road.near_start_line);

	int left_height = Word(packed[1] << 8 | packed[0]), right_height = left_height;
	packed += 2;
	int repeats = 0, shape = 0, square = 0, line = 0, segments = 0;
	for (int i = 0; i < road.sections; i++)
	{
		if (packed >= end)
			return false;

		// Direction, shape and square
		bool same = (repeats > 0);
		while (!same && (packed < end))
		{
			if ((*packed & SHAPE_NUMBER) != REPEAT)
			{
				shape = *packed++;
				square = *packed++;
				break;
			}
			repeats = *packed++ >> 4;
			same = (repeats > 0);
		}
		if (same)
		{
			repeats--;
			square = SquareAfter(square, (shape & SHAPE_BACKWARDS) ? shape ^ SHAPE_ANGLE : shape);
		}
		road.shape[i] = static_cast<uint8_t>(shape);
		road.square[i] = static_cast<uint8_t>(square);

		// Heights
		const int kind = shape & SHAPE_NUMBER;
		if (kind >= FIRST_FLAT_SHAPE)
		{
			road.shape[i] &= ~SHAPE_NUMBER;
			road.left_heights[i] = flat_heights[(kind - FIRST_FLAT_SHAPE) & 3];
			road.right_heights[i] = flat_heights[(kind - FIRST_FLAT_SHAPE + 2) & 3];
		}
		else
		{
			road.left_heights[i] = *packed++;
			road.right_heights[i] = (shape & SAME_HEIGHTS) ? road.left_heights[i] : *packed++;
		}
		road.right_heights[i] = static_cast<uint8_t>((road.right_heights[i] & 0x7f) | (line ? 0x80 : 0));

		// Each section starts at the height where the last one ends
		const Section s = SectionOf(i);
		road.left_shift[i] = static_cast<int16_t>(left_height - StoredHeight(s.left, s.words, 0));
		road.right_shift[i] = static_cast<int16_t>(right_height - StoredHeight(s.right, s.words, 0));
		left_height = Word(road.left_shift[i] + StoredHeight(s.left, s.words, s.segments));
		right_height = Word(road.right_shift[i] + StoredHeight(s.right, s.words, s.segments));
		road.distance[i] = static_cast<uint16_t>(segments << 5);
		segments += s.segments;
		line = (line + s.ends - 2) & 2;
	}
	road.length = segments << 5;

	road.damage_limit = packed[super_league ? 1 : 0];
	road.boost = packed[super_league ? 3 : 2];
	const int zones = packed[4];
	road.forbidden_count = packed[5];
	packed += 6;
	const uint8_t *zone = packed;
	packed += zones * 2;
	if (packed + road.forbidden_count > end)
		return false;
	memcpy(road.forbidden, packed, road.forbidden_count);

	memset(road.map, NO_SECTION, sizeof(road.map));
	for (int i = 0; i < road.sections; i++)
		road.map[road.square[i]] = static_cast<uint8_t>(i);

	StartRandom();
	for (int i = 0; i < 256; i++)
		Random();
	const uint8_t (*limits)[ROADS] = speed_limits[super_league ? 1 : 0];
	road.top_speed = (Random() & limits[0][number]) + limits[1][number];
	road.curve_speed = (Random() & limits[2][number]) + limits[3][number];
	if (same_speeds)
	{
		road.top_speed = same_speeds->top_speed;
		road.curve_speed = same_speeds->curve_speed;
	}
	AskSpeeds(zones, zone);
	SetDrawBridge();
	MoveDrawBridge(0, 0, false);
	bridge.seen_slope = bridge.slope;
	return true;
}


/*	======================================================================================= */
/*	Draw bridge																				*/
/*	======================================================================================= */

void SetDrawBridge( void )
{
	bridge.count = 0;
	bridge.held = false;
}

static bool OnBridge( int section )
{
	return (section >= BRIDGE_FIRST) && (section < BRIDGE_END);
}

// Height of a point, in slopes: the first two lists meet at 8 and 9
static int BridgeSteps( int end )
{
	return (end <= 8) ? end : end - 1;
}

int BridgeSlope( void )
{
	return bridge.seen_slope;
}

// For the pictures between two updates
double RoadHeightWithBridge( const Section &section, int point, double slope )
{
	const uint8_t *list = (point & 1) ? section.right : section.left;
	int end = static_cast<int>(list - DataAt(HEIGHT_LISTS, BRIDGE_HEIGHTS)) / 2 + (point >> 1);

	if ((road.number != DRAW_BRIDGE_ROAD) || !section.words || (end < 0) || (end >= BRIDGE_WORDS))
		return RoadHeightInFull(section, point);
	end = (end < BRIDGE_WORDS / 2) ? end : BRIDGE_WORDS - 1 - end;
	if ((end == 0) || (end > BRIDGE_WORDS / 2 - 2))
		return RoadHeightInFull(section, point);
	return BridgeSteps(end) * slope + ((point & 1) ? section.right_shift : section.left_shift);
}

static void SetBridgeHeight( uint8_t *heights, int end, int height )
{
	const int stripe = (end == BRIDGE_STRIPE) ? 0x80 : 0;		// the ends of the bridge are black
	const uint8_t both[2] = { static_cast<uint8_t>(height >> 8 | stripe), static_cast<uint8_t>(height) };
	memcpy(heights + end * 2, both, 2);
	memcpy(heights + (BRIDGE_WORDS - 1 - end) * 2, both, 2);
}

// The opponent slows down to jump at the right speed
static void AskSpeedsBeforeBridge( int count )
{
	static const int8_t change[BRIDGE_CYCLE / 2] = { -9,-9,-10,-10,-11,-11,-10,-9,-8,-7,-5,-3,-1,2,5,-3 };
	uint8_t speed = 0xc6;

	for (int i = 0; i < 3; i++)
	{
		speed += change[(count & (BRIDGE_CYCLE - 1)) >> 1];
		road.speed[BRIDGE_FIRST - 3 + i] = speed;
	}
}

void MoveDrawBridge( int players_section, int opponents_section, bool skipped )
{
	static const uint8_t speed[BRIDGE_CYCLE / 2] =
		{ 0xd2,0xbb,0xb7,0xb3,0xb1,0xad,0xab,0xa7,0xa6,0xa4,0xa2,0xa1,0x9f,0x9f,0x9f,0x9e };

	if (road.number != DRAW_BRIDGE_ROAD)
		return;
	bridge.seen_slope = bridge.slope;

	// The bridge stands still while a car is on it, and goes on doing so for the
	// opponent which is about to jump
	if (OnBridge(players_section) || OnBridge(opponents_section) ||
		(bridge.held && (opponents_section >= BRIDGE_FIRST - 3) && (opponents_section < BRIDGE_FIRST)))
	{
		bridge.held = true;
		AskSpeedsBeforeBridge(bridge.count + 12);
		return;
	}
	bridge.held = false;
	if (!skipped)
		bridge.count++;

	int raised = (bridge.count & (BRIDGE_CYCLE - 1)) - BRIDGE_CYCLE / 2;
	if (raised < 0)
		raised = -1 - raised;
	road.speed[BRIDGE_FIRST] = road.speed[BRIDGE_FIRST + 1] = speed[raised];

	uint8_t *heights = const_cast<uint8_t *>(DataAt(HEIGHT_LISTS, BRIDGE_HEIGHTS));
	bridge.slope = (raised + 4) << 5;
	for (int end = 1; end <= BRIDGE_WORDS / 2 - 2; end++)
		SetBridgeHeight(heights, end, bridge.slope * BridgeSteps(end));

	if (opponents_section == BRIDGE_FIRST - 4)
		AskSpeedsBeforeBridge(bridge.count);
}
