/**************************************************************************

    Driving.cpp - The player's car

 **************************************************************************/

#include <stdlib.h>
#include <algorithm>
#include "AmigaMath.h"
#include "Driving.h"
#include "Opponent.h"

#define CAR_WEIGHT			(317)
#define TOP_SPEED			(0x78)
#define BRAKES				(0xff10)
#define STEERING_WHEEL		(15)

#define HIGHEST_WHEEL_DEPTH	(0x1400)
#define LOWEST_WHEEL_DEPTH	(-0x300)
#define DEEPEST_WHEEL		(0x11ff)
#define LANDED_DEPTH		(0x400)
#define DAMAGE_DEPTH		(0x700)
#define NO_ROAD_HEIGHT		(0x1000)
#define WHEEL_ON_THE_EDGE	(0x30)

#define HIGHEST_CAR			(1000)		// 0x10000 times less than car.y
#define FULL_TURN_SPEED		(0x7fff)
#define ROAD_PULL			(217)		// angle given to a car which follows a bend

// Steps of the crane, counted down
#define CRANE_START			(240)
#define CRANE_START_AGAIN	(230)
#define CRANE_RAISES		(229)
#define CRANE_STOPS_SWING	(228)
#define CRANE_WAITS			(160)
#define CRANE_WAITS_ALONE	(0x8c)		// practice
#define CRANE_DROPS			(0x80)
#define CRANE_SWING			(44)
#define CRANE_LAST_SWING	(16)
#define SIDE_OF_ROAD		(160)

PlayerCar car;
DrivingRules driving_rules;
void (*car_sound_player)( CarSound sound, int volume, int period );

void PlayCarSound( CarSound sound, int volume, int period )
{
	if (car_sound_player)
		car_sound_player(sound, volume, period);
}

// Volume of the shocks, out of 64
static int ShockVolume( void )
{
	return std::min(std::max(car.shock >> 8, 7) * 4, 64);
}


/*	======================================================================================= */
/*	Turning vectors with the car															*/
/*	======================================================================================= */

// Sines and cosines of the three angles, multiplied as they are needed
struct CarAxes
{
	int sin_x, cos_x, sin_z, cos_z;
	int right_x, right_y, right_z;		// direction of the car's sides, on the map
	int up_x, up_y, up_z;
	int ahead_x, ahead_y, ahead_z;
	// The same with the direction of the road, for the wheels
	int road_ahead_x, road_ahead_z, road_side_x[2], road_side_z[2];
};
static CarAxes axes;

static void TurnAxes( void )
{
	const int sin_y = Sine(car.y_angle), cos_y = Cosine(car.y_angle);
	const int sin_road = Sine(car.y_angle - car.road_angle), cos_road = Cosine(car.y_angle - car.road_angle);

	axes.sin_x = Sine(car.x_angle);
	axes.cos_x = Cosine(car.x_angle);
	axes.sin_z = Sine(car.z_angle);
	axes.cos_z = Cosine(car.z_angle);
	car.z_angle_in_view = car.z_angle;

	const int sin_x_sin_y = Times(sin_y, axes.sin_x), sin_x_cos_y = Times(cos_y, axes.sin_x);
	axes.ahead_x = Times(sin_y, axes.cos_x);
	axes.ahead_y = axes.sin_x;
	axes.ahead_z = Times(cos_y, axes.cos_x);
	axes.right_x = Word(Times(cos_y, axes.cos_z) + Times(sin_x_sin_y, axes.sin_z));
	axes.right_y = Word(-Times(axes.cos_x, axes.sin_z));
	axes.right_z = Word(Times(sin_x_cos_y, axes.sin_z) - Times(sin_y, axes.cos_z));
	axes.up_x = Word(Times(cos_y, axes.sin_z) - Times(sin_x_sin_y, axes.cos_z));
	axes.up_y = Times(axes.cos_x, axes.cos_z);
	axes.up_z = Word(-Times(sin_x_cos_y, axes.cos_z) - Times(sin_y, axes.sin_z));

	axes.road_ahead_x = Times(sin_road, axes.cos_x);
	axes.road_ahead_z = Times(cos_road, axes.cos_x);
	axes.road_side_x[0] = Times(cos_road, axes.cos_z);
	axes.road_side_x[1] = Times(Times(sin_road, axes.sin_x), axes.sin_z);
	axes.road_side_z[0] = Times(Times(cos_road, axes.sin_x), axes.sin_z);
	axes.road_side_z[1] = Times(sin_road, axes.cos_z);
}

// Along the road.  The sign of the second half is wrong in the original, which only
// shows when the car leans in two directions at the same time
static void PlaceWheels( void )
{
	const int side_x = Word((axes.road_side_x[0] >> 1) - (axes.road_side_x[1] >> 1)) >> 5;
	const int side_z = Word((axes.road_side_z[0] >> 1) - (axes.road_side_z[1] >> 1)) >> 5;
	const int ahead_x = axes.road_ahead_x >> 5, ahead_z = axes.road_ahead_z >> 5;

	car.wheel_x[FRONT_LEFT] = Word(ahead_x - side_x);
	car.wheel_z[FRONT_LEFT] = Word(ahead_z - side_z);
	car.wheel_x[FRONT_RIGHT] = Word(ahead_x + side_x);
	car.wheel_z[FRONT_RIGHT] = Word(ahead_z + side_z);
	car.wheel_x[REAR] = Word(-ahead_x);
	car.wheel_z[REAR] = Word(-ahead_z);
}

static void CalculateSpeeds( void )
{
	const Vector16 &v = car.world_speed;
	car.side_speed = Word(Times(v.x, axes.right_x) + Times(v.y, axes.right_y) + Times(v.z, axes.right_z));
	car.speed = Word(Times(v.x, axes.ahead_x) + Times(v.y, axes.ahead_y) + Times(v.z, axes.ahead_z));
}

static void CalculateGravity( void )
{
	car.gravity.x = Times(CAR_WEIGHT, Times(axes.cos_x, axes.sin_z));
	car.gravity.y = Times(-CAR_WEIGHT, axes.up_y);
	car.gravity.z = Times(-CAR_WEIGHT, axes.sin_x);
}

static void AccelerateOnMap( void )
{
	const Vector16 &a = car.acceleration;
	car.world_acceleration.x = Word(Times(a.x, axes.right_x) + Times(a.y, axes.up_x) + Times(a.z, axes.ahead_x));
	car.world_acceleration.y = Word(Times(a.x, axes.right_y) + Times(a.y, axes.up_y) + Times(a.z, axes.ahead_y));
	car.world_acceleration.z = Word(Times(a.x, axes.right_z) + Times(a.y, axes.up_z) + Times(a.z, axes.ahead_z));
}

static void CalculateTurningSpeed( void )
{
	const Vector16 &r = car.rotation_speed;
	car.turning_speed.x = Word(Times(r.x, axes.cos_z) + Times(r.y, Word(-axes.sin_z)));
	car.turning_speed.y = Word(Times(r.x, axes.sin_z) + Times(r.y, axes.cos_z));
	car.turning_speed.z = Word(Times(car.turning_speed.y, axes.sin_x) + r.z);
}


/*	======================================================================================= */
/*	Place on the road																		*/
/*	======================================================================================= */

#define SQUARE_BITS		(23)
#define FINE_BITS		(12)			// from car.x to the units of the road

static void LookFromCar( void )
{
	const int32_t map_edge = 16 << SQUARE_BITS;
	int32_t right, ahead;

	car.viewer.angle = (car.y_angle + RIGHT_ANGLE / 2) & 0xc000;
	if ((car.x & 0xffff) == 0)
		car.x++;
	if ((car.z & 0xffff) == 0)
		car.z++;
	car.viewer.square_x = (car.x >> SQUARE_BITS) & 0xff;
	car.viewer.square_z = (car.z >> SQUARE_BITS) & 0xff;
	switch (car.viewer.angle)
	{
	case 0:				right = car.x;				ahead = car.z;				break;
	case RIGHT_ANGLE:	right = map_edge - car.z;	ahead = car.x;				break;
	case HALF_TURN:		right = map_edge - car.x;	ahead = map_edge - car.z;	break;
	default:			right = car.z;				ahead = map_edge - car.x;	break;
	}
	car.viewer.x = -((right >> FINE_BITS) & (SQUARE_UNITS - 1));
	car.viewer.z = -((ahead >> FINE_BITS) & (SQUARE_UNITS - 1));
	car.road_level = Word(static_cast<uint32_t>(car.y) >> 11);
}

// The radius of a curve is not the same everywhere, since it is drawn with short lines
static int CorrectedRadius( const Section &section, int x, int z, int distance )
{
	static const uint8_t correction[16] = { 0,0xd4,0x80,0xd4,0,0,0xab,0xab,0x40,0x40 };
	const int error = static_cast<int>(static_cast<uint32_t>(x * x + z * z - distance * distance) >> 8);
	return Word(distance + (Parts(Word(error), correction[section.shape]) >> 4));
}

// Between the lines of the road.  number: the section which was on the map, the next
// one is taken instead when the car has already left it
static int PlaceOnRoad( int number )
{
	for (;;)
	{
		const Section section = SectionOf(number);
		const RoadPlace place = PlaceOf(section, car.viewer);
		const uint8_t *data = section.data;
		int x, z;

		if (!section.curve)
		{
			ViewerInSection(place, &x, &z);
			if (!section.diagonal)
			{
				car.road_x = Word(x - ShapeWord(section, 2));
				car.along_shape = z;
				car.road_angle = Word(section.angle);
			}
			else
			{
				car.road_x = Word(Parts(Word(x - z), 0xb5) - ShapeWord(section, 2));
				car.along_shape = Parts(Word(x + z), data[7]);
				car.road_angle = Word(section.angle + ShapeWord(section, 4));
			}
			return number;
		}

		int angle, distance;
		RoadPoint(section, place, 2, &x, &z);
		ToPolar(x, z, &angle, &distance);
		angle = Word(angle + car.viewer.angle - HALF_TURN);
		car.road_angle = Word(angle + (section.to_left ? -RIGHT_ANGLE : RIGHT_ANGLE));

		const int turned = abs(Word(angle - Word(ShapeWord(section, 6) * 64) - section.angle));
		const int along = Parts(Word(turned), data[8]);
		car.along_shape = (section.bend > 1) ? Word(along << (section.bend - 1)) : Word((along & 0xffff) >> (1 - section.bend));

		// Past the end of a curve, when a diagonal comes next
		if ((static_cast<int8_t>(((car.along_shape & 0xffff) >> 7) + 2) >= section.ends) && ((section.shape == 1) || (section.shape == 3)))
		{
			const int other = section.backwards ? PreviousSection(number) : NextSection(number);
			if ((road.shape[other] & 0x0f) == 4)
			{
				number = other;
				continue;
			}
		}
		const int from_middle = Word(ShapeWord(section, 9) - CorrectedRadius(section, x, z, distance));
		car.road_x = Word(section.to_left ? -from_middle : from_middle);
		return number;
	}
}

static int SectionOnMap( void )
{
	const int x = car.viewer.square_x, z = car.viewer.square_z;

	if ((x >= 16) || (z >= 16))
		return NO_SECTION;
	const int section = road.map[z << 4 | x];
	if (section != NO_SECTION)
		return section;

	// The nearest of the squares around it
	const int fine_x = (car.x >> 15) & 0xff, fine_z = (car.z >> 15) & 0xff;
	const bool far_half = (fine_x + fine_z > 0xff);
	int nearest;
	if (fine_z < fine_x)
	{
		if (far_half ? (x == 15) : (z == 0))
			return NO_SECTION;
		nearest = far_half ? z << 4 | (x + 1) : (z - 1) << 4 | x;
	}
	else
	{
		if (far_half ? (z == 15) : (x == 0))
			return NO_SECTION;
		nearest = far_half ? (z + 1) << 4 | x : z << 4 | (x - 1);
	}
	return road.map[nearest];
}

static void MeasureFromCentre( const Section &section )
{
	const int offset = car.road_x - ROAD_WIDTH_UNITS / 2;

	car.from_centre = Word(section.backwards ? -offset : offset);
	if (abs(car.from_centre) < 0x100)
	{
		if (!car.far_from_track)
			car.off_track = car.flat_only = false;
	}
	else if (!car.off_track)
	{
		car.off_track = car.leaves_track = true;
		car.from_left = (car.from_centre < 0);
		car.wait_for_crane = 16;
	}
}

static void PlaceInSection( int number )
{
	const Section section = SectionOf(number);

	MeasureFromCentre(section);
	car.section = number;
	if (!car.far_from_track)
		car.restart_section = number;
	car.in_section = Word(section.backwards ? section.segments * SEGMENT_UNITS - car.along_shape : car.along_shape);
}

bool FindRoadUnderCar( void )
{
	LookFromCar();
	const int section = SectionOnMap();
	car.no_road_near = (section == NO_SECTION);
	if (car.no_road_near)
	{
		car.off_track = car.far_from_track = true;
		return false;
	}
	PlaceInSection(PlaceOnRoad(section));
	return true;
}


/*	======================================================================================= */
/*	Height of the road under the wheels														*/
/*	======================================================================================= */

// The wheel is over the section before or after the car's one.
// Returns the first of the four points around the wheel
static int EnterNextSection( Section *section, int *x, int *z )
{
	const bool to_end = ((*z < 0) == section->backwards);
	*section = SectionOf(to_end ? NextSection(section->number) : PreviousSection(section->number));

	const bool from_start = (to_end != section->backwards);
	if (from_start != (*z >= 0))
	{
		// the two shapes are not followed in the same direction
		*z = (*z & ~0xff) | std::min(0x100 - LowByte(*z), 0xff);
		*x = std::min(0x100 - *x, 0xff);
	}
	return from_start ? 0 : section->ends - 4;
}

// The wheel falls gradually off the edge
static void SlideOverEdge( const Section &section, int across, int32_t *height )
{
	const int beyond = Word((across < 0) ? -across : across - ROAD_WIDTH_UNITS);
	const int32_t lowered = *height - ((beyond & 0xff) << 4) - 0x100;

	if ((beyond > WHEEL_ON_THE_EDGE) || (lowered < NO_ROAD_HEIGHT))
	{
		*height = NO_ROAD_HEIGHT;
		car.off_road_wheels = (car.off_road_wheels >> 1) | 0x80;
		return;
	}
	*height = lowered;
	car.edge_side = ((across < 0) != section.backwards) ? 0x80 : 0x40;
}

static void MeasureRoadUnderWheel( int wheel )
{
	Section section = SectionOf(car.section);
	const int across = Word((car.wheel_x[wheel] >> 4) + car.road_x);
	const bool off_road = (across < 0) || (across >= ROAD_WIDTH_UNITS);
	int x = off_road ? (across < 0 ? 0 : 0xff) : std::min(Parts(across, section.width_scale), 0xff);
	int z = Word(Parts(car.wheel_z[wheel] >> 3, section.length_scale) + car.along_shape);

	if (wheel == REAR)
		car.rear_road_x = static_cast<uint8_t>(section.backwards ? x ^ 0xff : x);

	int first = static_cast<int8_t>(HighByte(z) * 2);
	if ((first < 0) || (first >= section.ends - 2))
		first = EnterNextSection(&section, &x, &z);

	int heights[4];
	for (int i = 0; i < 4; i++)
		heights[i] = RoadHeight(section, section.backwards ? section.ends - 1 - first - i : first + i);
	int32_t height = SurfaceHeight(heights, x & 0xff, LowByte(z));
	if (off_road)
		SlideOverEdge(section, across, &height);

	// While the car is being lowered onto the road, the wheels come down slowly
	const bool moving = (HighByte(car.last_speed) >= 10) || (abs(HighByte(car.x_angle)) > 5);
	if (!moving)
		height = static_cast<int32_t>((static_cast<uint64_t>(static_cast<uint32_t>(car.road_height[wheel])) + static_cast<uint32_t>(height)) >> 1);
	car.road_height[wheel] = height;
}

static void MeasureWheels( void )
{
	car.off_road_wheels = 0;
	car.edge_side = 0;
	MeasureRoadUnderWheel(REAR);
	MeasureRoadUnderWheel(FRONT_RIGHT);
	MeasureRoadUnderWheel(FRONT_LEFT);

	const int front = axes.sin_x * 16, lean = axes.sin_z * 8;
	car.wheel_height[REAR] = (car.y - front) >> 8;
	car.wheel_height[FRONT_RIGHT] = (car.y + front - lean) >> 8;
	car.wheel_height[FRONT_LEFT] = (car.y + front + lean) >> 8;
}


/*	======================================================================================= */
/*	Wheels on the road																		*/
/*	======================================================================================= */

static void PressWheel( int wheel )
{
	car.depth[wheel] = car.road_height[wheel] - car.wheel_height[wheel] - car.wreck_height;
	const int depth = std::max(LOWEST_WHEEL_DEPTH, std::min(static_cast<int>(car.depth[wheel]), HIGHEST_WHEEL_DEPTH));

	// The faster it goes down, the harder it hits
	const int before = car.pressed[wheel];
	const int pressed = Word(Parts(Word(depth - car.last_depth[wheel]), 276) + depth);
	car.last_depth[wheel] = Word(depth);
	car.pressed[wheel] = Word(std::max(pressed, 0));
	if ((pressed >= LANDED_DEPTH) && (before < LANDED_DEPTH / 2))
		car.landed_wheels++;

	const int shock = Word(pressed - (road.super_league ? 0x100 : 0));
	if ((pressed < 0) || (shock < DAMAGE_DEPTH))
	{
		car.shocks_in_a_row = 0;
		return;
	}
	if (shock >= car.shock)
		car.shock = static_cast<uint16_t>(shock);
	if (!driving_rules.skipped)
	{
		car.shocks_in_a_row++;
		if (static_cast<int8_t>(car.shocks_in_a_row) < road.damage_limit)
		{
			const int hit = (shock - 0x600) >> 8;
			car.damage[wheel] = static_cast<uint8_t>(std::min(car.damage[wheel] + hit + (hit >> 1), 0xff));
			car.damaged = true;
		}
	}
	car.pressed[wheel] = Word(std::min(pressed, DEEPEST_WHEEL));
}

// The road is known by its slope under the car: its sine (0 to 255), then the cosine
static int SineOfSlope( int slope )
{
	return std::min(abs(slope), 0xff);
}

static int CosineOfSine( int sine )
{
	static const uint8_t cosines[128] =
	{
		0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xfe,0xfe,
		0xfe,0xfe,0xfd,0xfd,0xfd,0xfd,0xfc,0xfc,0xfb,0xfb,0xfb,0xfa,0xfa,0xf9,0xf9,0xf8,
		0xf8,0xf7,0xf7,0xf6,0xf6,0xf5,0xf4,0xf4,0xf3,0xf3,0xf2,0xf1,0xf0,0xf0,0xef,0xee,
		0xed,0xec,0xec,0xeb,0xea,0xe9,0xe8,0xe7,0xe6,0xe5,0xe4,0xe3,0xe2,0xe1,0xe0,0xdf,
		0xde,0xdd,0xdb,0xda,0xd9,0xd8,0xd6,0xd5,0xd4,0xd2,0xd1,0xcf,0xce,0xcc,0xcb,0xc9,
		0xc8,0xc6,0xc5,0xc3,0xc1,0xbf,0xbe,0xbc,0xba,0xb8,0xb6,0xb4,0xb2,0xb0,0xae,0xac,
		0xa9,0xa7,0xa5,0xa2,0xa0,0x9d,0x9b,0x98,0x95,0x92,0x8f,0x8c,0x89,0x86,0x83,0x7f,
		0x7c,0x78,0x74,0x70,0x6c,0x68,0x63,0x5e,0x59,0x53,0x4d,0x47,0x3f,0x37,0x2d,0x20
	};
	return cosines[sine >> 1];
}

// The road pushes the car at right angles to its surface
static void PushCar( void )
{
	const int front = (car.depth[FRONT_LEFT] + car.depth[FRONT_RIGHT]) >> 1;
	const int ahead = Word((front - car.depth[REAR]) >> 4);
	const int across = Word((car.depth[FRONT_LEFT] - car.depth[FRONT_RIGHT]) >> 3);
	const int sin_ahead = SineOfSlope(ahead), cos_ahead = CosineOfSine(sin_ahead);
	const int sin_across = SineOfSlope(across), cos_across = CosineOfSine(sin_across);
	const int force = car.pressed_average;
	const int side = (cos_ahead * sin_across) >> 8;

	car.collision.x = Parts(force, (across < 0) ? -side : side);
	car.collision.y = Parts(force, (cos_ahead * cos_across) >> 8);
	car.collision.z = Parts(force, (ahead < 0) ? sin_ahead : -sin_ahead);
}

// In the air, the front of the car goes down
static void DiveInTheAir( void )
{
	int push;

	if (car.touching_road || car.chains)
		return;
	if (car.x_angle >= 0x1000)
		push = -256;
	else if (car.x_angle >= 0)
		push = -128;
	else if (road.number == ROLLER_COASTER_ROAD)
		push = -128;
	else if (road.number == SKI_JUMP_ROAD)
		push = -8;
	else
		return;
	push = Word(push - car.pitch_push);
	if ((push < 0) && (HighByte(car.rotation_speed.x) >= -1))
		car.pitch_push = push;
}

static void PressWheels( void )
{
	car.landed_wheels = 0;
	car.shock &= 0xff;
	for (int wheel = FRONT_LEFT; wheel < CAR_WHEELS; wheel++)
		PressWheel(wheel);

	const int front = Word(car.pressed[FRONT_LEFT] + car.pressed[FRONT_RIGHT]) >> 1;
	car.pressed_average = Word(front + car.pressed[REAR]) >> 1;
	PushCar();
	const int lean = car.pressed[FRONT_LEFT] - car.pressed[FRONT_RIGHT];
	car.roll_push = Word(std::max(-0x1000, std::min(lean * 3, 0x1000)));
	car.pitch_push = Word(front - car.pressed[REAR]);
	car.touching_road = (car.pressed_average != 0);
	DiveInTheAir();
}

static void PlayLanding( void )
{
	if (car.landing_delay)
		car.landing_delay--;
	if (car.landed_wheels && !car.landing_delay)
	{
		PlayCarSound(SOUND_GROUNDED, ShockVolume());
		car.landing_delay = 5;
	}
}


/*	======================================================================================= */
/*	Crane																					*/
/*	======================================================================================= */

// Returns true once the swing has been stopped
static bool SwingCar( bool less )
{
	const int side = car.from_left ? -1 : 1;

	if (HighByte(car.swing) != side * CRANE_LAST_SWING)
		car.swing = Word(car.swing + PerUpdate(less ? -side * 0x100 : 0));
	car.z_angle = Word(car.swing - Word(car.from_centre * 32));
	car.pitch_push = 0;
	return (HighByte(car.swing) == side * CRANE_LAST_SWING);
}

// height: above the one asked for, 0x100 per unit.  Returns true once it is reached
static bool RaiseCar( int height )
{
	const int above = Word(car.road_level - car.lift_height - (height << 8));
	const int push = std::max((above >> 3) - 0x100, -0x200);

	car.collision.y = Word(car.collision.y - push);
	return static_cast<int8_t>(HighByte(above) + 2) >= 0;
}

static void DropCar( void )
{
	car.chains = 0;
	car.off_track = car.far_from_track = false;
	car.prompt = CRANE_SAYS_NOTHING;
	car.started = true;
}

static void LiftCar( void )
{
	if (car.chains == 0)
		return;
	if (car.chains >= CRANE_START_AGAIN)
	{
		car.swing = Word((car.from_left ? -CRANE_SWING : CRANE_SWING) * 256);
		car.chains--;
	}
	else if (car.chains == CRANE_RAISES)
	{
		SwingCar(false);
		if (RaiseCar(3))
			car.chains--;
	}
	else if (car.chains == CRANE_STOPS_SWING)
	{
		RaiseCar(4);
		if (SwingCar(true))
		{
			const int wait = CRANE_WAITS + (Random() & 0x1f);
			car.chains = static_cast<uint8_t>(driving_rules.practice ? CRANE_WAITS_ALONE : wait);
			car.prompt = car.started ? CRANE_PRESS_FIRE : CRANE_DROP_START;
		}
	}
	else
	{
		SwingCar(false);
		RaiseCar(2);
		if (!driving_rules.skipped && (car.chains > 1))
			car.chains--;
		if (car.started ? !car.button_free : (car.chains < CRANE_DROPS))
			DropCar();
	}
}


/*	======================================================================================= */
/*	Acceleration																			*/
/*	======================================================================================= */

// The wheels slide when the road does not press them enough
static int Grip( void )
{
	return car.touching_road ? Word(car.collision.y * 2) : 0;
}

static bool Slides( int force, int grip )
{
	return (abs(force) & 0xffff) >= (grip & 0xffff);
}

static void Accelerate( void )
{
	car.acceleration.y = Word(car.gravity.y + car.collision.y);

	// Less power at high speed
	const int fast = LowByte(HighByte(car.engine) | HighByte(car.speed));
	if (!(fast & 0x80) && LowByte(car.engine))
		car.engine = Word(car.engine - fast);
	const int grip = Grip();
	if (Slides(car.engine, grip))
		car.engine = Word((car.engine < 0) ? -grip : grip);
	car.acceleration.z = Word(car.engine + car.collision.z + car.gravity.z);

	const int side = Word(car.gravity.x + car.collision.x);
	if (Slides(Word(side - car.side_speed), grip))
		car.acceleration.x = Word(side - ((car.side_speed < 0) ? -grip : grip));
	else
		car.acceleration.x = Word(car.collision.x - car.side_speed);
}

// Air and road slow the car down
static void SlowDown( void )
{
	const int shock = HighByte(car.road_collision_z);
	int drag = 0x6000, shift;

	if (car.touching_road && (((shock < 0) ? ~shock : shock) >= 3 || car.off_track))
		shift = 1;
	else if ((car.touching_road && car.wreck_height) || car.chains)
		shift = 3;
	else
	{
		shift = 5;
		drag = std::max(abs(car.side_speed), abs(car.speed));
		// behind the opponent there is less wind
		if (opponent.close && !opponent.behind)
			drag = std::max(drag - 20 * 128, 0);
	}
	Vector16 &a = car.world_acceleration;
	a.x = Word(a.x - (Word((car.world_speed.x * drag) >> 16) >> shift));
	a.y = Word(a.y - (Word((car.world_speed.y * drag) >> 16) >> shift));
	a.z = Word(a.z - (Word((car.world_speed.z * drag) >> 16) >> shift));
}


/*	======================================================================================= */
/*	Steering																				*/
/*	======================================================================================= */

#define LARGE_ANGLE			(30 * 256)

// Brings the car back in line with the road
static void AlignWithRoad( int angle )
{
	const int size = abs(angle) & 0xffff;
	int turn = size - LARGE_ANGLE;

	car.steering = static_cast<int8_t>(HighByte(angle));
	if ((size < 256) || (Word(turn) < 0))
	{
		const int part = (size < 256) ? size : 255;
		int speed = Word(abs(car.speed) + 0xa00);
		if (speed < 0)
			speed = 0x7f00;
		turn = (Parts(speed, part) & 0xffff) >> 7;
		if (LowByte(turn) == 0)
			turn++;
	}
	car.y_angle = Word(car.y_angle + ((angle < 0) ? -turn : turn));
}

static void Steer( void )
{
	Section section = SectionOf(car.section);
	const int opposite = section.backwards ? HALF_TURN : 0;
	int angle = Word((car.road_angle - car.y_angle) ^ opposite);

	if (section.curve)
		angle = Word(angle + ((section.to_left != section.backwards) ? -ROAD_PULL : ROAD_PULL));
	const int size = abs(angle) & 0xffff;
	const int wide = (size < 0x800) ? size << 4 : FULL_TURN_SPEED;

	// In the last segment, the car turns like the next section
	if (LowByte(section.segments - HighByte(car.in_section)) < 2)
		section = SectionOf(NextSection(car.section));
	const bool bend_to_left = (section.to_left != section.backwards);

	int amount = section.steering, turn = 0;
	bool steers = true, follows = false;
	if (car.steering)
	{
		const bool to_left = (car.steering < 0);
		if (section.curve && (to_left != bend_to_left))
		{
			// away from the bend: it only turns less
			car.steering = bend_to_left ? -HALF_TURN >> 8 : 0;
			amount -= 35;
		}
		else
		{
			if (section.curve)
				amount += 45;
			if (to_left == (angle < 0))
				amount += HighByte(wide);
		}
	}
	else if (section.curve)
		car.steering = bend_to_left ? -HALF_TURN >> 8 : 0;
	else
	{
		steers = false;
		follows = true;
	}

	if (steers)
	{
		turn = Parts(car.speed, LowByte(amount));
		turn = Word((car.steering < 0) ? -turn : turn) >> 3;
		follows = (size >= LARGE_ANGLE);
	}
	if (follows)
		AlignWithRoad(angle);
	turn = Word(turn - car.rotation_speed.y);
	car.rotation_acceleration.y = car.touching_road ? turn : 0;
}


/*	======================================================================================= */
/*	Movement																				*/
/*	======================================================================================= */

// The slope of the road and the landings make the car lean
static void Lean( void )
{
	int pitch = Word(car.pitch_push - (car.rotation_speed.x >> 4));
	if (car.touching_road)
		pitch += car.acceleration.z >> 2;		// the front goes up when the car accelerates
	car.rotation_acceleration.x = Word(pitch);
	car.rotation_acceleration.z = Word(car.roll_push - (car.rotation_speed.z >> 4));

	car.rotation_speed.x = Word(car.rotation_speed.x + PerUpdate(car.rotation_acceleration.x));
	car.rotation_speed.y = Word(car.rotation_speed.y + PerUpdate(car.rotation_acceleration.y));
	car.rotation_speed.z = Word(car.rotation_speed.z + PerUpdate(car.rotation_acceleration.z));
}

static void LimitAngle( int16_t *angle, int16_t *rotation_speed )
{
	const bool flat = car.flat_only && (car.off_road_wheels == 0xe0);
	const int highest = (flat ? 10 : 44) * 256, lowest = (flat ? -11 : -45) * 256;

	if ((*angle > lowest) && (*angle <= highest))
		return;
	*angle = Word((*angle < 0) ? lowest : highest);
	if ((*angle < 0) == (*rotation_speed < 0))
		*rotation_speed = 0;
}

static void AdvanceCar( void )
{
	car.world_speed.x = Word(car.world_speed.x + PerUpdate(car.world_acceleration.x));
	car.world_speed.y = Word(car.world_speed.y + PerUpdate(car.world_acceleration.y));
	car.world_speed.z = Word(car.world_speed.z + PerUpdate(car.world_acceleration.z));

	car.x += PerUpdate(car.world_speed.x) * 64;
	car.y += PerUpdate(car.world_speed.y) * 128;
	car.z += PerUpdate(car.world_speed.z) * 64;
	if ((car.y >> 16) >= HIGHEST_CAR)
		car.y = HIGHEST_CAR << 16 | (car.y & 0xffff);

	car.x_angle = Word(car.x_angle + PerUpdate(car.turning_speed.x));
	car.y_angle = Word(car.y_angle + PerUpdate(car.turning_speed.y));
	car.z_angle = Word(car.z_angle + PerUpdate(car.turning_speed.z));
	LimitAngle(&car.x_angle, &car.rotation_speed.x);
	LimitAngle(&car.z_angle, &car.rotation_speed.z);
}

static void TurnWheels( void )
{
	car.last_speed = Word(abs(car.speed));
	if (!car.touching_road)
		car.wheel_rotation -= car.wheel_rotation >> 2;
	else if (car.last_speed < 0x800)
		car.wheel_rotation = static_cast<uint16_t>(car.last_speed * 8);
	else
	{
		const int rotation = (car.last_speed * 2 & 0xffff) + 0x3000;
		car.wheel_rotation = static_cast<uint16_t>((rotation > 0xffff) ? 0xff00 : rotation);
	}
}

void MoveCar( void )
{
	TurnAxes();
	PlaceWheels();
	MeasureWheels();
	CalculateSpeeds();
	TurnWheels();
	CalculateGravity();
	PressWheels();
	LiftCar();
	car.road_collision_z = car.collision.z;
	CollideWithOpponent();
	PlayLanding();
	if (car.ready)
	{
		Accelerate();
		Steer();
		AccelerateOnMap();
		SlowDown();
		Lean();
		CalculateTurningSpeed();
	}
	AdvanceCar();
}


/*	======================================================================================= */
/*	Controls and engine																		*/
/*	======================================================================================= */

static void Boost( int input )
{
	car.boosting = !car.button_free && !car.wreck_height && car.boost_left &&
				   (car.accelerating || (input & (DRIVE_ACCELERATE | DRIVE_BRAKE)));
	if (!car.boosting)
		return;
	if (!driving_rules.skipped && (--car.boost_unit < 0))
	{
		car.boost_unit = road.super_league ? 12 : 16;
		car.boost_left--;
	}
	car.engine = Word(car.engine * 2);
}

void ControlCar( int input )
{
	const int sides = input & (DRIVE_LEFT | DRIVE_RIGHT);
	const int pedals = input & (DRIVE_ACCELERATE | DRIVE_BRAKE);

	Random();
	car.steering = static_cast<int8_t>(car.chains);
	if (!car.touching_road)
		car.steering = 0;
	else if (!car.chains && sides)
		car.steering = (sides == DRIVE_LEFT) ? -STEERING_WHEEL : STEERING_WHEEL;
	car.button_free = !(input & DRIVE_BOOST);

	int power = 0;
	if ((HighByte(car.speed) < TOP_SPEED) && !car.chains && !car.wreck_height)
	{
		if (pedals & DRIVE_BRAKE)
		{
			power = BRAKES;
			car.accelerating = false;
		}
		else if ((pedals & DRIVE_ACCELERATE) || car.accelerating)
		{
			power = road.super_league ? 320 : 240;
			car.accelerating = true;
		}
	}
	car.engine = Word(power);
	Boost(input);
	car.pedals = pedals;
}

void UpdateEngine( void )
{
	int revs;

	if (car.touching_road)
		revs = abs(Word(car.speed & 0xfff0));
	else
		revs = car.pedals ? 0x9000 : 0;		// the wheels turn in the air
	int change = Word(((revs + 0x580) & 0xffff) >> 3);
	change = (car.revs < 192) ? 2 : Word(change - car.revs) >> 3;
	car.revs_change = Word(std::max(car.touching_road ? -0x100 : -0x20, std::min(change, 0x100)));
	Random();
}

void TurnEngine( void )
{
	car.revs = Word(std::max(car.revs + car.revs_change, 0));
}


/*	======================================================================================= */
/*	Beginning of a race																		*/
/*	======================================================================================= */

void ResetCar( void )
{
	car = PlayerCar();
	car.boost_left = road.boost;
}

// The crane carries the car from the side of the road
static void SwingToSide( void )
{
	const int side = (car.from_left ? -SIDE_OF_ROAD : SIDE_OF_ROAD) * 128;
	car.z += Times(Word(-axes.ahead_x), side) * 64;
	car.x += Times(axes.ahead_z, side) * 64;
}

void SetCarBeforeRestart( int number )
{
	while (!CranePutsCarOn(number))
		number = PreviousSection(number);
	const Section section = SectionOf(number);

	static_cast<CarMotion &>(car) = CarMotion();
	car.section = number;
	car.chains = CRANE_START;

	// In the middle of the square, just above the ground
	car.x = (road.square[number] & 0x0f) << SQUARE_BITS | 1 << (SQUARE_BITS - 1);
	car.z = (road.square[number] >> 4) << SQUARE_BITS | 1 << (SQUARE_BITS - 1);
	car.y = 0x4000000;
	car.y_angle = Word(section.angle ^ (section.backwards ? HALF_TURN : 0));
	if ((section.shape == 4) || (section.shape == 10))
		car.y_angle = Word(car.y_angle + RIGHT_ANGLE / 2);

	LookFromCar();
	MeasureFromCentre(SectionOf(PlaceOnRoad(number)));
	MoveCar();

	car.y = 0x100000;
	if (car.started)
	{
		// no drop: at a fixed height above the road
		car.y = (car.road_height[REAR] << 9) + 0x180000;
		car.chains = CRANE_START_AGAIN;
	}
	car.lift_height = Word(static_cast<uint32_t>(car.road_height[REAR]) >> 2);
	SwingToSide();
	for (int wheel = FRONT_LEFT; wheel < CAR_WHEELS; wheel++)
	{
		car.road_height[wheel] = car.wheel_height[wheel] = NO_ROAD_HEIGHT;
		car.last_depth[wheel] = 0;
	}
	LookFromCar();
}
