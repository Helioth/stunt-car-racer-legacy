/**************************************************************************

    arithmetic.cpp - Do the tables of AmigaMath, and the speed bar, give what
                     the original gives?

    A value which is wrong by one only shows once in millions of updates of a
    race, so everything is calculated here, and added up.  The sums come from
    the routines of the original.

 **************************************************************************/

#include <stdio.h>
#include "../src/AmigaMath.h"
#include "../src/Race.h"

#define SINES			(3315597312u)
#define POINTS			(741583058u)
#define SPEED_BARS		(2772282543u)
#define FAST_REVERSE	(-0x6f00)		// below, the bar of the original fills up: here it stays empty

static uint32_t Add( uint32_t sum, int value )
{
	return sum * 31 + (value & 0xffff);
}

static uint32_t AllSines( void )
{
	uint32_t sum = 0;
	for (int angle = 0; angle < 65536; angle++)
		sum = Add(Add(sum, Sine(Word(angle))), Cosine(Word(angle)));
	return sum;
}

static int Coordinate( uint32_t *seed )
{
	*seed = *seed * 1664525 + 1013904223;
	return Word(*seed >> 16) / 2;
}

static uint32_t MillionPoints( void )
{
	uint32_t sum = 0, seed = 1;
	for (int i = 0; i < 1000000; i++)
	{
		const int x = Coordinate(&seed), z = Coordinate(&seed);
		int angle, distance;
		ToPolar(x, z, &angle, &distance);
		sum = Add(Add(sum, angle), distance);
	}
	return sum;
}

// With the speeds after the end of the dial, where it starts again from the left
static uint32_t AllSpeedBars( void )
{
	uint32_t sum = 0;
	for (int speed = FAST_REVERSE; speed < 32768; speed++)
		sum = Add(sum, SpeedBar(speed));
	return sum;
}

static bool EmptyInReverse( void )
{
	for (int speed = -32768; speed < 0; speed++)
		if (SpeedBar(speed))
			return false;
	return true;
}

int main( void )
{
	const bool sines = (AllSines() == SINES), points = (MillionPoints() == POINTS);
	const bool bars = (AllSpeedBars() == SPEED_BARS) && EmptyInReverse();

	printf("%-14s %s\n", "sines", sines ? "good" : "FAILED");
	printf("%-14s %s\n", "distances", points ? "good" : "FAILED");
	printf("%-14s %s\n", "speed bar", bars ? "good" : "FAILED");
	return (sines && points && bars) ? 0 : 1;
}
