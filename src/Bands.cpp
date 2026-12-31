/**************************************************************************

    Bands.cpp - Cuts a shape of the view into bands

    The bands go from the height of one point, or of one crossing between two
    edges, to the next one.  Between two such heights the edges do not meet.

 **************************************************************************/

#include <algorithm>
#include "Bands.h"
#include "Cockpit.h"

#define OUTSIDE			(4.0)		// around the view, never seen
#define SMALLEST_BAND	(1e-6)

struct Side
{
	double top, bottom;
	double x, slope;			// at the top, then for each line
	int turn;					// 1: goes up, what is on its right is inside

	double At( double y ) const		{ return x + (y - top) * slope; }
};

struct Crossing
{
	double top, bottom;			// where it crosses the band
	int turn;

	bool operator<( const Crossing &other ) const	{ return top + bottom < other.top + other.bottom; }
};

static void FindSides( const std::vector<ViewPoint> &outline, std::vector<Side> *sides )
{
	for (size_t i = 0; i < outline.size(); i++)
	{
		const ViewPoint &from = outline[i], &to = outline[(i + 1) % outline.size()];
		if (from.y == to.y)
			continue;
		const bool up = (to.y < from.y);
		const ViewPoint &top = up ? to : from, &bottom = up ? from : to;
		const Side side = { top.y, bottom.y, top.x, (bottom.x - top.x) / (bottom.y - top.y), up ? 1 : -1 };
		sides->push_back(side);
	}
}

static void FindHeights( const std::vector<Side> &sides, std::vector<double> *heights )
{
	heights->push_back(-OUTSIDE);
	heights->push_back(VIEW_HEIGHT + OUTSIDE);
	for (size_t i = 0; i < sides.size(); i++)
	{
		const Side &a = sides[i];
		heights->push_back(a.top);
		heights->push_back(a.bottom);
		for (size_t j = 0; j < i; j++)
		{
			const Side &b = sides[j];
			const double top = std::max(a.top, b.top), bottom = std::min(a.bottom, b.bottom);
			if (top >= bottom)
				continue;
			const double above = a.At(top) - b.At(top), below = a.At(bottom) - b.At(bottom);
			if (above * below < 0.0)
				heights->push_back(top + (bottom - top) * above / (above - below));
		}
	}
	std::sort(heights->begin(), heights->end());
}

static void AddBands( const std::vector<Side> &sides, double top, double bottom, std::vector<ViewBand> *bands )
{
	std::vector<Crossing> crossings;
	const double middle = (top + bottom) / 2;

	for (size_t i = 0; i < sides.size(); i++)
		if ((sides[i].top < middle) && (sides[i].bottom > middle))
		{
			const Crossing crossing = { sides[i].At(top), sides[i].At(bottom), sides[i].turn };
			crossings.push_back(crossing);
		}
	std::sort(crossings.begin(), crossings.end());

	int turns = 0;
	size_t left = 0;
	for (size_t i = 0; i < crossings.size(); i++)
	{
		if (turns <= 0)
			left = i;
		const bool inside = (turns > 0);
		turns += crossings[i].turn;
		if (inside && (turns <= 0))
		{
			const ViewBand band = { top, bottom, crossings[left].top, crossings[i].top, crossings[left].bottom, crossings[i].bottom };
			bands->push_back(band);
		}
	}
}

void CutIntoBands( const std::vector<ViewPoint> &outline, std::vector<ViewBand> *bands )
{
	std::vector<Side> sides;
	std::vector<double> heights;

	bands->clear();
	FindSides(outline, &sides);
	FindHeights(sides, &heights);
	for (size_t i = 0; i + 1 < heights.size(); i++)
		if ((heights[i] >= -OUTSIDE) && (heights[i + 1] <= VIEW_HEIGHT + OUTSIDE) && (heights[i + 1] - heights[i] > SMALLEST_BAND))
			AddBands(sides, heights[i], heights[i + 1], bands);
}
