/**************************************************************************

    Opponent.h - The opponent's car

    It follows the road at a given speed, but its three wheels go up and down on
    the road like those of the player.

 **************************************************************************/

#ifndef _OPPONENT
#define _OPPONENT

#include <stdint.h>
#include "Road.h"

#define OPPONENTS		(11)

enum OpponentWheel { OPP_REAR_LEFT, OPP_REAR_RIGHT, OPP_FRONT, OPP_WHEELS };

struct OpponentCar
{
	int driver;							// 0 to 10: his habits
	int number;							// the same, or 0 and 1 for the two opponents of several people
	bool racing;						// false: the player is alone

	int section;
	int16_t in_section;					// 0x100 per segment
	uint8_t in_section_part;
	uint8_t road_x;						// 0 to 255 across the road
	uint8_t aimed_x;
	int16_t speed, engine;
	bool touching_road;
	bool speed_reached;

	int16_t height[OPP_WHEELS], road_height[OPP_WHEELS], fall_speed[OPP_WHEELS];
	int16_t last_depth[OPP_WHEELS];
	bool in_the_air;					// all the wheels, one unit above the road at least
	int half_width;						// between its rear wheels, seen from above
	bool on_steep_road;					// no shadow

	// Zigzags in front of the player
	int zigzag, zigzag_phase;
	int8_t zigzag_side;
	int left_wheel_shift;				// along the road
	bool was_curve, was_other_way;		// the last section

	// Compared with the player's car
	int16_t distance_along;				// 32 per segment, wrong when the start of the loop is in between
	int distance;
	bool behind, close;
	int gap;							// across the road
	bool player_on_right;
	bool collided, was_colliding;
	int collision_delay, over_delay;
};
extern OpponentCar opponent;

void ResetOpponent( int driver, int number, bool racing );
void DropOpponent( void );				// on the road, at the start of the race
void MoveOpponent( bool player_on_road );
void CollideWithOpponent( void );
bool PlayerIsWinning( int players_lap, int opponents_lap );

// Where its wheels are, on the map
struct OpponentPlace
{
	int x, z, road_height;
};
// Rear left, rear right, front left, front right.  view_angle: of the player's car, because
// everything is rounded along the axes of the map which are the nearest to what it looks at
void PlaceOpponentsWheels( int view_angle, OpponentPlace places[4] );

#endif	/* _OPPONENT */
