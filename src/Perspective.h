/**************************************************************************

    Perspective.h - From places on the map to points of the picture

    Same perspective as the original: positions on the screen are angles, across
    from the direction of the car and downwards from the horizon, then turned
    around the middle of the view when the car leans.

 **************************************************************************/

#ifndef _PERSPECTIVE
#define _PERSPECTIVE

#include <math.h>
#include <vector>
#include "Road.h"
#include "TrackView.h"

typedef std::vector<ViewShape> Shapes;

enum { DARK_ROAD = 1, LIGHT_ROAD = 2, YELLOW = 3, SHADOW = 5, SKY = 7, RED = 9, GROUND = 13, WHITE = 15, PIT = 0 };

class Projection
{
public:
	Projection( const ViewState &state, bool whole_pixels );
	double Angle( double x, double z, int scale = 1 ) const;		// across
	ViewPoint Point( double x, double z, double height, int scale = 1 ) const;
	ViewPoint Turn( double x, double y ) const;
	double Horizon( void ) const { return horizon; }
	void Between( double x1, double z1, double x2, double z2, double part, double *x, double *z ) const;	// on the map
	double Heading( void ) const { return whole ? 2 * floor(state.y_angle / 2) : state.y_angle; }
	double Whole( double value ) const { return whole ? floor(value) : value; }
	bool WholePixels( void ) const { return whole; }

private:
	double TurnOf( double side, double depth, double *distance ) const;
	void FromEye( double x, double z, int scale, double *side, double *depth ) const;

	const ViewState &state;
	bool whole;
	int quarter;						// of a turn, the nearest one to the direction of the car
	double eye_x, eye_z, eye_height, direction;
	double sine, cosine, horizon;
};

double Wrapped( double angle );			// between half a turn on each side

// The corners turn clockwise, or else the shape turns its back and is not drawn
void AddShape( Shapes &shapes, int colour, const std::vector<ViewPoint> &points );
void AddQuad( Shapes &shapes, int colour, const ViewPoint &a, const ViewPoint &b, const ViewPoint &c, const ViewPoint &d );
void AddStripe( Shapes &shapes, int colour, const std::vector<ViewPoint> &points );
void AddLine( Shapes &shapes, int colour, const ViewPoint &a, const ViewPoint &b );
ViewPoint Moved( const ViewPoint &p, double x, double y );

struct SectionEnd						// the end of a segment, on the left and on the right
{
	ViewPoint top[2], bottom[2];
	bool has_wall[2];					// facing us, between the last end and this one
};

struct WallColours						// from one section to the next one
{
	int even, odd, lines;
};

// Parts of the view, in RoadView.cpp and TrackView.cpp
void AddRoad( const ViewState &state, const Projection &view, Shapes &shapes );
void AddSection( const Section &section, const std::vector<SectionEnd> &ends, bool left_last, const WallColours &colours, Shapes &shapes );
void AddOpponent( const ViewState &state, const Projection &view, Shapes &shapes );

#endif	/* _PERSPECTIVE */
