/**************************************************************************

    Cockpit.h - The car around the player: roll cage, engine, wheels, speed
                bar, damage, sparks, dust and chains, as the original draws them

 **************************************************************************/

#ifndef _COCKPIT
#define _COCKPIT

#include "AmigaScreen.h"

// The view of the track inside the picture
#define VIEW_X			(32)
#define VIEW_Y			(16)
#define VIEW_WIDTH		(256)
#define VIEW_HEIGHT		(128)

bool LoadCockpit( const std::string &pictures );
bool HoleInRollCage( int column, int line );	// column of the crack
void CoverCrack( void );

void ResetCockpit( void );
void ClearSparks( void );
void UpdateCockpit( void );				// after each move of the cars
void TurnCockpitWheels( void );			// 50 times per second

// Everything except what the race display writes, and the outside of the front wheels.
// tick_part: how far the picture is between two updates, 0 to 1
void DrawCockpit( AmigaScreen &canvas, float tick_part );

// The outside of the front wheels, over the rest.  On the Amiga these are the sprites, which
// turn at each picture of the screen while everything else waits for the next update
void DrawWheelSprites( AmigaScreen &canvas, float tick_part );

// Rows of pixels of the clouds of dust, see Pace.h
int CountDustRows( void );

// For the tests: vertical positions of the wheels, their picture
struct CockpitWheels
{
	int left_y, right_y, picture;
};
CockpitWheels WheelsOnScreen( void );

#endif	/* _COCKPIT */
