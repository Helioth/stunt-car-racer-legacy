/**************************************************************************

    race_values.h - What tests/reference/races keeps of each update of a race

 **************************************************************************/

#ifndef _RACE_VALUES
#define _RACE_VALUES

#include <stdio.h>
#include "../src/AmigaMath.h"
#include "../src/Damage.h"
#include "../src/Driving.h"
#include "../src/Opponent.h"
#include "../src/Race.h"

#define PICTURE_STEP	(60)			// updates between two pictures

// The random number stands for everything else: the slightest difference changes how many are drawn
static void WriteValues( char *line, size_t size )
{
	snprintf(line, size, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %u",
			 static_cast<int>(car.x), static_cast<int>(car.y), static_cast<int>(car.z), car.x_angle, car.y_angle, car.z_angle, car.last_speed,
			 opponent.section, opponent.in_section, opponent.road_x, opponent.speed,
			 race.clock[PLAYER], roll_cage.crack, roll_cage.holes_left, static_cast<unsigned>(random_state.value));
}

#endif	/* _RACE_VALUES */
