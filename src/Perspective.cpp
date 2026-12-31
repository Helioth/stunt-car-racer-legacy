/**************************************************************************

    Perspective.cpp - From places on the map to points of the picture

 **************************************************************************/

#include <math.h>
#include "AmigaMath.h"
#include "Cockpit.h"
#include "Perspective.h"

double Wrapped( double angle )
{
	return angle - VIEW_UNITS_PER_TURN * floor(angle / VIEW_UNITS_PER_TURN + 0.5);
}

// Seen from the nearest quarter of a turn
static void TurnQuarters( int quarters, double *x, double *z )
{
	const double old_x = *x, old_z = *z;

	switch (quarters)
	{
	case 1: *x = -old_z; *z = old_x; break;
	case 2: *x = -old_x; *z = -old_z; break;
	case 3: *x = old_z; *z = -old_x; break;
	}
}

// Rounded along the axes of the map which are the nearest to the direction of the car
void Projection::Between( double x1, double z1, double x2, double z2, double part, double *x, double *z ) const
{
	double across = x2 - x1, ahead = z2 - z1;

	TurnQuarters(quarter, &across, &ahead);
	across = Whole(across * part);
	ahead = Whole(ahead * part);
	TurnQuarters((4 - quarter) & 3, &across, &ahead);
	*x = x1 + across;
	*z = z1 + ahead;
}

// With whole pixels, everything is rounded at the same steps as in the original
Projection::Projection( const ViewState &s, bool whole_pixels ) : state(s), whole(whole_pixels)
{
	const double lean = s.z_angle * (2 * M_PI / VIEW_UNITS_PER_TURN);

	quarter = 0;
	direction = s.y_angle;
	eye_x = s.x;
	eye_z = s.z;
	eye_height = s.height;
	sine = sin(lean);
	cosine = cos(lean);
	if (whole)
	{
		const int angle = static_cast<int>(s.y_angle) + RIGHT_ANGLE / 2;
		quarter = (angle >> 14) & 3;
		direction = (angle & (RIGHT_ANGLE - 2)) - RIGHT_ANGLE / 2;
		TurnQuarters(quarter, &eye_x, &eye_z);
		eye_x = floor(eye_x);
		eye_z = floor(eye_z);
		eye_height = s.whole_height;
		sine = Sine(static_cast<int>(s.z_angle)) / 32768.0;
		cosine = Cosine(static_cast<int>(s.z_angle)) / 32768.0;
	}
	horizon = -Whole(-Wrapped(s.x_angle) / 8);
}

// scale: the original divides what is far away by two
void Projection::FromEye( double x, double z, int scale, double *side, double *depth ) const
{
	TurnQuarters(quarter, &x, &z);
	*side = Whole(x / scale) + Whole(-eye_x / scale);
	*depth = Whole(z / scale) + Whole(-eye_z / scale);
}

// The direction of a point and its distance
double Projection::TurnOf( double side, double depth, double *distance ) const
{
	if (whole)
	{
		int angle, length;
		ToPolar(static_cast<int>(side), static_cast<int>(depth), &angle, &length);
		*distance = length;
		return angle;
	}
	*distance = hypot(side, depth);
	return atan2(side, depth) * (VIEW_UNITS_PER_TURN / (2 * M_PI));
}

double Projection::Angle( double x, double z, int scale ) const
{
	double side, depth, distance;

	FromEye(x, z, scale, &side, &depth);
	return Whole(Wrapped(TurnOf(side, depth, &distance) - direction) / 8);
}

ViewPoint Projection::Turn( double x, double y ) const
{
	ViewPoint p;
	p.x = Whole((Whole(x * cosine) + Whole(y * sine)) / 4) + VIEW_WIDTH / 2;
	p.y = Whole((Whole(y * cosine) - Whole(x * sine)) / 4) + VIEW_HEIGHT / 2;
	return p;
}

ViewPoint Projection::Point( double x, double z, double height, int scale ) const
{
	double side, depth, distance, unused;

	FromEye(x, z, scale, &side, &depth);
	TurnOf(side, depth, &distance);
	const double down = TurnOf(Whole((eye_height - height) / (4 * scale)), distance, &unused);
	return Turn(Angle(x, z, scale), Whole((down + Wrapped(state.x_angle)) / 8));
}


/*	======================================================================================= */
/*	Shapes																					*/
/*	======================================================================================= */

static void AddPoints( Shapes &shapes, ViewShapeKind kind, int colour, const ViewPoint points[], size_t count )
{
	shapes.push_back(ViewShape());
	shapes.back().kind = kind;
	shapes.back().colour = colour;
	shapes.back().points.assign(points, points + count);
}

void AddShape( Shapes &shapes, int colour, const std::vector<ViewPoint> &points )
{
	double area = 0.0;

	for (size_t i = 0; i < points.size(); i++)
	{
		const ViewPoint &p = points[i], &q = points[(i + 1) % points.size()];
		area += p.x * q.y - q.x * p.y;
	}
	if (area > 0.0)
		AddPoints(shapes, VIEW_SHAPE, colour, &points[0], points.size());
}

void AddQuad( Shapes &shapes, int colour, const ViewPoint &a, const ViewPoint &b, const ViewPoint &c, const ViewPoint &d )
{
	const ViewPoint points[4] = { a, b, c, d };
	AddShape(shapes, colour, std::vector<ViewPoint>(points, points + 4));
}

void AddStripe( Shapes &shapes, int colour, const std::vector<ViewPoint> &points )
{
	AddPoints(shapes, VIEW_STRIPE, colour, &points[0], points.size());
}

void AddLine( Shapes &shapes, int colour, const ViewPoint &a, const ViewPoint &b )
{
	const ViewPoint points[2] = { a, b };
	AddPoints(shapes, VIEW_LINE, colour, points, 2);
}

ViewPoint Moved( const ViewPoint &p, double x, double y )
{
	const ViewPoint moved = { p.x + x, p.y + y };
	return moved;
}
