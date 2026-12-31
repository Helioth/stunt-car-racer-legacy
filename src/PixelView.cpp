/**************************************************************************

    PixelView.cpp - Paints the view with the pixels of the Amiga

    The lines are cut into rows in the same way as in the original, to the pixel.

 **************************************************************************/

#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include "Cockpit.h"
#include "TrackView.h"

#define SKY_AND_GROUND		(2)			// the first shapes of each view

struct PixelPoint
{
	int x, y;
};

static PixelPoint PixelOf( const ViewPoint &p )
{
	const PixelPoint pixel = { static_cast<int>(floor(p.x)), static_cast<int>(floor(p.y)) };
	return pixel;
}

static void PaintPixel( AmigaScreen &canvas, int x, int y, int colour )
{
	if ((x >= 0) && (x < VIEW_WIDTH) && (y >= 0) && (y < VIEW_HEIGHT))
		canvas.Plot(VIEW_X + x, VIEW_Y + y, colour);
}

// How far is it from one end of a line, when a part of the other side is known?  The original
// first divides the shortest length by the longest one, and loses what is after 16 bits
static int Along( int from, int to, int part, int whole )
{
	const long long length = abs(to - from), sides = abs(whole);
	long long step = abs(part);

	if (length < sides)
		step = ((length << 16) / sides * step) >> 16;
	else if (length > sides)
		step = (step >= sides) ? length : ((step << 16) / sides * length) >> 16;
	return static_cast<int>((to < from) ? from - step : from + step);
}

// Brings the point p of the line p-q to the border of the view
static void ClipHeight( PixelPoint &p, const PixelPoint &q )
{
	const int border = (p.y < 0) ? 0 : VIEW_HEIGHT;
	if ((p.y >= 0) && (p.y <= VIEW_HEIGHT))
		return;
	p.x = Along(p.x, q.x, border - p.y, q.y - p.y);
	p.y = border;
}

static void ClipWidth( PixelPoint &p, const PixelPoint &q )
{
	const int border = (p.x < 0) ? 0 : VIEW_WIDTH;
	if ((p.x >= 0) && (p.x <= VIEW_WIDTH))
		return;
	p.y = Along(p.y, q.y, border - p.x, q.x - p.x);
	p.x = border;
}

// A line cut into rows, from the bottom to the top
struct PixelEdge
{
	PixelEdge( const ViewPoint &a, const ViewPoint &b );
	int first, last;			// rows
	int x[VIEW_HEIGHT];			// where the line crosses each row
	PixelPoint bottom, top;		// ends of the part which is in the view
};

PixelEdge::PixelEdge( const ViewPoint &a, const ViewPoint &b )
{
	bottom = PixelOf(a);
	top = PixelOf(b);
	if (bottom.y < top.y)
		std::swap(bottom, top);
	first = last = (top.y >= VIEW_HEIGHT) ? VIEW_HEIGHT : 0;
	if ((top.y >= VIEW_HEIGHT) || (bottom.y < 0))
		return;
	ClipHeight(bottom, top);
	ClipHeight(top, bottom);
	first = top.y;
	last = bottom.y;

	// what is beside the view goes along its border
	const PixelPoint low = bottom, high = top;
	if ((std::max(low.x, high.x) < 0) || (std::min(low.x, high.x) >= VIEW_WIDTH))
	{
		bottom.x = top.x = (low.x < 0) ? 0 : VIEW_WIDTH;
		std::fill(x + first, x + last, top.x);
		return;
	}
	ClipWidth(bottom, high);
	ClipWidth(top, bottom);
	for (int y = bottom.y; y < last; y++)
		x[y] = bottom.x;
	for (int y = first; y < top.y; y++)
		x[y] = top.x;

	const int across = abs(top.x - bottom.x), up = bottom.y - top.y, step = (top.x < bottom.x) ? -1 : 1;
	const int longest = std::max(across, up);
	int error = -(longest / 2) - 1, column = bottom.x, y = bottom.y;
	for (int i = 0; i < longest; i++)
	{
		if (across >= up)
		{
			column += step;
			error += up;
			if (error >= 0)
				x[--y] = column;
		}
		else
		{
			x[--y] = column;
			error += across;
			if (error >= 0)
				column += step;
		}
		if (error >= 0)
			error -= longest;
	}
}

// The line ends one row above its edge.  It goes on to the left when it reaches column 0
static int RowEnd( const PixelEdge &edge, int y )
{
	const int end = (y < edge.first) ? edge.top.x : edge.x[y];
	return end ? end : -1;
}

// On each row the line goes as far as the edge, then one pixel aside to start the next row
static void PaintLine( AmigaScreen &canvas, const ViewPoint &a, const ViewPoint &b, int colour )
{
	const PixelEdge edge(a, b);
	if (edge.first >= VIEW_HEIGHT)
		return;
	const int step = (edge.bottom.x < edge.top.x) ? 1 : -1;
	int column = edge.bottom.x, y = edge.last - 1;

	// nothing is drawn along the borders of the view
	if ((column == 0) || (column == VIEW_WIDTH))
	{
		while ((y >= edge.first) && (edge.x[y] == column))
			y--;
		if ((y < edge.first) && (edge.top.x == column))
			return;
		column = std::min(column, VIEW_WIDTH - 1);
	}

	while ((y >= 0) && (column >= 0) && (column < VIEW_WIDTH))
	{
		PaintPixel(canvas, column, y, colour);
		if (column == RowEnd(edge, y))
		{
			if (y-- < edge.first)
				return;
			if ((y >= 0) && (column == RowEnd(edge, y)))
				continue;
		}
		column += step;
	}
}

static void PaintRow( AmigaScreen &canvas, int y, int left, int right, int colour )
{
	for (int x = left; x < right; x++)
		PaintPixel(canvas, x, y, colour);
}

static void Slice( const ViewShape &shape, std::vector<PixelEdge> *edges )
{
	for (size_t i = 0; i < shape.points.size(); i++)
		edges->push_back(PixelEdge(shape.points[i], shape.points[(i + 1) % shape.points.size()]));
}

// The whole width of a shape on each row
static void FindRows( const ViewShape &shape, int left[VIEW_HEIGHT], int right[VIEW_HEIGHT] )
{
	std::vector<PixelEdge> edges;

	Slice(shape, &edges);
	std::fill(left, left + VIEW_HEIGHT, VIEW_WIDTH);
	std::fill(right, right + VIEW_HEIGHT, 0);
	for (size_t i = 0; i < edges.size(); i++)
		for (int y = edges[i].first; y < edges[i].last; y++)
		{
			left[y] = std::min(left[y], edges[i].x[y]);
			right[y] = std::max(right[y], edges[i].x[y]);
		}
}

static void PaintShape( AmigaScreen &canvas, const ViewShape &shape )
{
	int left[VIEW_HEIGHT], right[VIEW_HEIGHT];

	FindRows(shape, left, right);
	for (int y = 0; y < VIEW_HEIGHT; y++)
		PaintRow(canvas, y, left[y], right[y], shape.colour);
}


/*	======================================================================================= */
/*	Parts of the road																		*/
/*	======================================================================================= */

// A part of the road may bend so much that some of it hides the rest: only the rows where the
// left edges are really on the left are painted.  It is painted upwards from each of its lowest
// points, between the edges which start there
class StripePainter
{
public:
	StripePainter( AmigaScreen &canvas, const ViewShape &shape );
	void Paint( void );

private:
	struct LowPoint { int y, left, right; bool used; };		// the edges on each side of it
	void FindLowPoints( const ViewShape &shape );
	int NextLowPoint( int left, int right );
	bool PaintBetween( int left, int right, int y );
	int Next( int edge, int step ) const { return (edge + step + static_cast<int>(edges.size())) % static_cast<int>(edges.size()); }

	AmigaScreen &canvas;
	const int colour;
	std::vector<PixelEdge> edges;
	std::vector<LowPoint> low_points;
};

StripePainter::StripePainter( AmigaScreen &screen, const ViewShape &shape ) : canvas(screen), colour(shape.colour)
{
	Slice(shape, &edges);
	FindLowPoints(shape);
}

// Where the outline, clockwise, goes down and then up
void StripePainter::FindLowPoints( const ViewShape &shape )
{
	const int count = static_cast<int>(edges.size());
	const bool starts_up = (floor(shape.points[0].y) > floor(shape.points[1].y));
	bool down = !starts_up;
	int low = edges[0].last, high = edges[0].first;		// rows of the edge before

	for (int i = 1; i <= count; i++)
	{
		const PixelEdge &edge = edges[i % count];
		const bool flat = (edge.first == edge.last);
		if (!flat || ((i == count) && starts_up))
		{
			const bool goes_up = flat || (edge.last == high);
			if (!goes_up && (edge.first == low))
				down = true;
			else if (!goes_up || down)
			{
				down = !down;
				if (!down)
				{
					const LowPoint point = { edge.last, i % count, i - 1, false };
					low_points.push_back(point);
				}
			}
		}
		low = edge.last;
		high = edge.first;
	}
}

// The lowest one along the outline, from the edge on the left to the edge on the right
int StripePainter::NextLowPoint( int left, int right )
{
	int lowest = -1;

	for (int i = static_cast<int>(low_points.size()) - 1; i >= 0; i--)
	{
		const LowPoint &p = low_points[i];
		const bool between = (left <= right) ? ((p.right >= left) && (p.right <= right)) : ((p.right > left) || (p.right <= right));
		if (!p.used && between && ((lowest < 0) || (p.y > low_points[lowest].y)))
			lowest = i;
	}
	if (lowest >= 0)
		low_points[lowest].used = true;
	return lowest;
}

// Upwards from the row above y, until both sides meet.  Returns false if the outline is broken
bool StripePainter::PaintBetween( int left, int right, int y )
{
	int low = NextLowPoint(left, right);

	while (y > 0)
	{
		if ((low >= 0) && (y == low_points[low].y))
		{
			// one more branch: first what is on its left, then what is on its right
			const LowPoint point = low_points[low];
			if (!PaintBetween(left, point.right, y))
				return false;
			left = point.left;
			low = NextLowPoint(left, right);
			continue;
		}
		while (edges[left].first >= y)
		{
			left = Next(left, 1);
			if (left == right)
				return true;
			if (edges[left].last != y)
				return false;
		}
		while (edges[right].first >= y)
		{
			right = Next(right, -1);
			if (left == right)
				return true;
			if (edges[right].last != y)
				return false;
		}
		y--;
		PaintRow(canvas, y, edges[left].x[y], edges[right].x[y], colour);
	}
	return true;
}

void StripePainter::Paint( void )
{
	int lowest = -1;

	for (int i = static_cast<int>(low_points.size()) - 1; i >= 0; i--)
		if ((lowest < 0) || (low_points[i].y > low_points[lowest].y))
			lowest = i;
	if (lowest < 0)
		return;
	const LowPoint point = low_points[lowest];
	low_points[lowest].used = true;
	if (edges[point.left].last == edges[point.right].last)
		PaintBetween(point.left, point.right, point.y);
}

void PaintTrackView( const std::vector<ViewShape> &shapes, AmigaScreen &canvas )
{
	for (size_t i = 0; i < shapes.size(); i++)
		switch (shapes[i].kind)
		{
		case VIEW_LINE: PaintLine(canvas, shapes[i].points[0], shapes[i].points[1], shapes[i].colour); break;
		case VIEW_SHAPE: PaintShape(canvas, shapes[i]); break;
		case VIEW_STRIPE: StripePainter(canvas, shapes[i]).Paint(); break;
		}
}

DrawingWork CountTrackView( const std::vector<ViewShape> &shapes )
{
	DrawingWork work = DrawingWork();
	int left[VIEW_HEIGHT], right[VIEW_HEIGHT];

	for (size_t i = SKY_AND_GROUND; i < shapes.size(); i++)
	{
		const ViewShape &shape = shapes[i];
		if (shape.kind == VIEW_LINE)
		{
			const PixelEdge edge(shape.points[0], shape.points[1]);
			if (edge.first >= VIEW_HEIGHT)
				continue;
			work.lines++;
			work.line_pixels += std::max(abs(edge.top.x - edge.bottom.x), edge.last - edge.first);
			continue;
		}
		FindRows(shape, left, right);
		int &rows = (shape.kind == VIEW_STRIPE) ? work.road_rows : work.other_rows;
		for (int y = 0; y < VIEW_HEIGHT; y++)
			rows += (left[y] < right[y]);
		work.shapes++;
	}
	return work;
}
