/**************************************************************************

    ChampionshipScreens.cpp - The tables of the game for several people

 **************************************************************************/

#include "Screens.h"

#define TITLE_ROW			(9)
#define TABLE_COLUMN		(5)
#define TABLE_TEXT			(4)		// the letters are in the middle of the lines of a bar
#define FIRST_SKY_COLUMN	(3)		// of a portrait
#define LAST_SKY_COLUMN		(74)
#define FIRST_SKY_LINE		(1)
#define LAST_SKY_LINE		(42)
#define SKY_COLOUR			(11)

// The sky behind the helmet, in the order of the races.  The first one keeps the blue of the picture
static const int sky_colours[MAX_COMPETITORS] = { SKY_COLOUR, 9, 15, 4, 1, 14, 2, 5 };

// The larger the table, the higher it starts below the bonus points
static const int bonus_row[MAX_COMPETITORS] = { 12, 12, 12, 12, 11, 11, 10, 10 };
static const int times_row[MAX_COMPETITORS] = { 19, 19, 19, 18, 17, 16, 15, 15 };

void Screens::ColourPortrait( int competitor, int x, int y )
{
	const int colour = sky_colours[competitor];
	for (int line = y + FIRST_SKY_LINE; line <= y + LAST_SKY_LINE; line++)
	{
		int left = x + FIRST_SKY_COLUMN, right = x + LAST_SKY_COLUMN;
		while (left <= right && screen.pixels[line][left] == SKY_COLOUR)
			screen.Plot(left++, line, colour);
		while (right > left && screen.pixels[line][right] == SKY_COLOUR)
			screen.Plot(right--, line, colour);
	}
}

void Screens::TableLine( const std::string &line )
{
	const int row = screen.row;
	screen.text_colour = MENU_BLACK;
	screen.Locate(TABLE_COLUMN, row, 0, TABLE_TEXT);
	screen.Print(line);
	screen.Locate(TABLE_COLUMN, row + 1);
}

void Screens::ResultsTable( void )
{
	MenuPicture();
	Heading(season.league, season.division);
	screen.PrintAt(14, 11, "RESULTS TABLE");
	if (championship->FinalSeason())
	{
		screen.text_colour = MENU_ORANGE;
		screen.Locate(14, 12, 0, 4);
		screen.Print("FINAL SEASON");
		screen.text_colour = MENU_WHITE;
	}
	screen.PrintAt(6, 14, "DRIVER     RACED WIN LAP  PTS");
	screen.Bar(16, BAR_NORMAL, championship->Count());
	const std::vector<int> order = championship->Order();
	for (size_t i = 0; i < order.size(); i++)
	{
		const Competitor &c = championship->people[order[i]];
		TableLine(Name13(PLAYER_DRIVER + order[i]) + Number(c.raced, 3) + Number(c.wins, 4) + Number(c.best_laps, 4) + Number(c.Points(), 5));
	}
}

void Screens::TimesLines( int row, int fine_y, int bar_row )
{
	screen.text_colour = MENU_WHITE;
	screen.Locate(6, row, 0, fine_y);
	screen.Print("DRIVER      BEST-LAP RACE-TIME");
	screen.Bar(bar_row, BAR_NORMAL, championship->Count());
	const std::vector<int> order = championship->Order();
	for (size_t i = 0; i < order.size(); i++)
	{
		const Competitor &c = championship->people[order[i]];
		TableLine(Name13(PLAYER_DRIVER + order[i]) + " " + FormatTime(c.lap_time) + "  " + FormatTime(c.race_time));
	}
}

void Screens::TimesTable( void )
{
	MenuPicture();
	Heading(season.league, season.division);
	TrackLine(11, Season::Track(season.division, championship->round));
	TimesLines(14, 0, 16);
}

void Screens::BonusPoints( void )
{
	const int last = championship->Count() - 1, row = bonus_row[last], race = championship->BestRace(), lap = championship->BestLap();

	MenuPicture();
	screen.PrintAt(11, TITLE_ROW, "TRACK BONUS POINTS");
	TrackLine(row, Season::Track(season.division, championship->round), last >= 5 ? 4 : 0);
	screen.Bar(row + 2, BAR_PRESSED, 2);
	TableLine("Race Time: " + (race != NOBODY ? Name13(PLAYER_DRIVER + race) + " 2pts" : ""));
	TableLine("Best Lap : " + (lap != NOBODY ? Name13(PLAYER_DRIVER + lap) + " 1pt" : ""));
	TimesLines(times_row[last], (last == 5 || last == 6) ? 4 : 0, times_row[last] + (last == 7 ? 1 : 2));
}
