/**************************************************************************

    AmigaMath.cpp - The arithmetic of the original

 **************************************************************************/

#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include "AmigaMath.h"

#define SINE_STEPS		(256)			// for a right angle, 64 angles in between
#define RATIO_STEPS		(2048)

struct Tables
{
	uint16_t cosine[SINE_STEPS + 2];	// for a right angle, from 65535 down to 0
	uint16_t direction[RATIO_STEPS];	// angle whose tangent is the ratio
	uint16_t distance[RATIO_STEPS];		// what the short side adds to the long one

	Tables()
	{
		for (int i = 0; i <= SINE_STEPS; i++)
			cosine[i] = static_cast<uint16_t>(std::min(65535.0, 65536.0 * cos(i * M_PI / (2 * SINE_STEPS))));
		cosine[SINE_STEPS + 1] = 0;
		for (int i = 0; i < RATIO_STEPS; i++)
		{
			const double ratio = static_cast<double>(i) / RATIO_STEPS;
			direction[i] = static_cast<uint16_t>(atan(ratio) * HALF_TURN / M_PI + 0.5);
			distance[i] = i ? static_cast<uint16_t>(65536.0 * (sqrt(1.0 + ratio * ratio) - 1.0) / ratio + 0.5005) : 0;
		}
		distance[1705]++;		// the only value which the original has not rounded to the nearest one
	}
};
static const Tables tables;

// from_end: 0 at the angle where the cosine is 1
static int QuarterWave( int from_end )
{
	const int i = from_end >> 6;
	const int slope = tables.cosine[i] - tables.cosine[i + 1];
	return (tables.cosine[i] - ((slope * ((from_end & 63) << 10)) >> 16)) >> 1;
}

int Sine( int angle )
{
	const int part = angle & (RIGHT_ANGLE - 1);
	const int value = QuarterWave((angle & RIGHT_ANGLE) ? part : RIGHT_ANGLE - part);
	return (angle & HALF_TURN) ? -value : value;
}

int Cosine( int angle )
{
	const int part = angle & (RIGHT_ANGLE - 1);
	const int value = QuarterWave((angle & RIGHT_ANGLE) ? RIGHT_ANGLE - part : part);
	return ((angle ^ (angle * 2)) & HALF_TURN) ? -value : value;
}

void ToPolar( int x, int z, int *angle, int *distance )
{
	const int across = abs(Word(x)), along = abs(Word(z));
	const int longest = std::max(across, along), shortest = std::min(across, along);
	const bool opposite = (Word(x) ^ Word(z)) < 0;
	int ratio, a;

	if (across == along)
	{
		ratio = 0xffff;
		a = RIGHT_ANGLE / 2;
	}
	else
	{
		ratio = (shortest << 16) / longest;
		a = tables.direction[ratio >> 5];
	}
	if (across > along)
		a = (opposite ? a : -a) + (Word(x) < 0 ? -RIGHT_ANGLE : RIGHT_ANGLE);
	else
		a = (opposite ? -a : a) + (Word(z) < 0 ? HALF_TURN : 0);
	*angle = Word(a);
	*distance = Word(((tables.distance[ratio >> 5] * shortest) >> 16) + longest);
}


/*	======================================================================================= */
/*	Random numbers																			*/
/*	======================================================================================= */

RandomState random_state = { 0x3b3b1e3b, 0x3b };
static RandomState kept = { 0x3b3b1e49, 0x3b };

int Random( void )
{
	const uint32_t v = random_state.value;
	const uint8_t drawn = static_cast<uint8_t>(((v & 0xffff) >> 4) ^ (v >> 17));
	random_state.value = (v << 8) | random_state.next;
	random_state.next = drawn;
	return drawn;
}

void StartRandom( void )
{
	random_state = kept;
	random_state.value = (random_state.value & 0xffffff00) | 0x3b;
}

void KeepRandom( void )
{
	// the first byte is kept with the same address as the second one
	kept.value = (random_state.value & 0xff00ffff) | (random_state.next << 16);
	kept.next = random_state.next;
}
