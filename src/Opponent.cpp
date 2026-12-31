/**************************************************************************

    Opponent.cpp - The opponent's car

 **************************************************************************/

#include <stdlib.h>
#include <algorithm>
#include "AmigaMath.h"
#include "Driving.h"
#include "Opponent.h"

// How the opponents drive
#define OBSTRUCTS_PLAYER	(0x02)
#define DOES_WHEELIES		(0x04)
#define KEEPS_NEAR_EDGE	(0x08)
#define PUSHES_PLAYER		(0x20)
static const uint8_t habits[OPPONENTS] =
{
	PUSHES_PLAYER | OBSTRUCTS_PLAYER,
	PUSHES_PLAYER,
	PUSHES_PLAYER | OBSTRUCTS_PLAYER,
	PUSHES_PLAYER,
	PUSHES_PLAYER | KEEPS_NEAR_EDGE | DOES_WHEELIES | OBSTRUCTS_PLAYER,
	DOES_WHEELIES,
	PUSHES_PLAYER,
	DOES_WHEELIES,
	KEEPS_NEAR_EDGE | OBSTRUCTS_PLAYER,
	0,
	KEEPS_NEAR_EDGE
};

#define REAR_OF_CAR			(64)		// behind its centre
#define FRONT_FROM_REAR		(128)
#define HIGHEST_DEPTH		(1023)
#define LOWEST_DEPTH		(-96)
#define WHEEL_IN_THE_AIR	(256)
#define WHEEL_WEIGHT		(40)		// the car lies deeper in the road
#define WHEEL_WEIGHT_CURVE	(124)
#define WHEELIE_SPEED		(160)
#define STEEP_ROAD			(20)		// for a segment
#define ZIGZAG_UPDATES		(16)

OpponentCar opponent;


/*	======================================================================================= */
/*	Road under the car																		*/
/*	======================================================================================= */

// Heights of the road on both sides, at the start of three segments in a row
static void SegmentHeights( const Section &section, int segment, int heights[6] )
{
	for (int i = 0; i < 4; i++)
		heights[i] = RoadHeight(section, segment * 2 + i);
	if (segment * 2 + 4 < section.ends)
	{
		heights[4] = RoadHeight(section, segment * 2 + 4);
		heights[5] = RoadHeight(section, segment * 2 + 5);
	}
	else
	{
		const Section next = SectionOf(NextSection(section.number));
		heights[4] = RoadHeight(next, 2);
		heights[5] = RoadHeight(next, 3);
	}
}

// Place on the road, behind the centre of the car
static Section SectionBehind( int distance, int *along )
{
	Section section = SectionOf(opponent.section);
	*along = Word(opponent.in_section - distance);
	if (*along < 0)
	{
		section = SectionOf(PreviousSection(opponent.section));
		*along = Word(*along + section.segments * SEGMENT_UNITS);
	}
	return section;
}

static int HalfWidth( void )
{
	static const uint8_t half_widths[32] =
	{
		27,27,27,27,27,26,26,26,25,25,25,24,23,23,22,21,
		20,19,18,17,15,14,11, 9, 7, 7, 7, 7, 7, 7, 7, 7
	};
	return half_widths[std::min(abs(Word(opponent.height[OPP_REAR_LEFT] - opponent.height[OPP_REAR_RIGHT])) >> 4, 31)];
}

static int HeightUnder( const int heights[4], int x, int z )
{
	return Word(SurfaceHeight(heights, x & 0xff, z & 0xff) >> 3);
}

static bool Steep( const int heights[4] )
{
	return abs(Word(heights[0] - heights[2])) >= STEEP_ROAD;
}

static void MeasureRoadUnderOpponent( void )
{
	int along, heights[6];
	const Section section = SectionBehind(REAR_OF_CAR, &along);
	SegmentHeights(section, along >> 8, heights);

	opponent.half_width = HalfWidth();
	opponent.road_height[OPP_REAR_LEFT] = HeightUnder(heights, opponent.road_x - opponent.half_width, along);
	opponent.road_height[OPP_REAR_RIGHT] = HeightUnder(heights, opponent.road_x + opponent.half_width, along);
	opponent.on_steep_road = Steep(heights);

	const int front = LowByte(along) + FRONT_FROM_REAR;
	const int *ahead = (front > 0xff) ? heights + 2 : heights;
	opponent.road_height[OPP_FRONT] = HeightUnder(ahead, opponent.road_x, front);
	if (Steep(ahead))
		opponent.on_steep_road = true;
}

// Point between the two sides of the road, at the same height along both
static void PlaceAcross( const int x[4], const int z[4], int side, int along, int *px, int *pz )
{
	const bool next = (along > 0xff);		// shifted into the segment after
	const int part = along & 0xff, from = next ? side + 2 : side;
	*px = Word(x[from] + ((Word(x[side + 2] - x[side]) * part) >> 8));
	*pz = Word(z[from] + ((Word(z[side + 2] - z[side]) * part) >> 8));
}

void PlaceOpponentsWheels( int view_angle, OpponentPlace places[4] )
{
	const RoadViewer map = { MAP_CENTRE, MAP_CENTRE, (view_angle + RIGHT_ANGLE / 2) & 0xc000, 0, 0 };
	int along, x[4], z[4], left_x, left_z, right_x, right_z;
	const Section section = SectionBehind(REAR_OF_CAR, &along);
	const RoadPlace place = PlaceOf(section, map);
	const int segment = along >> 8;

	for (int i = 0; i < 4; i++)
	{
		const int point = section.backwards ? section.ends - 1 - segment * 2 - i : segment * 2 + i;
		RoadPoint(section, place, FirstPoint(section) + point * 4, &x[i], &z[i]);
	}
	PlaceAcross(x, z, 0, LowByte(along) + opponent.left_wheel_shift, &left_x, &left_z);
	PlaceAcross(x, z, 1, LowByte(along) + opponent.zigzag, &right_x, &right_z);

	for (int side = 0; side < 2; side++)
	{
		const int across = opponent.road_x + (side ? opponent.half_width : -opponent.half_width);
		places[side].x = Word(left_x + ((Word(right_x - left_x) * across) >> 8));
		places[side].z = Word(left_z + ((Word(right_z - left_z) * across) >> 8));
		places[side].road_height = opponent.road_height[side];
	}
	const int width_x = Word(places[1].x - places[0].x), width_z = Word(places[1].z - places[0].z);
	const int length_x = width_x + (width_x >> 1), length_z = width_z + (width_z >> 1);
	const int lean = Word(opponent.road_height[OPP_REAR_RIGHT] - opponent.road_height[OPP_REAR_LEFT]) >> 1;
	for (int side = 0; side < 2; side++)
	{
		places[2 + side].x = Word(places[side].x - length_z);
		places[2 + side].z = Word(places[side].z + length_x);
		places[2 + side].road_height = opponent.road_height[OPP_FRONT] + (side ? lean : -lean);
	}
	for (int i = 0; i < 4; i++)
	{
		const int right = places[i].x, ahead = places[i].z;
		switch (map.angle)
		{
		case RIGHT_ANGLE:	places[i].x = ahead;					places[i].z = SQUARE_UNITS - right;	break;
		case HALF_TURN:		places[i].x = SQUARE_UNITS - right;		places[i].z = SQUARE_UNITS - ahead;	break;
		case 0xc000:		places[i].x = SQUARE_UNITS - ahead;		places[i].z = right;				break;
		}
		places[i].x += MAP_CENTRE * SQUARE_UNITS;
		places[i].z += MAP_CENTRE * SQUARE_UNITS;
	}
}


/*	======================================================================================= */
/*	Wheels																					*/
/*	======================================================================================= */

static void AverageSpeeds( int a, int b )
{
	opponent.fall_speed[a] = opponent.fall_speed[b] = Word(Word(opponent.fall_speed[a] + opponent.fall_speed[b]) >> 1);
}

static int LowerWheel( int a, int b, int largest )
{
	const int difference = Word(opponent.height[a] - opponent.height[b]);
	const int excess = Word(largest - abs(difference));
	const int highest = (difference < 0) ? b : a;
	if (excess >= 0)
		return -1;
	opponent.height[highest] = Word(opponent.height[highest] + excess);
	return highest;
}

// The car must not lean too much
static void KeepCarFlat( void )
{
	const int higher = (Word(opponent.height[OPP_REAR_LEFT] - opponent.height[OPP_REAR_RIGHT]) < 0) ? OPP_REAR_RIGHT : OPP_REAR_LEFT;
	if (LowerWheel(OPP_REAR_LEFT, OPP_REAR_RIGHT, 296) >= 0)
		AverageSpeeds(OPP_REAR_LEFT, OPP_REAR_RIGHT);
	if (LowerWheel(higher, OPP_FRONT, 368) >= 0)
	{
		AverageSpeeds(OPP_REAR_LEFT, OPP_REAR_RIGHT);
		AverageSpeeds(OPP_FRONT, OPP_REAR_RIGHT);
		AverageSpeeds(OPP_REAR_LEFT, OPP_REAR_RIGHT);
	}
	if (opponent.touching_road)
		return;

	// It dives while it is in the air
	const int rise = Word(opponent.fall_speed[higher] - opponent.fall_speed[OPP_FRONT]);
	if (rise < 16)
	{
		opponent.fall_speed[OPP_REAR_LEFT] += 4;
		opponent.fall_speed[OPP_REAR_RIGHT] += 4;
		opponent.fall_speed[OPP_FRONT] -= 4;
	}
}

static void MoveWheels( const Section &section )
{
	const int weight = section.curve ? WHEEL_WEIGHT_CURVE : WHEEL_WEIGHT;
	int push[OPP_WHEELS], together = 0, touching = 0;

	opponent.in_the_air = true;
	for (int wheel = OPP_REAR_LEFT; wheel < OPP_WHEELS; wheel++)
	{
		const int above = Word(opponent.height[wheel] - opponent.road_height[wheel]);
		if (above <= WHEEL_IN_THE_AIR)
			opponent.in_the_air = false;

		const int depth = std::max(Word(weight - above), LOWEST_DEPTH);
		const int pressed = std::max(0, std::min(Word(Parts(Word(depth - opponent.last_depth[wheel]), 276) + depth), HIGHEST_DEPTH));
		opponent.last_depth[wheel] = Word(depth);
		touching |= pressed;
		push[wheel] = pressed - weight;
		together += push[wheel];
	}
	opponent.touching_road = (touching != 0);

	int16_t acceleration[OPP_WHEELS];
	for (int wheel = OPP_REAR_LEFT; wheel < OPP_WHEELS; wheel++)
		acceleration[wheel] = Word(together + push[wheel] * 5) >> 3;

	if ((habits[opponent.driver] & DOES_WHEELIES) &&
		!((opponent.fall_speed[OPP_FRONT] | acceleration[OPP_FRONT]) & 0xfffc) && !(Random() & 0x0f))
		opponent.fall_speed[OPP_FRONT] = WHEELIE_SPEED;

	for (int wheel = OPP_REAR_LEFT; wheel < OPP_WHEELS; wheel++)
	{
		opponent.fall_speed[wheel] = Word(opponent.fall_speed[wheel] + PerUpdate(acceleration[wheel]));
		opponent.height[wheel] = Word(opponent.height[wheel] + (PerUpdate(opponent.fall_speed[wheel]) >> 1));
	}
	KeepCarFlat();
}


/*	======================================================================================= */
/*	Speed																					*/
/*	======================================================================================= */

static void AskEngine( void )
{
	const int power = road.super_league ? 314 : 236;

	opponent.engine = Word(opponent.touching_road ? (power & 0xff00) | LowByte(power - (opponent.zigzag ? 25 : 0)) : 0);
	if (!opponent.touching_road)
		return;

	const int asked = road.speed[opponent.section];
	const bool full_power = (asked & FULL_POWER) != 0;
	const int needed = full_power ? asked & ~FULL_POWER : std::min(asked, road.top_speed) & ~FULL_POWER;
	const int speed = LowByte(HighByte(opponent.speed)), more = static_cast<int8_t>(speed - needed);

	if (speed == needed)
	{
		opponent.speed_reached = true;
		return;
	}
	if (speed > needed)
	{
		opponent.speed_reached = true;
		opponent.engine = Word(-opponent.engine);
		if (LowByte(more) < 14)
			return;
	}
	if (!full_power && (more < 0) && opponent.speed_reached)
	{
		if (more >= -2)
			return;
		opponent.speed_reached = false;
	}
	opponent.engine = Word(opponent.engine * 2);
}

static void ChangeSpeed( const Section &section )
{
	int drag = 0;

	if (opponent.speed >= 0)
	{
		int wind = LowByte(opponent.speed >> 7);
		if (opponent.close && opponent.behind)
			wind = std::max(wind - 20, 0);
		drag = (wind * HighByte(opponent.speed)) >> 6;
		if (opponent.touching_road && (opponent.engine >= 0))
			opponent.engine = Word(opponent.engine - HighByte(opponent.speed) * (section.curve ? 2 : 1) - (section.curve ? 35 : 0));
	}

	int acceleration = Word(opponent.engine - drag);
	if (opponent.touching_road)
	{
		const int rear = ((opponent.road_height[OPP_REAR_LEFT] + opponent.road_height[OPP_REAR_RIGHT]) & 0xffff) >> 1;
		const int down = Word(rear - opponent.road_height[OPP_FRONT]);
		const int half = std::min(abs(down), 510) >> 1, slope = half + (half >> 2);
		acceleration = Word(acceleration + ((down < 0) ? -slope : slope));
	}
	opponent.speed = Word(std::max(Word(opponent.speed + PerUpdate(acceleration)), 0));
}

static void Advance( const Section &section )
{
	const int move = PerUpdate(Parts(opponent.speed, section.length_scale)) * 8;
	const int part = opponent.in_section_part + LowByte(move);

	opponent.in_section_part = static_cast<uint8_t>(part);
	opponent.in_section = Word(opponent.in_section + (move >> 8) + (part >> 8));
	if (LowByte(HighByte(opponent.in_section)) >= section.segments)
	{
		opponent.in_section = Word(opponent.in_section - section.segments * SEGMENT_UNITS);
		opponent.section = NextSection(opponent.section);
	}
}


/*	======================================================================================= */
/*	Across the road																			*/
/*	======================================================================================= */

// Some opponents zigzag when the player is just behind them
static void Zigzag( const Section &section )
{
	static const int8_t shifts[16] = { 32,80,96,112,112,96,80,32,-32,-80,-96,-112,-112,-96,-80,-32 };

	if (!opponent.touching_road)
		return;
	opponent.left_wheel_shift = 0;
	opponent.zigzag_side = 0;
	if (opponent.zigzag)
	{
		const int i = (opponent.zigzag + opponent.zigzag_phase) & 15;
		if (!driving_rules.skipped)
			opponent.zigzag--;
		opponent.left_wheel_shift = std::max<int>(shifts[i], 0);
		opponent.zigzag_side = shifts[(i + 5) & 15];
	}
	else if (!(road.speed[opponent.section] & FULL_POWER) && !opponent.behind && !section.curve && opponent.was_curve)
	{
		// at the exit of a bend
		opponent.zigzag_phase = opponent.was_other_way ? 16 : 8;
		if (opponent.number >= (Random() & 0x1f))
			opponent.zigzag = ZIGZAG_UPDATES;
	}
	opponent.was_curve = section.curve;
	opponent.was_other_way = (((section.data[1] >> 6) & 1) != 0) != section.backwards;
}

static void MeasureDistance( void )
{
	const int along = Word((Word(opponent.in_section - car.in_section) >> 3) + road.distance[opponent.section] - road.distance[car.section]);
	const int straight = abs(along) & 0xffff, round = (road.length - straight) & 0xffff;

	opponent.distance_along = Word(along);
	opponent.distance = std::min(round, straight);
	opponent.behind = (round < straight) == (along >= 0);
}

#define LEFT_SIDE	(32)
#define RIGHT_SIDE	(224)
#define SAFE_GAP	(56)

static void LeaveRoomForPlayer( void )
{
	if (opponent.gap < SAFE_GAP)
		opponent.aimed_x = opponent.player_on_right ? LEFT_SIDE : RIGHT_SIDE;
}

// On the side of the road where there is more room, even through the player's car
static void PushPlayer( void )
{
	if (opponent.gap < SAFE_GAP)
		opponent.aimed_x = (car.rear_road_x >= (opponent.player_on_right ? 96 : 160)) ? LEFT_SIDE : RIGHT_SIDE;
}

static void AimAtUsualPlace( void )
{
	const int x = (habits[opponent.driver] & KEEPS_NEAR_EDGE) ? 110 : 64;
	opponent.aimed_x = static_cast<uint8_t>((opponent.number & 1) ? ~x : x);
}

// The dangerous sections are passed in the middle of the road
static void AimForSections( void )
{
	const int next = NextSection(opponent.section);
	if (!RoadIsFlat(opponent.section) || !RoadIsFlat(next))
		opponent.aimed_x = 0x80;
}

static void CollideWithPlayer( void )
{
	if (!car.started)
		return;
	if (!opponent.touching_road || !car.touching_road)
	{
		const int above = Word(car.road_level - opponent.height[OPP_REAR_LEFT]);
		const int apart = abs(Word(above + 40));
		if (apart >= 192)
		{
			opponent.over_delay = 3;
			return;
		}
		if (opponent.over_delay)
		{
			opponent.over_delay--;
			car.car_collision.y = Word(((above < 0) ? apart - 256 : 256 - apart) * 16);
		}
	}
	if ((opponent.gap < 45) && (opponent.distance < 8))
		car.car_collision.x = opponent.player_on_right ? 0x800 : -0x800;
	if (!opponent.was_colliding)
	{
		const int faster = Word(opponent.speed - car.speed);
		car.car_collision.z = Word((faster >> 1) + ((faster < 0) ? -3 : 3));
	}
	opponent.collided = opponent.was_colliding = true;

	const int shock = 512 + abs(car.car_collision.x) + abs(car.car_collision.y) + abs(car.car_collision.z);
	for (int wheel = FRONT_LEFT; wheel < CAR_WHEELS; wheel++)
		car.damage[wheel] = static_cast<uint8_t>(std::min(car.damage[wheel] + LowByte((shock & 0xffff) >> 8), 0xff));
	car.damaged = true;
}

static void MeetPlayer( void )
{
	const int habit = habits[opponent.driver], distance = opponent.distance;

	opponent.aimed_x = opponent.road_x;
	const int gap = opponent.road_x - car.rear_road_x;
	opponent.player_on_right = (gap < 0);
	opponent.gap = abs(gap);
	opponent.close = (distance < 64) && (opponent.behind || (opponent.gap < 50));

	enum { USUAL_PLACE, LEAVE_ROOM, PUSH, PUSH_ON_SAFE_ROAD, SAME_PLACE } aim = USUAL_PLACE;
	const bool touching = (distance < 16) && (opponent.gap < 50) && (car.road_x >= 0) && (car.road_x < ROAD_WIDTH_UNITS);
	if (distance < 0x100)
	{
		if (touching)
			CollideWithPlayer();
		else
		{
			opponent.over_delay = 0;
			opponent.was_colliding = false;
		}
		if (touching || (distance < 24))
			aim = ((habit & KEEPS_NEAR_EDGE) && !opponent.behind && (distance >= 14)) ? USUAL_PLACE : LEAVE_ROOM;
		else if (opponent.behind)
			aim = PUSH;
		else if (distance < 50)
			aim = (habit & OBSTRUCTS_PLAYER) ? SAME_PLACE : PUSH_ON_SAFE_ROAD;
		else if ((distance < 200) && (habit & PUSHES_PLAYER))
			aim = PUSH_ON_SAFE_ROAD;
	}

	switch (aim)
	{
	case USUAL_PLACE:		AimAtUsualPlace();					break;
	case SAME_PLACE:		opponent.aimed_x = car.rear_road_x;	break;
	case LEAVE_ROOM:		LeaveRoomForPlayer();				break;
	default:				PushPlayer();						break;
	}
	if ((aim != LEAVE_ROOM) && (aim != PUSH))
		AimForSections();

	// The car goes sideways by 9 at most
	const int zigzag = opponent.zigzag_side;
	const int way = zigzag ? LowByte(zigzag) : LowByte(opponent.aimed_x - opponent.road_x);
	const bool to_left = (zigzag < 0) || (!zigzag && (opponent.aimed_x < opponent.road_x));
	if (to_left ? (way >= 0xf0) : (way < 16))
		return;
	const int x = LowByte(opponent.road_x + (to_left ? -9 : 9));
	if (opponent.touching_road && (x >= 32) && (x < 225))
		opponent.road_x = static_cast<uint8_t>(x);
}


/*	======================================================================================= */
/*	One update																				*/
/*	======================================================================================= */

void ResetOpponent( int driver, int number, bool racing )
{
	opponent = OpponentCar();
	opponent.driver = driver;
	opponent.number = number;
	opponent.racing = racing;
}

void DropOpponent( void )
{
	opponent.section = road.start_section;
	opponent.in_section = 4 * SEGMENT_UNITS;
	opponent.road_x = 0x4c;
	MeasureRoadUnderOpponent();
	const int above = (Random() & 0x7f) + 0x68;
	for (int wheel = OPP_REAR_LEFT; wheel < OPP_WHEELS; wheel++)
		opponent.height[wheel] = Word(opponent.road_height[wheel] + above);
}

void MoveOpponent( bool player_on_road )
{
	if (!opponent.racing)
		return;
	if (car.started)
	{
		const Section section = SectionOf(opponent.section);
		MoveWheels(section);
		Zigzag(section);
		AskEngine();
		ChangeSpeed(section);
		Advance(section);
	}
	if (player_on_road)
	{
		MeasureDistance();
		MeetPlayer();
	}
	MeasureRoadUnderOpponent();
}

// What the shock of the last update does to both cars
void CollideWithOpponent( void )
{
	if (opponent.collision_delay)
		opponent.collision_delay--;
	if (!opponent.collided)
		return;
	opponent.collided = false;

	Vector16 &push = car.car_collision;
	opponent.speed = Word(std::max(Word(opponent.speed - push.z), 0));
	for (int wheel = OPP_REAR_LEFT; wheel < OPP_WHEELS; wheel++)
		opponent.fall_speed[wheel] = Word(opponent.fall_speed[wheel] - (push.y >> 4));
	car.collision.x = Word(car.collision.x + push.x);
	car.collision.y = Word(car.collision.y + push.y);
	car.collision.z = Word(car.collision.z + push.z);
	push = Vector16();
	if (!opponent.collision_delay)
	{
		PlayCarSound(SOUND_HIT_CAR, 56);
		opponent.collision_delay = 5;
	}
}

bool PlayerIsWinning( int players_lap, int opponents_lap )
{
	if (players_lap != opponents_lap)
		return (opponents_lap < players_lap);
	const int player = (car.section - road.finish_section + road.sections) % road.sections;
	const int other = (opponent.section - road.finish_section + road.sections) % road.sections;
	return (player != other) ? (other < player) : (opponent.distance_along < 0);
}
