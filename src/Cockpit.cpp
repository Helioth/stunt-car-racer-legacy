/**************************************************************************

    Cockpit.cpp - The car around the player

 **************************************************************************/

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include "AmigaMath.h"
#include "Cockpit.h"
#include "Damage.h"
#include "Driving.h"
#include "Race.h"

#define BLACK				(0)
#define YELLOW				(3)
#define WHITE				(15)

#define WHEELS_BOTTOM		(159)		// first line under the wheels, hidden by the exhausts
#define HIGHEST_WHEEL		(101)
#define LOWEST_WHEEL		(135)
#define WRECKED_WHEEL		(95)		// before the limits
#define HIGH_WHEEL			(126)		// above it the sprites are those of a raised wheel
#define WHEEL_PICTURES		(3)

#define SPEED_BAR_X			(97)
#define SPEED_BAR_Y			(174)
#define SPEED_BAR_WIDTH		(128)

#define CRACK_X				(40)
#define CRACK_LINES			(3)

#define CHAINS_HANGING		(176)
#define CHAINS_GONE			(96)
#define CHAINS_STEP			(8)

#define SPARKS				(32)
#define CLOUDS				(16)
#define SPARK_NOT_USED		(210)
#define SPARK_CLEARED		(212)

struct SparkPlace
{
	bool shown;
	int x, y;
	int from_x, from_y;			// one update earlier, or the same for a new one
};

struct Spark
{
	int x, y;					// at the next update
	int dx, dy;
	int cloud;					// its picture
	SparkPlace old_place, new_place;	// at the last update, new_place if it has started again
};

enum ScrapingKind { SCRAPING_NOTHING, SCRAPING_SPARKS, SCRAPING_DUST };

static struct
{
	int left_y, right_y, previous_left_y, previous_right_y;
	int wheel_count, wheel_picture;
	int flames;
	int chains_y, chains_step, previous_chains_y;
	ScrapingKind scraping;
	Spark sparks[SPARKS];
} cockpit;
static AmigaScreen pictures;


// Position of something in a picture between two updates
static int Between( int previous, int now, float part )
{
	return static_cast<int>(floorf(previous + (now - previous) * part + 0.5f));
}

/*	======================================================================================= */
/*	Wheels																					*/
/*	======================================================================================= */

// The less a wheel is pressed by the road, the lower it is
static int WheelY( int pressed, bool on_edge )
{
	const int step = 255 - (std::max(0, std::min(pressed + 0x100, 0x7ff)) >> 3);
	const int raised = static_cast<int>(65536.0 * cos(step * M_PI / 512.0)) >> 11;		// 0 to 32
	const int lowest = car.wreck_height ? WRECKED_WHEEL : LOWEST_WHEEL;
	return std::max(on_edge ? LOWEST_WHEEL : std::min(lowest - std::min(raised, 31), LOWEST_WHEEL), HIGHEST_WHEEL);
}

// The wheels show on which side the car slides over the edge, once
static void PlaceCockpitWheels( void )
{
	cockpit.previous_left_y = cockpit.left_y;
	cockpit.previous_right_y = cockpit.right_y;
	cockpit.left_y = WheelY(car.last_depth[FRONT_LEFT], (car.edge_side & 0x80) != 0);
	cockpit.right_y = WheelY(car.last_depth[FRONT_RIGHT], (car.edge_side & 0x40) != 0);
	car.edge_side = 0;
}

void TurnCockpitWheels( void )
{
	cockpit.wheel_count += car.wheel_rotation >> 8;
	if (cockpit.wheel_count > 0xff)
		cockpit.wheel_picture = (cockpit.wheel_picture + (car.speed < 0 ? WHEEL_PICTURES - 1 : 1)) % WHEEL_PICTURES;
	cockpit.wheel_count &= 0xff;
}

static void DrawWheel( AmigaScreen &canvas, int part, int y )
{
	const AmigaPart &p = amiga_parts[part];
	canvas.Draw(pictures.Picture("parts"), p.x, p.y, p.width, WHEELS_BOTTOM - y, p.screen_x, y);
}

static void DrawWheelSprite( AmigaScreen &canvas, int part, int y )
{
	if (y < HIGH_WHEEL)
		part += PART_HIGH_WHEEL_SPRITES;
	canvas.DrawPart(part, amiga_parts[part].screen_x, y);
}


/*	======================================================================================= */
/*	Chains of the crane																		*/
/*	======================================================================================= */

static void MoveChains( void )
{
	if (car.chains)
	{
		cockpit.chains_y = cockpit.previous_chains_y = CHAINS_HANGING;
		cockpit.chains_step = CHAINS_STEP;
		return;
	}
	cockpit.previous_chains_y = cockpit.chains_y;
	if (cockpit.chains_y == CHAINS_GONE)
		return;
	cockpit.chains_y -= cockpit.chains_step;
	cockpit.chains_step += CHAINS_STEP;
}

static void DrawChains( AmigaScreen &canvas, float tick_part )
{
	if (cockpit.previous_chains_y == CHAINS_GONE)
		return;
	const int bottom = cockpit.previous_chains_y + static_cast<int>((cockpit.chains_y - cockpit.previous_chains_y) * tick_part);
	for (int y = bottom - 48; y + 8 >= VIEW_Y; y -= 16)
	{
		canvas.DrawPart(PART_LEFT_CHAIN_BOTTOM, amiga_parts[PART_LEFT_CHAIN_BOTTOM].screen_x, y + 8);
		canvas.DrawPart(PART_RIGHT_CHAIN_BOTTOM, amiga_parts[PART_RIGHT_CHAIN_BOTTOM].screen_x, y + 8);
		if (y < VIEW_Y)
			break;
		canvas.DrawPart(PART_LEFT_CHAIN_TOP, amiga_parts[PART_LEFT_CHAIN_TOP].screen_x, y);
		canvas.DrawPart(PART_RIGHT_CHAIN_TOP, amiga_parts[PART_RIGHT_CHAIN_TOP].screen_x, y);
	}
}


/*	======================================================================================= */
/*	Sparks and dust clouds																	*/
/*	======================================================================================= */

// What is out of the view is put aside
static bool ShowSpark( Spark &spark, SparkPlace *place )
{
	const int width = (cockpit.scraping == SCRAPING_DUST) ? VIEW_WIDTH : VIEW_WIDTH - 2;

	place->shown = (spark.y >= 1) && (spark.y < VIEW_HEIGHT) && (spark.x >= 0) && (spark.x < width);
	place->from_x = place->x = spark.x;
	place->from_y = place->y = spark.y;
	if (!place->shown)
		spark.y = SPARK_NOT_USED;
	return place->shown;
}

void ClearSparks( void )
{
	for (int i = 0; i < SPARKS; i++)
	{
		cockpit.sparks[i].y = SPARK_CLEARED;
		cockpit.sparks[i].old_place.shown = cockpit.sparks[i].new_place.shown = false;
	}
}

// strength: higher and higher with the speed.  A spark which falls out of the view starts again
// at once: it is seen twice, where it was and where it starts
static void MoveSparks( int count, int strength )
{
	static const uint8_t clouds[16] = { 3,6,7,2,1,5,0,4,0,5,1,2,7,6,2,7 };
	const bool dust = (cockpit.scraping == SCRAPING_DUST);

	for (int i = count - 1; i >= 0; i--)
	{
		Spark &s = cockpit.sparks[i];
		const SparkPlace before = s.new_place.shown ? s.new_place : s.old_place;
		s.cloud = clouds[(i - race.updates) & 15];
		s.new_place.shown = false;
		if (!ShowSpark(s, &s.old_place))
			continue;
		if (before.shown)
		{
			s.old_place.from_x = before.x;
			s.old_place.from_y = before.y;
		}
		s.dy += 2;
		s.y += s.dy;
		s.x += s.dx;
	}
	for (int i = count - 1; i >= 0; i--)
	{
		Spark &s = cockpit.sparks[i];
		if ((s.y >= 0) && (s.y < VIEW_HEIGHT))
			continue;
		s.dy = -1 - ((strength >> (dust ? 1 : 2)) + (Random() & 7));
		s.x = dust ? Random() : 64 + (Random() & 0x7f);
		s.y = (dust ? 118 : 119) + (Random() & 7);
		s.dx = (s.x - 128) >> 3;
		ShowSpark(s, &s.new_place);
	}
}

// Dust beside the road; sparks when the bottom of the car touches it
static void Scrape( void )
{
	const int speed = car.last_speed >> 8;
	int strength, period;

	cockpit.scraping = SCRAPING_NOTHING;
	if (!car.chains && car.off_track)
	{
		cockpit.scraping = SCRAPING_DUST;
		strength = std::min(speed, 16);
		period = 450 + (Random() & 0x1c);
	}
	else if ((car.edge_side || car.wreck_height) && !car.off_track && (speed >= 1))
	{
		cockpit.scraping = SCRAPING_SPARKS;
		strength = std::min(speed, 50);
		period = 170 + ((strength >> 1) ^ 0x1f) * 4;
		Random();
	}
	else
		return;

	if (!car.touching_road)
	{
		ClearSparks();
		return;
	}
	PlayCarSound(cockpit.scraping == SCRAPING_DUST ? SOUND_OFF_ROAD : SOUND_WRECK, 64, period);
	MoveSparks(cockpit.scraping == SCRAPING_DUST ? CLOUDS : SPARKS, strength);
}

static void DrawSpark( AmigaScreen &canvas, int x, int y )
{
	// in the original, its right half stays in the same group of 16 pixels
	const int right = (x & ~15) + ((x + 1) & 15);
	canvas.Plot(x, y, YELLOW);
	canvas.Plot(right, y, YELLOW);
	canvas.Plot(x, y - 1, YELLOW);
	canvas.Plot(right, y - 1, WHITE);
}

static void DrawCloud( AmigaScreen &canvas, int cloud, int x, int y )
{
	static const int centre[8] = { 0x20,0x20,0x20,0x28,0x18,0x20,0x20,0x20 };
	const AmigaPart &p = amiga_parts[PART_DUST + cloud];
	const int left = std::max(0, VIEW_X - (x - centre[cloud]));
	const int width = std::min(p.width, VIEW_X + VIEW_WIDTH - (x - centre[cloud])) - left;
	const int height = std::min(p.height, VIEW_Y + VIEW_HEIGHT - y);
	canvas.Draw(pictures.Picture("parts"), p.x + left, p.y, width, height, x - centre[cloud] + left, y);
}

static void DrawSparks( AmigaScreen &canvas, float tick_part )
{
	if (cockpit.scraping == SCRAPING_NOTHING)
		return;
	const int count = (cockpit.scraping == SCRAPING_DUST) ? CLOUDS : SPARKS;
	for (int i = count * 2 - 1; i >= 0; i--)
	{
		const Spark &s = cockpit.sparks[i % count];
		const SparkPlace &place = (i >= count) ? s.old_place : s.new_place;
		if (!place.shown)
			continue;
		const int x = VIEW_X + Between(place.from_x, place.x, tick_part);
		const int y = VIEW_Y + Between(place.from_y, place.y, tick_part);
		if (cockpit.scraping == SCRAPING_DUST)
			DrawCloud(canvas, s.cloud, x, y);
		else
			DrawSpark(canvas, x, y);
	}
}

int CountDustRows( void )
{
	int rows = 0;

	for (int i = 0; (cockpit.scraping == SCRAPING_DUST) && (i < CLOUDS); i++)
	{
		const Spark &s = cockpit.sparks[i];
		const int height = amiga_parts[PART_DUST + s.cloud].height;
		if (s.old_place.shown)
			rows += std::min(height, VIEW_HEIGHT - s.old_place.y);
		if (s.new_place.shown)
			rows += std::min(height, VIEW_HEIGHT - s.new_place.y);
	}
	return rows;
}


/*	======================================================================================= */
/*	Roll cage: holes and crack																*/
/*	======================================================================================= */

static int HolePart( int place )
{
	if (place < roll_cage.holes_left)
		return PART_NO_HOLE;
	return ((place == roll_cage.holes_left) && (roll_cage.smash == SMASH_UPDATES)) ? PART_SMASH : PART_HOLE;
}

// The holes are 24 pixels apart: every other one starts in the middle of a word
static void DrawHole( AmigaScreen &canvas, int place )
{
	canvas.DrawPart(HolePart(place) + (place & 1), (3 * place + 6) / 2 * 16, 0);
}

static void DrawHoles( AmigaScreen &canvas )
{
	for (int place = 0; place < HOLES; place++)
		DrawHole(canvas, place);
}

static void DrawCrack( AmigaScreen &canvas )
{
	for (int i = 1; i <= roll_cage.crack; i++)
	{
		const int x = CRACK_X + i, y = roll_cage.lines[i];
		if (roll_cage.colours[i] == AMIGA_TRANSPARENT)
			continue;
		for (int line = 0; line < CRACK_LINES; line++)
			if (!(roll_cage.covered[i] & (1 << line)))
				canvas.Plot(x, y - line, (line == CRACK_LINES - 1) ? roll_cage.colours[i] : BLACK);
	}
}

// The last hole is drawn over the crack
void CoverCrack( void )
{
	const int place = roll_cage.holes_left;

	pictures.Fill(0, 0, AMIGA_WIDTH, VIEW_Y, AMIGA_TRANSPARENT);
	DrawHole(pictures, place);
	for (int i = 1; i <= roll_cage.crack; i++)
		for (int line = 0; line < CRACK_LINES; line++)
			if ((roll_cage.lines[i] >= line) && (pictures.pixels[roll_cage.lines[i] - line][CRACK_X + i] != AMIGA_TRANSPARENT))
				roll_cage.covered[i] |= 1 << line;
}

// The crack looks for them in the picture of the roll cage
bool HoleInRollCage( int column, int line )
{
	pictures.Draw(pictures.Picture("car"), 0, 0, AMIGA_WIDTH, VIEW_Y, 0, 0);
	DrawHoles(pictures);
	return (pictures.pixels[line][CRACK_X + column] == BLACK);
}


/*	======================================================================================= */
/*	The whole picture																		*/
/*	======================================================================================= */

bool LoadCockpit( const std::string &folder )
{
	return pictures.LoadPictures(folder);
}

void ResetCockpit( void )
{
	memset(&cockpit, 0, sizeof(cockpit));
	cockpit.left_y = cockpit.right_y = cockpit.previous_left_y = cockpit.previous_right_y = LOWEST_WHEEL;
	cockpit.chains_y = cockpit.previous_chains_y = CHAINS_GONE;
	ClearSparks();
}

void UpdateCockpit( void )
{
	if (car.leaves_track)
		ClearSparks();
	car.leaves_track = false;
	Scrape();
	MoveChains();
	PlaceCockpitWheels();
	if (car.boosting)
		cockpit.flames = (cockpit.flames + 1) % 3;
}

static CockpitWheels WheelsAt( float tick_part )
{
	const CockpitWheels wheels =
	{
		Between(cockpit.previous_left_y, cockpit.left_y, tick_part),
		Between(cockpit.previous_right_y, cockpit.right_y, tick_part),
		cockpit.wheel_picture
	};
	return wheels;
}

CockpitWheels WheelsOnScreen( void )
{
	return WheelsAt(1.0f);
}

void DrawCockpit( AmigaScreen &canvas, float tick_part )
{
	canvas.Draw(pictures.Picture("car"), 0, 0, AMIGA_WIDTH, AMIGA_HEIGHT, 0, 0);
	DrawHoles(canvas);
	DrawCrack(canvas);
	canvas.Fill(SPEED_BAR_X, SPEED_BAR_Y, SPEED_BAR_WIDTH - 1, 2, BLACK);
	canvas.Fill(SPEED_BAR_X, SPEED_BAR_Y, race.speed_bar, 2, YELLOW);

	canvas.Fill(VIEW_X, VIEW_Y, VIEW_WIDTH, VIEW_HEIGHT, AMIGA_TRANSPARENT);
	DrawSparks(canvas, tick_part);
	DrawChains(canvas, tick_part);
	canvas.DrawPart(PART_LEFT_CORNER);
	canvas.DrawPart(PART_RIGHT_CORNER);

	const CockpitWheels wheels = WheelsAt(tick_part);
	DrawWheel(canvas, PART_RIGHT_WHEEL + wheels.picture, wheels.right_y);
	DrawWheel(canvas, PART_LEFT_WHEEL + WHEEL_PICTURES - 1 - wheels.picture, wheels.left_y);
	canvas.DrawPart(PART_ENGINE);
	canvas.DrawPart(PART_LEFT_EXHAUST);
	canvas.DrawPart(PART_RIGHT_EXHAUST);
	if (car.boosting)
	{
		canvas.DrawPart(cockpit.flames == 2 ? PART_LEFT_FLAMES_3 : PART_LEFT_FLAMES + cockpit.flames);
		canvas.DrawPart(cockpit.flames == 2 ? PART_RIGHT_FLAMES_3 : PART_RIGHT_FLAMES + cockpit.flames);
	}
}

void DrawWheelSprites( AmigaScreen &canvas, float tick_part )
{
	const CockpitWheels wheels = WheelsAt(tick_part);
	DrawWheelSprite(canvas, PART_RIGHT_WHEEL_SPRITE + wheels.picture, wheels.right_y);
	DrawWheelSprite(canvas, PART_LEFT_WHEEL_SPRITE + WHEEL_PICTURES - 1 - wheels.picture, wheels.left_y);
}
