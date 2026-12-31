/**************************************************************************

    arithmetic.cpp - Do the tables of AmigaMath give what the original gives?

    A value which is wrong by one only shows once in millions of updates of a
    race, so everything is calculated here, and added up.  The sums come from
    the routines of the original.

 **************************************************************************/

#include <stdio.h>
#include "../src/AmigaMath.h"

#define SINES		(3315597312u)
#define POINTS		(741583058u)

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

int main( void )
{
	const bool sines = (AllSines() == SINES), points = (MillionPoints() == POINTS);

	printf("%-14s %s\n", "sines", sines ? "good" : "FAILED");
	printf("%-14s %s\n", "distances", points ? "good" : "FAILED");
	return (sines && points) ? 0 : 1;
}
