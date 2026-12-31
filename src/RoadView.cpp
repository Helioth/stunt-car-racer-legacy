/**************************************************************************

    RoadView.cpp - The road as the driver sees it

    The road is cut at the ends of its segments.  The three sections around the
    player are drawn with all their segments, their coloured lines and the lines
    of their walls.  The rest is drawn with fewer pieces and no lines.

    The rules which decide what is drawn or left out are those of the original.

 **************************************************************************/

#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include <vector>
#include "Bands.h"
#include "Cockpit.h"
#include "Perspective.h"
#include "Road.h"

#define GROUND_HEIGHT		(512)
#define PIT_STEP			(640)		// a road which jumps by this much is black
#define NEAR_SECTIONS		(3)
#define NEAR_SEGMENTS		(14)		// beyond these, only the ends of the stripes are drawn
#define MOST_FAR_PIECES		(29)
#define MOST_PIECES			(46)
#define LAST_LINE			(12)		// segments with coloured lines
#define ALWAYS_DRAWN		(37)		// list of heights with a point which is never left out
#define TOO_FAR_ASIDE		(0xc00)		// 135 degrees, for a car which is off the map
#define ANGLE_AHEAD			(0.25)		// segments between the player and the nearest edge
#define NO_OPPONENT			(-2)
#define FEW_FLASHES			(GRID_COLUMNS * GRID_ROWS / 16)		// points of the grid, between two updates

enum { LEFT, RIGHT, SIDES };
enum { SAME_STRIPE = -1, FLAG_START = 0x01, FLAG_PIT = 0x20 };

// One end of a segment, across the road
struct RoadEnd
{
	int number;					// from the start of the section
	int flag;					// SAME_STRIPE: the next segment has the same colour
	double across[SIDES];		// before the car leans
	ViewPoint top[SIDES], bottom[SIDES];
	bool visible[SIDES], has_wall[SIDES];
	bool wall_stops;			// the line at the end of a wall is always drawn
};

struct Edge
{
	bool drawn;
	ViewPoint from, to;
};

// A segment, from the end which is nearest to the player to the farthest one.  The nearest
// segment starts at the player: its edges start from its far end and go out of the picture
struct RoadPiece
{
	int section, number;
	int flag;
	int line_colour;			// -1: none
	bool far_away;
	Edge top[SIDES], bottom[SIDES];
	Edge wall_end[SIDES];		// from the bottom to the top
	Edge across;				// from the left to the right
};

typedef std::vector<RoadEnd> Ends;
typedef std::vector<RoadPiece> Pieces;


/*	======================================================================================= */
/*	Ends of the segments																	*/
/*	======================================================================================= */

class RoadBuilder
{
public:
	RoadBuilder( const ViewState &state, const Projection &view, Pieces &pieces ) : state(state), view(view), pieces(pieces) {}
	void Build( void );
	void BuildSection( const Section &section, const std::vector<SectionEnd> &corners );
	int OpponentPlace( void ) const		{ return opponent; }

private:
	double Height( const Section &section, int end, int side ) const;
	bool IsPit( const Section &section, int end ) const;
	int FlagOf( const Section &section, int end ) const;
	RoadEnd MakeEnd( const Section &section, int end, int flag, int scale ) const;
	bool FacesPlayer( double across, int side ) const;

	void NearSection( const Section &section, int first, int distance, int number );
	bool WallGoesOn( const Section &section, int side, bool nearest ) const;
	void CloseWalls( const Section &section, int side, bool nearest );
	void NearestEdges( const Section &section, RoadPiece *piece ) const;
	Edge NearestEdge( const Section &section, int side, bool bottom ) const;
	void AddPiece( const Section &section, const RoadEnd *from, RoadEnd &to, int line_colour, bool far_away );
	void AddNearPiece( const Section &section, const RoadEnd *from, RoadEnd &end, int distance );

	bool IsDrawnFarAway( const Section &section, int end ) const;
	void FarSections( int first );

	void FindOpponent( void );
	void PlaceOpponent( int piece );

	const ViewState &state;
	const Projection &view;
	Pieces &pieces;
	Ends ends;					// of the section which is being built, the first one ends the section before
	double last_across[SIDES];
	double part;				// of the nearest segment which is behind the player
	int opponent;				// piece in front of which the opponent's car is painted, or NO_OPPONENT
	int opponent_section, opponent_end;	// the end of a segment which decides it, -1 once it is known
};

double RoadBuilder::Height( const Section &section, int end, int side ) const
{
	return view.Whole(RoadHeightWithBridge(section, end * 2 + side, state.bridge_slope));
}

bool RoadBuilder::IsPit( const Section &section, int end ) const
{
	return (end > 0) && (fabs(Height(section, end, LEFT) - Height(section, end - 1, LEFT)) >= PIT_STEP);
}

int RoadBuilder::FlagOf( const Section &section, int end ) const
{
	const bool at_end = (end == section.segments);

	if (EndOfStripe(section, end) == at_end)
		return SAME_STRIPE;
	const int flag = (at_end && (section.number == road.near_start_line)) ? FLAG_START : 0;
	return IsPit(section, end) ? flag | FLAG_PIT : flag;
}

RoadEnd RoadBuilder::MakeEnd( const Section &section, int number, int flag, int scale ) const
{
	RoadEnd end = RoadEnd();

	end.number = number;
	end.flag = flag;
	for (int side = LEFT; side < SIDES; side++)
	{
		int x, z;
		PointOnMap(section, number, side, &x, &z);
		end.across[side] = view.Angle(x, z, scale);
		end.top[side] = view.Point(x, z, Height(section, number, side), scale);
		end.bottom[side] = view.Point(x, z, GROUND_HEIGHT, scale);
		end.visible[side] = true;
	}
	return end;
}

// Is the wall between the last end and this one turned towards the player?
bool RoadBuilder::FacesPlayer( double across, int side ) const
{
	return (side == LEFT) ? (across <= last_across[LEFT]) : (across >= last_across[RIGHT]);
}

// Yellow or red, one after the other
static bool IsYellow( const Section &section, int end )
{
	return section.light_line_first != ((end & 1) != 0);
}

static bool BeyondEdge( const ViewState &state, int side )
{
	return state.beyond_edge == ((side == LEFT) ? -1 : 1);
}

#define OUT_BELOW		(1)
#define OUT_ABOVE		(2)
#define OUT_RIGHT		(4)
#define OUT_LEFT		(8)

static int Outside( const ViewPoint &p )
{
	return ((p.y >= VIEW_HEIGHT) ? OUT_BELOW : (p.y < 0) ? OUT_ABOVE : 0) | ((p.x >= VIEW_WIDTH) ? OUT_RIGHT : (p.x < 0) ? OUT_LEFT : 0);
}

// Moves the first point of an edge to the top or to the bottom of the picture
static ViewPoint CutHeight( const ViewPoint &p, const ViewPoint &q )
{
	const double border = (p.y < 0) ? 0 : VIEW_HEIGHT;
	if ((p.y >= 0) && (p.y < VIEW_HEIGHT))
		return p;
	ViewPoint cut = { p.x, border };
	if (p.y != q.y)
		cut.x += (q.x - p.x) * (border - p.y) / (q.y - p.y);
	return cut;
}

// The sides of the picture which this edge does not go through
static int OutsideOf( const Edge &edge )
{
	const int out = Outside(edge.from) & Outside(edge.to);
	if (out)
		return out;
	return Outside(CutHeight(edge.from, edge.to)) & Outside(CutHeight(edge.to, edge.from)) & (OUT_LEFT | OUT_RIGHT);
}

static bool InWidth( const ViewPoint &p )
{
	return (p.x >= 0) && (p.x < VIEW_WIDTH);
}

static bool InView( const ViewPoint &p )
{
	return Outside(p) == 0;
}


/*	======================================================================================= */
/*	Around the player																		*/
/*	======================================================================================= */

// At the end of a section: is there a wall because of the bend which follows?
bool RoadBuilder::WallGoesOn( const Section &section, int side, bool nearest ) const
{
	if (nearest)
		return state.beyond_edge && (state.left_of_centre == (side == LEFT));
	const Section next = SectionOf(NextSection(section.number));
	return next.curve && !section.curve && (side == ((next.to_left != next.backwards) ? LEFT : RIGHT));
}

// A wall is drawn between two ends: the one before those which face the player also has one
void RoadBuilder::CloseWalls( const Section &section, int side, bool nearest )
{
	const int last = static_cast<int>(ends.size()) - 1;
	bool in_wall = false;
	int i = last;

	if ((last < 0) || (ends[last].number != section.segments))
		i = last + 1;							// the end of the section is not drawn
	else if (ends[last].visible[side])
	{
		in_wall = ends[last].has_wall[side];
		if (!in_wall && WallGoesOn(section, side, nearest && (last == 0)))
		{
			ends[last].has_wall[side] = ends[last].wall_stops = true;
			if (last == 0)
				return;
			i = last - 1;
			in_wall = ends[i].visible[side] && ends[i].has_wall[side];
			if (in_wall)
				ends[i].wall_stops = true;
		}
	}

	while (--i >= 0)
	{
		RoadEnd &end = ends[i];
		if (!end.visible[side])
			continue;
		if (in_wall == end.has_wall[side])
			continue;
		if (!in_wall)
		{
			end.wall_stops = in_wall = true;
			continue;
		}
		end.has_wall[side] = end.wall_stops = true;
		if (i == 0)
		{
			if (!nearest && !pieces.empty())
			{
				const Edge edge = { true, end.bottom[side], end.top[side] };
				pieces.back().wall_end[side] = edge;
			}
			return;
		}
		i--;
		in_wall = ends[i].visible[side] && ends[i].has_wall[side];
		if (in_wall)
			ends[i].wall_stops = true;
	}
}

static int EdgeBit( int side, bool bottom )
{
	return 1 << (side * 2 + (bottom ? 1 : 0));
}

// From the first end which is in front of the player, along the road, until it leaves the picture.
// It is not drawn when it starts out of the picture, unless the update before or after has it
Edge RoadBuilder::NearestEdge( const Section &section, int side, bool bottom ) const
{
	const RoadEnd &end = ends[0];
	const ViewPoint &start = bottom ? end.bottom[side] : end.top[side];
	const bool usual = state.between && ((state.before.nearest_edges | state.after.nearest_edges) & EdgeBit(side, bottom));
	Edge edge = { false, start, start };

	if ((bottom && !end.has_wall[side]) || (!InView(start) && !usual))
		return edge;
	int x, z, last_x, last_z;
	PointOnMap(section, end.number, side, &x, &z);
	PointOnMap(section, end.number - 1, side, &last_x, &last_z);
	const double last_height = Height(section, end.number - 1, side);
	const double height = last_height + view.Whole((Height(section, end.number, side) - last_height) * part);
	double behind_x, behind_z;
	view.Between(last_x, last_z, x, z, part, &behind_x, &behind_z);
	const ViewPoint behind = view.Point(behind_x, behind_z, bottom ? GROUND_HEIGHT : height);

	double step_x = behind.x - start.x, step_y = behind.y - start.y;
	if ((fabs(step_x) < 0.01) && (fabs(step_y) < 0.01))
		step_y = 1.0;
	edge.to = behind;
	if (!view.WholePixels() && InView(behind))
		edge.to = Moved(start, step_x * ceil(400.0 / hypot(step_x, step_y)), step_y * ceil(400.0 / hypot(step_x, step_y)));
	while (InView(edge.to))
		edge.to = Moved(edge.to, step_x, step_y);
	edge.drawn = (OutsideOf(edge) == 0);
	return edge;
}

void RoadBuilder::NearestEdges( const Section &section, RoadPiece *piece ) const
{
	for (int side = LEFT; side < SIDES; side++)
	{
		piece->top[side] = NearestEdge(section, side, false);
		piece->bottom[side] = NearestEdge(section, side, true);
	}
}

// Beside the car the original lowers the edges of the road a little
static void LowerTops( const Projection &view, RoadEnd &end )
{
	for (int side = LEFT; side < SIDES; side++)
	{
		const double aside = fabs(end.top[side].x - VIEW_WIDTH / 2) - 160;
		if (aside > 0)
			end.top[side].y += view.Whole(aside / 8);
	}
}

static Edge EdgeBetween( bool drawn, const ViewPoint &from, const ViewPoint &to )
{
	const Edge edge = { drawn, from, to };
	return edge;
}

void RoadBuilder::AddPiece( const Section &section, const RoadEnd *from, RoadEnd &to, int line_colour, bool far_away )
{
	RoadPiece piece = RoadPiece();

	piece.section = section.number;
	piece.number = to.number;
	piece.flag = to.flag;
	piece.line_colour = line_colour;
	piece.far_away = far_away;
	if (!from)
		NearestEdges(section, &piece);
	if (!far_away)
		LowerTops(view, to);

	const bool ends_of_walls = far_away || !IsYellow(section, to.number) || (to.flag != SAME_STRIPE) || to.wall_stops;
	for (int side = LEFT; side < SIDES; side++)
	{
		if (from)
		{
			piece.top[side] = EdgeBetween(from->visible[side] && to.visible[side], to.top[side], from->top[side]);
			piece.bottom[side] = EdgeBetween(from->has_wall[side] && to.has_wall[side], to.bottom[side], from->bottom[side]);
		}
		piece.wall_end[side] = EdgeBetween(ends_of_walls && to.has_wall[side] && to.visible[side], to.bottom[side], to.top[side]);
	}
	piece.across = EdgeBetween((to.flag != SAME_STRIPE) && to.visible[LEFT] && to.visible[RIGHT], to.top[LEFT], to.top[RIGHT]);
	pieces.push_back(piece);
}

// The original counts one more segment when there is no road near the car
void RoadBuilder::AddNearPiece( const Section &section, const RoadEnd *from, RoadEnd &end, int distance )
{
	const int away = distance + end.number - (state.no_road_near ? 0 : 1);
	const int red = (away < 6) ? RED : (away < 10) ? RED + 1 : RED + 2;	// the red lines fade away

	AddPiece(section, from, end, (away >= LAST_LINE) ? -1 : IsYellow(section, end.number) ? YELLOW : red, false);
}

// first: the nearest end.  distance: segments between the player and the start of the section
void RoadBuilder::NearSection( const Section &section, int first, int distance, int number )
{
	const int segments = section.segments, limit = std::max(0, NEAR_SEGMENTS - distance);
	const bool nearest = (number == 0);

	for (int i = first; i <= segments; i++)
	{
		int flag = FlagOf(section, i);
		if ((flag == SAME_STRIPE) && (i >= limit) && (!nearest || (i > first)))
			continue;
		// the first two sections do not look behind an end which is left out
		if ((flag != SAME_STRIPE) && (flag & FLAG_PIT) && (number < 2) && (i > 1) && (i - 1 >= limit) && (FlagOf(section, i - 1) == SAME_STRIPE))
			flag &= ~FLAG_PIT;

		RoadEnd end = MakeEnd(section, i, flag, 1);
		for (int side = LEFT; side < SIDES; side++)
		{
			if (state.off_map && (fabs(end.across[side]) >= TOO_FAR_ASIDE))
				end.visible[side] = false;
			else
				end.has_wall[side] = (nearest && (i == first)) ? BeyondEdge(state, side) : FacesPlayer(end.across[side], side);
			last_across[side] = end.across[side];
		}
		ends.push_back(end);
	}
	CloseWalls(section, LEFT, nearest);
	CloseWalls(section, RIGHT, nearest);

	// the car which follows the end of a section is painted with it
	const bool opponent_here = (section.number == opponent_section);
	if (opponent_here && !nearest && (opponent_end == 0))
		PlaceOpponent(static_cast<int>(pieces.size()) - 1);

	const RoadEnd *from = nearest ? NULL : &ends[0];
	size_t next = nearest ? 0 : 1;
	for (int i = first; (i <= segments) && (pieces.size() < MOST_PIECES); i++)
	{
		const bool drawn = (next < ends.size()) && (ends[next].number == i) && (!from || ends[next].visible[LEFT]);
		if (drawn)
		{
			AddNearPiece(section, from, ends[next], distance);
			from = &ends[next];
		}
		if ((next < ends.size()) && (ends[next].number == i))
			next++;
		if (opponent_here && (opponent_end >= 0) && (i >= opponent_end))
			PlaceOpponent(static_cast<int>(pieces.size()) - 1);
	}
	if (!ends.empty())
		ends.assign(1, RoadEnd(ends.back()));
}


/*	======================================================================================= */
/*	In the distance																			*/
/*	======================================================================================= */

// A straight section whose slope is regular is drawn in one go
bool RoadBuilder::IsDrawnFarAway( const Section &section, int end ) const
{
	const int last = section.segments, heights = road.left_heights[section.number] & 0x7f;

	if (FlagOf(section, end) == SAME_STRIPE)
		return false;
	if ((end == last) || (EndOfStripe(section, last) && (end == last - 1)) || section.curve || ((heights == ALWAYS_DRAWN) && (end == 6)))
		return true;
	const int middle = static_cast<int>(Height(section, end, LEFT)) >> 1;
	const int around = (static_cast<int>(Height(section, end - 1, LEFT)) + static_cast<int>(Height(section, end + 1, LEFT))) >> 2;
	return abs(middle - around) >= 80;
}

// On these sections the road goes behind another one: nothing is drawn beyond them
static int MostPiecesFrom( int section )
{
	static const int limits[ROADS][4] =
	{
		{ -1, 0, -1, 0 }, { -1, 0, -1, 0 }, { 0x30, 5, -1, 0 }, { -1, 0, -1, 0 },
		{ 0x1a, 5, -1, 0 }, { 0x0f, 9, 0x1c, 9 }, { -1, 0, -1, 0 }, { 0x3d, 11, -1, 0 }
	};
	for (int i = 0; i < 4; i += 2)
		if (limits[road.number][i] == section)
			return limits[road.number][i + 1];
	return MOST_FAR_PIECES;
}

// Until the road leaves the picture
void RoadBuilder::FarSections( int first )
{
	Section section = SectionOf(first);
	int count = 0;

	for (int sections = 0; sections < road.sections; sections++)
	{
		for (int i = 1; i <= section.segments; i++)
		{
			if (!IsDrawnFarAway(section, i))
				continue;
			RoadEnd end = MakeEnd(section, i, FlagOf(section, i), 2);
			for (int side = LEFT; side < SIDES; side++)
			{
				const bool same = (end.across[side] == last_across[side]);
				end.has_wall[side] = (same ? (state.beyond_edge != 0) : FacesPlayer(end.across[side], side)) || WallGoesOn(section, side, false);
				last_across[side] = end.across[side];
			}
			if (pieces.size() < MOST_PIECES)
				AddPiece(section, &ends[0], end, -1, true);
			ends[0] = end;
			if ((section.number == opponent_section) && (opponent_end >= 0))
				PlaceOpponent(static_cast<int>(pieces.size()) - 1);

			if (++count >= MostPiecesFrom(section.number))
				return;
			if (InWidth(end.top[LEFT]) || InWidth(end.top[RIGHT]))
				continue;
			const int side = end.has_wall[LEFT] ? LEFT : RIGHT;
			if (!end.has_wall[side] || !InWidth(end.bottom[side]))
				return;
		}
		section = SectionOf(NextSection(section.number));
	}
}

// The opponent's car is painted after the piece of road which follows it.  The end of the
// segment one unit less than a segment behind the middle of the car decides which one
void RoadBuilder::FindOpponent( void )
{
	const ViewOpponent &car = state.opponent;

	opponent = NO_OPPONENT;
	opponent_end = -1;
	opponent_section = car.section;
	if (!car.shown)
		return;
	double segment = car.segment - 255 / 256.0;
	if (segment < 0)
	{
		opponent_section = PreviousSection(opponent_section);
		segment += SectionOf(opponent_section).segments;
	}
	opponent_end = static_cast<int>(segment);
}

// Over a gap or above the road, the car is painted after this piece, otherwise after the one before
void RoadBuilder::PlaceOpponent( int piece )
{
	const bool gap = (piece >= 0) && (pieces[piece].flag != SAME_STRIPE) && (pieces[piece].flag & FLAG_PIT);

	opponent = (gap || state.opponent.in_the_air) ? piece : piece - 1;
	opponent_end = -1;
}

// For the picture of the whole track: a section on its own, with all its ends
void RoadBuilder::BuildSection( const Section &section, const std::vector<SectionEnd> &corners )
{
	RoadEnd last;

	opponent = NO_OPPONENT;
	for (int i = 0; i <= section.segments; i++)
	{
		RoadEnd end = RoadEnd();
		end.number = i;
		end.flag = ((i == 0) || (i == section.segments)) ? 0 : FlagOf(section, i);
		for (int side = LEFT; side < SIDES; side++)
		{
			end.top[side] = corners[i].top[side];
			end.bottom[side] = corners[i].bottom[side];
			end.has_wall[side] = corners[i].has_wall[side];
			end.visible[side] = true;
		}
		// the first one only closes the pieces which end there
		AddPiece(section, i ? &last : &end, end, IsYellow(section, i) ? YELLOW : RED, false);
		last = end;
	}
}

void RoadBuilder::Build( void )
{
	FindOpponent();
	Section section = SectionOf(state.section);
	double ahead = state.segment + ANGLE_AHEAD;
	int distance = -static_cast<int>(floor(state.segment));

	if (ahead >= section.segments)
	{
		ahead -= section.segments;
		distance += section.segments;
		section = SectionOf(NextSection(section.number));
	}
	part = ahead - floor(ahead);
	if (state.opponent.shown && (floor(ahead) == 0) && (PreviousSection(section.number) == opponent_section))
		opponent = -1;
	for (int i = 0; i < NEAR_SECTIONS; i++)
	{
		NearSection(section, i ? 1 : static_cast<int>(floor(ahead)) + 1, distance, i);
		distance += section.segments;
		section = SectionOf(NextSection(section.number));
	}
	FarSections(section.number);
}


/*	======================================================================================= */
/*	Shapes																					*/
/*	======================================================================================= */

// Where the edge ends along the border of the picture
static ViewPoint EndInView( const Edge &edge )
{
	const ViewPoint &p = edge.to, &q = edge.from;
	const bool aside = (Outside(p) & Outside(q) & (OUT_BELOW | OUT_ABOVE)) != 0;
	ViewPoint end = CutHeight(p, q);

	if (aside)
		end.x = p.x;
	end.x = std::max(0.0, std::min<double>(end.x, VIEW_WIDTH));
	return end;
}

// Along the border of the picture, clockwise from its top left corner
static double AlongBorder( const ViewPoint &p )
{
	if (p.y == 0)
		return p.x;
	if (p.x == VIEW_WIDTH)
		return VIEW_WIDTH + p.y;
	if (p.y == VIEW_HEIGHT)
		return VIEW_WIDTH * 2 + VIEW_HEIGHT - p.x;
	return (VIEW_WIDTH + VIEW_HEIGHT) * 2 - p.y;
}

// The corners between two points of the border, clockwise.  Returns -1 if the first one is not on it
static int CornersBetween( const ViewPoint &from, const ViewPoint &to, ViewPoint corners[4] )
{
	static const ViewPoint after[4] = { { VIEW_WIDTH, VIEW_HEIGHT }, { 0, VIEW_HEIGHT }, { 0, 0 }, { VIEW_WIDTH, 0 } };
	double x = from.x, y = from.y;
	int side, count = 0;

	if (x == VIEW_WIDTH)
		side = 0;
	else if (x == 0)
		side = 2;
	else if (y == VIEW_HEIGHT)
		side = 1;
	else if (y == 0)
		side = 3;
	else
		return -1;
	for (; count < 4; side = (side + 1) & 3)
	{
		const bool arrived = (side == 0) ? ((to.x == VIEW_WIDTH) && (y <= to.y)) : (side == 1) ? ((to.y == VIEW_HEIGHT) && (x >= to.x)) :
							 (side == 2) ? ((to.x == 0) && (y >= to.y)) : ((to.y == 0) && (x <= to.x));
		if (arrived)
			break;
		corners[count++] = after[side];
		x = after[side].x;
		y = after[side].y;
	}
	return count;
}

// The points of a grid on the picture which are inside a shape
static GridPoints PointsInside( const std::vector<ViewPoint> &shape )
{
	std::vector<ViewBand> bands;
	GridPoints points;

	CutIntoBands(shape, &bands);
	for (size_t i = 0; i < bands.size(); i++)
	{
		const ViewBand &band = bands[i];
		for (int row = 0; row < GRID_ROWS; row++)
		{
			const double y = (row + 0.5) * GRID_STEP;
			if ((y < band.top) || (y >= band.bottom))
				continue;
			const double part = (y - band.top) / (band.bottom - band.top);
			const double left = band.top_left + (band.bottom_left - band.top_left) * part;
			const double right = band.top_right + (band.bottom_right - band.top_right) * part;
			for (int column = 0; column < GRID_COLUMNS; column++)
				if (((column + 0.5) * GRID_STEP >= left) && ((column + 0.5) * GRID_STEP < right))
					points.set(row * GRID_COLUMNS + column);
		}
	}
	return points;
}

class RoadPainter
{
public:
	RoadPainter( const ViewState &state, const Projection &view, Shapes &shapes );
	void Paint( void );
	void PaintSection( const Section &section, const std::vector<SectionEnd> &ends, int last_side, const WallColours &colours );
	RoadInView InView( void ) const;

private:
	void PaintUntil( int end, int last_side );
	void Wall( int side, int from, int to );
	void WallLines( int side, int from, int to );
	void Surface( int from, int to );
	void Lines( int side, int from, int to );
	void Stripe( int kind, int colour, int from, int to );
	Edge LastEdge( int kind, int side, int from ) const;
	bool AddBorder( int kind, int from, bool opposite, std::vector<ViewPoint> *points ) const;
	bool Outline( int kind, int from, int end, bool to_border, bool opposite, std::vector<ViewPoint> *points ) const;
	GridPoints Covered( int kind ) const;
	int Flashes( int kind, const GridPoints &covered ) const;
	bool CloseLikeUpdates( int kind, int from, int end, std::vector<ViewPoint> *outline ) const;
	bool OtherWayRound( int kind, const ViewPoint &right, const ViewPoint &left ) const;
	Edge FirstEdge( int kind, int i ) const;
	const Edge &RightEdge( int kind, int i ) const	{ return (kind == SURFACE) ? pieces[i].top[RIGHT] : (kind == LEFT) ? pieces[i].top[LEFT] : pieces[i].bottom[RIGHT]; }
	const Edge &LeftEdge( int kind, int i ) const	{ return (kind == SURFACE) ? pieces[i].top[LEFT] : (kind == LEFT) ? pieces[i].bottom[LEFT] : pieces[i].top[RIGHT]; }
	void Opponent( int next );

	const ViewState &state;
	const Projection &view;
	Shapes &shapes;
	Pieces pieces;
	WallColours wall_colours;
	int opponent;
	std::vector<size_t> painted[ROAD_KINDS];	// which shapes
};

RoadPainter::RoadPainter( const ViewState &s, const Projection &v, Shapes &out ) : state(s), view(v), shapes(out)
{
}

// The outline of a part of the road is clockwise: across its far end, down its right side, back
// on its left side
Edge RoadPainter::FirstEdge( int kind, int i ) const
{
	const RoadPiece &piece = pieces[i];
	if (kind == RIGHT)
		return EdgeBetween(piece.wall_end[RIGHT].drawn, piece.wall_end[RIGHT].to, piece.wall_end[RIGHT].from);
	return (kind == SURFACE) ? piece.across : piece.wall_end[kind];
}

void RoadPainter::Opponent( int next )
{
	if ((opponent != NO_OPPONENT) && (next <= opponent))
	{
		AddOpponent(state, view, shapes);
		opponent = NO_OPPONENT;
	}
}

// The nearest shape goes from one side to the other along the border of the picture.  When
// the shortest way is not clockwise, which side of the edges is it?
bool RoadPainter::OtherWayRound( int kind, const ViewPoint &right, const ViewPoint &left ) const
{
	const double half_turn = VIEW_WIDTH + VIEW_HEIGHT, way = AlongBorder(left) - AlongBorder(right);
	if ((way < 0) ? (way <= -half_turn) : (way < half_turn))
		return false;
	if (kind == SURFACE)
		return state.beyond_edge != 0;
	if (!BeyondEdge(state, kind) || (state.from_centre < 197) || (state.from_centre >= 576))
		return true;
	if (kind == LEFT)
		return ((right.y != 0) && ((right.x != VIEW_WIDTH) || (right.y >= 64))) || (left.y <= right.y);
	return ((left.y != 0) && ((left.x != 0) || (left.y >= 64))) || (right.y <= left.y);
}

// The edge which leads to the border of the picture on this side of the nearest shape
Edge RoadPainter::LastEdge( int kind, int side, int from ) const
{
	const Edge &nearest = (side == RIGHT) ? RightEdge(kind, 0) : LeftEdge(kind, 0);
	if (nearest.drawn)
		return nearest;
	if (from > 0)
		return (side == RIGHT) ? RightEdge(kind, 1) : LeftEdge(kind, 1);
	const Edge first = FirstEdge(kind, 0);
	return (side == RIGHT) ? first : EdgeBetween(first.drawn, first.to, first.from);
}

// From the right side of the nearest shape to its left side.  opposite: not the way of the original.
// Returns false if it cannot be closed
bool RoadPainter::AddBorder( int kind, int from, bool opposite, std::vector<ViewPoint> *points ) const
{
	const Edge &right = RightEdge(kind, 0), &left = LeftEdge(kind, 0);
	const ViewPoint right_end = EndInView(LastEdge(kind, RIGHT, from)), left_end = EndInView(LastEdge(kind, LEFT, from));
	ViewPoint corners[4];

	const bool other_way = (OtherWayRound(kind, right_end, left_end) != opposite);
	const int turns = other_way ? CornersBetween(left_end, right_end, corners) : CornersBetween(right_end, left_end, corners);
	if (turns < 0)
		return false;
	if (right.drawn)
		points->push_back(right.to);
	points->push_back(right_end);
	for (int i = 0; i < turns; i++)
		points->push_back(corners[other_way ? turns - 1 - i : i]);
	points->push_back(left_end);
	if (left.drawn)
		points->push_back(left.to);
	return true;
}

// Clockwise.  Returns false if it cannot be closed
bool RoadPainter::Outline( int kind, int from, int end, bool to_border, bool opposite, std::vector<ViewPoint> *points ) const
{
	points->clear();
	points->push_back(FirstEdge(kind, from).from);
	points->push_back(FirstEdge(kind, from).to);
	for (int i = from; i > end; i--)
		points->push_back(RightEdge(kind, i).to);
	if (to_border && !AddBorder(kind, from, opposite, points))
		return false;
	for (int i = end + 1; i <= from; i++)
		points->push_back(LeftEdge(kind, i).to);
	return true;
}

GridPoints RoadPainter::Covered( int kind ) const
{
	GridPoints points;
	for (size_t i = 0; i < painted[kind].size(); i++)
		points |= PointsInside(shapes[painted[kind][i]].points);
	return points;
}

// How many points of the picture would not be like before nor like after?
int RoadPainter::Flashes( int kind, const GridPoints &covered ) const
{
	const GridPoints &before = state.before.covered[kind], &after = state.after.covered[kind];
	return static_cast<int>(((covered & ~before & ~after) | (~covered & before & after)).count());
}

// Between two updates, the nearest shape is closed in the way which makes the fewest points flash,
// or else it is not drawn.  Returns false in this case
bool RoadPainter::CloseLikeUpdates( int kind, int from, int end, std::vector<ViewPoint> *outline ) const
{
	const GridPoints others = Covered(kind);
	std::vector<ViewPoint> opposite;

	const int flashes = Flashes(kind, others | PointsInside(*outline));
	if (flashes <= FEW_FLASHES)
		return true;
	const bool closed = Outline(kind, from, end, true, true, &opposite);
	const int with_opposite = closed ? Flashes(kind, others | PointsInside(opposite)) : flashes;
	const int fewest = std::min(flashes, with_opposite);
	if ((fewest > FEW_FLASHES) && (Flashes(kind, others) < fewest))
		return false;
	if (with_opposite < flashes)
		*outline = opposite;
	return true;
}

// Pieces of the same colour, from the farthest one.  Nothing is drawn if an edge is missing,
// or if they are all beside the picture
void RoadPainter::Stripe( int kind, int colour, int from, int to )
{
	const bool nearest = (to < 0);
	const int last = nearest ? 0 : to;
	int outside = OutsideOf(FirstEdge(kind, from)), end = from;

	for (; (end > last) && RightEdge(kind, end).drawn && LeftEdge(kind, end).drawn; end--)
		outside &= OutsideOf(RightEdge(kind, end)) & OutsideOf(LeftEdge(kind, end));
	const bool to_border = nearest && (end == last);
	if (to_border)
	{
		const Edge &right = RightEdge(kind, 0), &left = LeftEdge(kind, 0);
		outside &= (right.drawn ? OutsideOf(right) : 0) & (left.drawn ? OutsideOf(left) : 0);
	}
	else
	{
		if ((end == from) || !FirstEdge(kind, end).drawn)
			return;
		outside &= OutsideOf(FirstEdge(kind, end));
	}

	std::vector<ViewPoint> outline;
	if (outside || !Outline(kind, from, end, to_border, false, &outline))
		return;
	if (to_border && state.between && !CloseLikeUpdates(kind, from, end, &outline))
		return;
	painted[kind].push_back(shapes.size());
	AddStripe(shapes, colour, outline);
}

void RoadPainter::Wall( int side, int from, int to )
{
	int i = from;
	while ((i > to) && !pieces[i].wall_end[side].drawn)
		i--;
	if (i > to)
		Stripe(side, (pieces[i].section & 1) ? wall_colours.odd : wall_colours.even, i, to);
}

void RoadPainter::WallLines( int side, int from, int to )
{
	for (int i = from; i > to; i--)
	{
		const RoadPiece &piece = pieces[i];
		if (piece.wall_end[side].drawn && (piece.line_colour >= 0) && (piece.line_colour != YELLOW))
			AddLine(shapes, wall_colours.lines, piece.wall_end[side].from, piece.wall_end[side].to);
	}
}

void RoadPainter::Surface( int from, int to )
{
	const RoadPiece &first = pieces[from];

	if (!first.across.drawn)
		return;
	Stripe(SURFACE, (first.flag & FLAG_PIT) ? PIT : (first.section & 1) ? LIGHT_ROAD : DARK_ROAD, from, to);
	if (first.flag & FLAG_START)
		AddLine(shapes, WHITE, first.across.from, first.across.to);
}

void RoadPainter::Lines( int side, int from, int to )
{
	for (int i = from; i > to; i--)
		if (pieces[i].top[side].drawn && (pieces[i].line_colour >= 0))
			AddLine(shapes, pieces[i].line_colour, pieces[i].top[side].to, pieces[i].top[side].from);
}

void RoadPainter::Paint( void )
{
	const WallColours standard = { WHITE, RED + 1, RED }, super = { WHITE, 8, 0 };
	RoadBuilder builder(state, view, pieces);

	builder.Build();
	opponent = builder.OpponentPlace();
	wall_colours = state.super_league ? super : standard;
	// from outside the road, the wall on this side hides the surface
	PaintUntil(-1, state.wheel_off_road ? (state.left_of_centre ? LEFT : RIGHT) : -1);
}

void RoadPainter::PaintSection( const Section &section, const std::vector<SectionEnd> &ends, int last_side, const WallColours &colours )
{
	RoadBuilder builder(state, view, pieces);

	builder.BuildSection(section, ends);
	opponent = NO_OPPONENT;
	wall_colours = colours;
	PaintUntil(0, last_side);
}

// last_side: painted after the surface, or -1
void RoadPainter::PaintUntil( int end, int last_side )
{
	for (int i = static_cast<int>(pieces.size()) - 1, next; i > end; i = next)
	{
		const bool far_away = pieces[i].far_away;
		next = i - 1;
		while (!far_away && (next >= 0) && (pieces[next].flag == SAME_STRIPE))
			next--;

		for (int side = LEFT; side < SIDES; side++)
			if (side != last_side)
			{
				Wall(side, i, next);
				WallLines(side, i, next);
			}
		Surface(i, next);
		for (int side = LEFT; side < SIDES; side++)
			if (side != last_side)
				Lines(side, i, next);
		Opponent(next);
		if (last_side < 0)
			continue;

		// its line starts with the wall
		int first = i;
		while ((first > next) && !pieces[first].wall_end[last_side].drawn)
			first--;
		Wall(last_side, i, next);
		WallLines(last_side, i, next);
		Lines(last_side, (state.hanging || (first == next)) ? i : first, next);
	}
}

void AddRoad( const ViewState &state, const Projection &view, Shapes &shapes )
{
	RoadPainter(state, view, shapes).Paint();
}

void AddSection( const Section &section, const std::vector<SectionEnd> &ends, bool left_last, const WallColours &colours, Shapes &shapes )
{
	ViewState state = ViewState();
	const Projection view(state, true);

	state.bridge_slope = BridgeSlope();
	RoadPainter(state, view, shapes).PaintSection(section, ends, left_last ? LEFT : RIGHT, colours);
}

RoadInView RoadPainter::InView( void ) const
{
	RoadInView road = RoadInView();

	for (int kind = 0; kind < ROAD_KINDS; kind++)
		road.covered[kind] = Covered(kind);
	for (int side = LEFT; (side < SIDES) && !pieces.empty(); side++)
		road.nearest_edges |= (pieces[0].top[side].drawn ? EdgeBit(side, false) : 0) | (pieces[0].bottom[side].drawn ? EdgeBit(side, true) : 0);
	return road;
}

RoadInView FindRoadInView( const ViewState &state )
{
	const Projection view(state, true);
	Shapes shapes;
	RoadPainter painter(state, view, shapes);

	painter.Paint();
	return painter.InView();
}
