/**************************************************************************

    Driving.h - The player's car: engine, steering, wheels on the road, damage,
                crane

    One update every 13 hundredths of a second.  All the values are those of the
    original, to the last bit: the order of the calculations matters.

 **************************************************************************/

#ifndef _DRIVING
#define _DRIVING

#include <stdint.h>
#include "Road.h"

// What the player asks for
#define DRIVE_ACCELERATE	(0x01)
#define DRIVE_BRAKE			(0x02)
#define DRIVE_LEFT			(0x04)
#define DRIVE_RIGHT			(0x08)
#define DRIVE_BOOST			(0x10)

enum CarWheel { FRONT_LEFT, FRONT_RIGHT, REAR, CAR_WHEELS };

struct Vector16
{
	int16_t x, y, z;
};

// Cleared each time the crane takes the car
struct CarMotion
{
	int32_t x, y, z;					// 0x800000 per square of the map
	int16_t x_angle, y_angle, z_angle;
	int16_t z_angle_in_view;			// the picture leans one update later
	int road_level;						// the height again, in the units of the road

	Vector16 world_speed, rotation_speed;
	Vector16 world_acceleration, rotation_acceleration;
	int16_t wheel_x[CAR_WHEELS], wheel_z[CAR_WHEELS];
	Vector16 gravity;
	int16_t last_depth[CAR_WHEELS];		// of the wheels in the road, negative above it
	int16_t pressed[CAR_WHEELS];		// the same with the shock of the landing
	int16_t pitch_push, roll_push;
	int16_t engine;						// acceleration
	int16_t speed, side_speed;			// along and across the car
	Vector16 acceleration;
	int16_t pressed_average;
	Vector16 turning_speed;				// rotation once the car leans
	Vector16 collision;					// acceleration given by the road
	int16_t road_collision_z;
	Vector16 car_collision;				// the same, given by the opponent
	int16_t road_angle;					// direction of the road under the car
	int16_t last_speed;					// without its sign
};

struct PlayerCar : CarMotion
{
	// Place on the road
	RoadViewer viewer;
	int section;
	int16_t in_section;					// from its start, 0x100 per segment
	int16_t along_shape;				// from the start of the shape
	int16_t road_x;						// 0 to ROAD_WIDTH_UNITS on the road
	int16_t from_centre;
	uint8_t rear_road_x;				// 0 to 255, for the opponent

	int32_t road_height[CAR_WHEELS], wheel_height[CAR_WHEELS];
	int32_t depth[CAR_WHEELS];			// before the limits of last_depth
	uint8_t off_road_wheels;			// one bit per wheel, the last one on the left
	uint8_t edge_side;					// 0x80 or 0x40: a wheel slides over an edge
	bool touching_road;
	bool off_track;						// more than half a road away from it
	bool leaves_track;					// during this update
	bool no_road_near;					// no road in this square of the map nor in the next one
	bool far_from_track;				// this has happened since the crane
	bool flat_only;						// the car cannot lean any more
	int wait_for_crane;
	int restart_section;

	// Controls
	int8_t steering;
	bool accelerating, boosting;
	bool button_free;					// boost not asked for
	int pedals;
	int boost_left, boost_unit;
	uint16_t wheel_rotation;			// speed of the wheels
	int16_t revs, revs_change;

	// Damage
	uint8_t damage[CAR_WHEELS];
	uint16_t shock;						// the strongest one of this update
	uint8_t shocks_in_a_row;
	bool damaged;						// during this update
	int landed_wheels, landing_delay;
	int wreck_height;					// a wreck lies lower
	bool ready;							// the race has started

	// Crane
	uint8_t chains;						// 0: the car does not hang from it
	bool started;						// the car has been dropped once
	bool from_left;
	int16_t swing;
	int16_t lift_height;
	int prompt;							// see CranePrompt
};
extern PlayerCar car;

enum CranePrompt { CRANE_SAYS_NOTHING, CRANE_DROP_START, CRANE_PRESS_FIRE };

struct DrivingRules
{
	bool practice;
	bool skipped;						// the countdowns wait during this update
};
extern DrivingRules driving_rules;

void ResetCar( void );
void SetCarBeforeRestart( int section );	// hangs the car above the road
void ControlCar( int input );
void MoveCar( void );
void UpdateEngine( void );
void TurnEngine( void );					// 50 times per second
bool FindRoadUnderCar( void );				// false: there is no road near the car

// Sounds: given to the program which plays them.  Volume: 0 to 64; period: 0 for the usual one
enum CarSound
{
	SOUND_SILENCE, SOUND_WRECK, SOUND_HIT_CAR, SOUND_GROUNDED, SOUND_CREAK, SOUND_SMASH, SOUND_OFF_ROAD,
	SOUND_ENGINE,						// goes on until the silence
	SOUND_CHIME							// a key has been chosen
};
extern void (*car_sound_player)( CarSound sound, int volume, int period );
void PlayCarSound( CarSound sound, int volume, int period = 0 );

#endif	/* _DRIVING */
