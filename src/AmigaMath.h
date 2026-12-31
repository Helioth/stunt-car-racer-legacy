/**************************************************************************

    AmigaMath.h - The arithmetic of the original: 16-bit words, tables of sines
                  and directions, random numbers

    The movement of the cars is only the same as on the Amiga when each value is
    cut at the same bit, so the functions below keep what the 68000 kept.

 **************************************************************************/

#ifndef _AMIGA_MATH
#define _AMIGA_MATH

#include <stdint.h>

#define RIGHT_ANGLE		(0x4000)		// 65536 units per turn
#define HALF_TURN		(0x8000)

inline int Word( int value )			{ return static_cast<int16_t>(value); }
inline int HighByte( int word )			{ return static_cast<int8_t>(word >> 8); }
inline int LowByte( int word )			{ return word & 0xff; }

// factor: a fraction of 32768, as given by Sine and Cosine
inline int Times( int value, int factor )	{ return Word((value * factor) >> 15); }

// parts: out of 256
inline int Parts( int value, int parts )	{ return Word((value * parts) >> 8); }

// What the speeds were made for lasted a little more than an update
inline int PerUpdate( int value )			{ return Parts(value, 238); }

int Sine( int angle );					// -32767 to 32767
int Cosine( int angle );

// Direction (from the z axis, clockwise) and distance of a point
void ToPolar( int x, int z, int *angle, int *distance );

// 0 to 255.  The numbers go on from one race to the next one
int Random( void );
void StartRandom( void );
void KeepRandom( void );

struct RandomState
{
	uint32_t value;
	uint8_t next;
};
extern RandomState random_state;

#endif	/* _AMIGA_MATH */
