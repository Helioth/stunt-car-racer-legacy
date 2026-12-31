/**************************************************************************

    Pace.h - How long the updates of a race last

    The stop watch of the original counts 13 hundredths of a second per update,
    but an Amiga 500 is rarely that fast: the more there is to draw, the longer
    an update takes, and the race slows down with it.  A race has the same pace
    here: what the Amiga would have to draw is counted at each update.

 **************************************************************************/

#ifndef _PACE
#define _PACE

#define AMIGA_PICTURES_PER_SECOND	(49.92)		// of its screen, whatever the race does

// In seconds
struct UpdateTimes
{
	double length;
	double silence, crane;	// when the crane takes the car: all the sounds stop, then the car is under it.  Otherwise 0
};

class RacePace
{
public:
	// dust: the clouds beside the road slow the race down, up to three times, as on the Amiga
	explicit RacePace( bool dust );
	UpdateTimes NextUpdate( void );		// after an update and its view

private:
	double Draw( double time );

	const bool dust;

	// In pictures of the screen of the Amiga
	double work;			// to calculate and to draw the last update
	double started;			// when, after a picture of the screen has begun
	double length;			// of the last update, without the jolts
	bool hanging;
};

#endif	/* _PACE */
