/**************************************************************************

    Damage.cpp - The roll cage above the driver

 **************************************************************************/

#include <algorithm>
#include "AmigaMath.h"
#include "AmigaScreen.h"
#include "Cockpit.h"
#include "Damage.h"
#include "Driving.h"

#define FIRST_LINE			(4)
#define SMASHING_SHOCK		(0x1400)
#define UPPER_EDGE			(11)
#define UPPER_EDGE_DOWN		(12)		// where the crack goes down

RollCage roll_cage;

void ResetDamage( int holes_left )
{
	// the crack of the next race starts at the height of this one
	const int line = roll_cage.line ? roll_cage.line : FIRST_LINE;

	roll_cage = RollCage();
	roll_cage.holes_left = holes_left;
	roll_cage.line = line;
}

// The crack goes up or down at random
static int NextLine( int length )
{
	const int line = roll_cage.line;
	if (length & 1)
		return line;

	const int random = Random();
	if (!(random & 1))
		return line;
	if (random & 2)
		return (line < 5) ? line + 1 : (random & 4) ? line : line - 1;
	if (line >= 3)
		return line - 1;
	return (random & 4) ? line : line + 1;
}

static bool ExtendCrack( void )
{
	while (roll_cage.crack < roll_cage.damage)
	{
		const int length = roll_cage.crack + 1, line = NextLine(length);
		const int colour = (line > roll_cage.line) ? UPPER_EDGE_DOWN : UPPER_EDGE;

		roll_cage.line = line;
		if (length >= CRACK_COLUMNS)
			return true;
		roll_cage.crack = length;
		roll_cage.lines[length] = static_cast<uint8_t>(line);
		roll_cage.colours[length] = static_cast<uint8_t>(colour);
		if (!HoleInRollCage(length, line))
			continue;

		// over a hole, it goes on without any more shock
		roll_cage.colours[length] = AMIGA_TRANSPARENT;
		if (++roll_cage.damage > 0xff)
		{
			roll_cage.damage = 0;
			return true;
		}
		std::fill(car.damage, car.damage + CAR_WHEELS, static_cast<uint8_t>(roll_cage.damage));
	}
	return false;
}

static void Creak( void )
{
	const int volume = (std::max(car.shock >> 8, 7) * 4) & 0xff;
	PlayCarSound(SOUND_CREAK, std::min(volume, 64));
	car.damaged = false;
}

bool UpdateDamage( void )
{
	bool wrecked = false;

	if (car.damaged)
	{
		const int front = (car.damage[FRONT_LEFT] + car.damage[FRONT_RIGHT]) >> 1;
		roll_cage.damage = (front + car.damage[REAR]) >> 1;
		wrecked = ExtendCrack();
	}

	if (roll_cage.smash)
	{
		const bool smashed_now = (roll_cage.smash-- == SMASH_UPDATES);
		if (smashed_now)
			CoverCrack();
		if (smashed_now || car.damaged)
			Creak();
	}
	else if (car.damaged && (car.shock >= SMASHING_SHOCK) && roll_cage.holes_left)
	{
		roll_cage.holes_left--;
		roll_cage.smash = SMASH_UPDATES;
		CoverCrack();
		PlayCarSound(SOUND_SMASH, 64);
		car.damaged = false;
	}
	else if (car.damaged)
		Creak();
	return wrecked;
}
