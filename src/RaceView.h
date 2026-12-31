/**************************************************************************

    RaceView.h - The view of the driver during a race: the car is calculated
                 about 7 times per second, the pictures in between are worked out

 **************************************************************************/

#ifndef _RACE_VIEW
#define _RACE_VIEW

#include "TrackView.h"

// After each update of the cars.  The first one after a reset stands still
void ResetRaceView( void );
void UpdateRaceView( void );

// tick_part: 0 to 1, time since the last update
void GetRaceView( float tick_part, ViewState *state );
void DrawRaceView( float tick_part, const AmigaColour palette[] );

// With the pixels of the Amiga, as it is now, behind the cockpit which is already on the canvas
void PaintRaceView( AmigaScreen &canvas );

// What the Amiga has to draw for it
DrawingWork CountRaceView( void );

// State in between two others
void MixViews( const ViewState &from, const ViewState &to, double part, ViewState *state );

#endif	/* _RACE_VIEW */
