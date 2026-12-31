/**************************************************************************

    TrackPreview.cpp - Small picture of the whole track

    Same cameras, same perspective (positions on the screen are angles), same
    colours and same drawing order as the original: the squares of the map from
    the farthest to the nearest, each one drawn over the previous ones.

 **************************************************************************/

#include <algorithm>
#include "AmigaMath.h"
#include "Cockpit.h"
#include "Perspective.h"
#include "Road.h"
#include "TrackPreview.h"

#define EYE_HEIGHT			(32376)
#define GROUND_HEIGHT		(512)

static int ViewAngle( int side, int depth )
{
	int angle, distance;
	ToPolar(side, depth, &angle, &distance);
	return angle;
}

// Even when the view does not lean, the original turns it: by a cosine a little below 1
static int OnScreen( int angle )
{
	return ((angle * 32767 * 2) >> 16) >> 2;
}

static int ScreenY( int height, int depth )
{
	const int down = (((EYE_HEIGHT - height) >> 2) * 19483 * 2) >> 16;
	return OnScreen((ViewAngle(down, (depth >> 1) + (49 << 8)) - 1792) >> 3) + VIEW_HEIGHT / 2;
}

static void DrawSection( Shapes &shapes, const Section &section, int view )
{
	static const int camera_x[NUM_PREVIEW_VIEWS] = { 8, 0, 8, 16 }, camera_z[NUM_PREVIEW_VIEWS] = { 0, 8, 16, 8 };
	const int last = section.segments, middle = std::min(4, last);
	std::vector<SectionEnd> ends(last + 1);
	int across[2] = { 0, 0 };

	for (int i = 0; i <= last; i++)
		for (int side = 0; side < 2; side++)
		{
			int dx, dz, x, z;
			PointOnMap(section, i, side, &dx, &dz);
			dx -= camera_x[view] * SQUARE_UNITS;
			dz -= camera_z[view] * SQUARE_UNITS;
			switch (view)			// the original loses one unit when it turns a side over
			{
			case 0:  x = dx;		z = dz;		break;
			case 1:  x = 1 - dz;	z = dx;		break;
			case 2:  x = 1 - dx;	z = 1 - dz;	break;
			default: x = dz;		z = 1 - dx;	break;
			}
			const int angle = ViewAngle(x >> 1, (z >> 2) + 0x4900) >> 3;
			SectionEnd &end = ends[i];
			end.top[side].x = end.bottom[side].x = OnScreen(angle) + VIEW_WIDTH / 2;
			end.top[side].y = ScreenY(RoadHeightInFull(section, i * 2 + side), z);
			end.bottom[side].y = ScreenY(GROUND_HEIGHT, z);
			// the walls which turn their back are not drawn
			end.has_wall[side] = (i == 0) || (side ? (angle >= across[side]) : (angle <= across[side]));
			across[side] = angle;
		}

	// a straight section seen from its end shows no stripes
	const bool along = ((section.angle & RIGHT_ANGLE) != 0) == ((view & 1) != 0);
	const int lines = road.super_league ? 8 : RED;
	const WallColours plain = { lines, lines, lines }, stripes = { WHITE, road.super_league ? 4 : RED + 1, lines };
	const bool left_first = (ends[0].top[0].y > ends[0].top[1].y) || (ends[middle].top[0].y > ends[middle].top[1].y) || (ends[last].top[0].y > ends[last].top[1].y);

	AddSection(section, ends, !left_first, (!section.curve && !section.diagonal && along) ? plain : stripes, shapes);
}

void DrawTrackPreview( AmigaScreen &screen, int view )
{
	Shapes shapes;

	view &= NUM_PREVIEW_VIEWS - 1;
	for (int depth = MAP_SQUARES; depth >= 0; depth--)
		for (int n = 0; n < 17; n++)
		{
			const int across = (n < 8) ? 8 - n : n - 16;		// 8 to 1, then -8 to 0
			int x, z;
			switch (view)
			{
			case 0:  x = 8 + across;  z = depth;      break;
			case 1:  x = depth;       z = 8 - across; break;
			case 2:  x = 8 - across;  z = 16 - depth; break;
			default: x = 16 - depth;  z = 8 + across; break;
			}
			if ((x < 0) || (x >= MAP_SQUARES) || (z < 0) || (z >= MAP_SQUARES) || (road.map[z << 4 | x] == NO_SECTION))
				continue;
			DrawSection(shapes, SectionOf(road.map[z << 4 | x]), view);
		}
	PaintTrackView(shapes, screen);
}
