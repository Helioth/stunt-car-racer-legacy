/**************************************************************************

    RaceDisplay.cpp - What the original writes over the cockpit: laps,
                      boost, distance, times, lights and messages

 **************************************************************************/

#include <stdio.h>
#include "Cockpit.h"
#include "Driving.h"
#include "Race.h"
#include "RaceDisplay.h"

#define TEXT_BLACK		(0)
#define TEXT_WHITE		(15)

static void PrintDigit( AmigaScreen &canvas, int column, int row, int fine_x, int fine_y, char c )
{
	canvas.Locate(column, row, fine_x, fine_y);
	canvas.Print(std::string(1, c));
}

// The times are not on the columns of the text
static void PrintAtPixel( AmigaScreen &canvas, int x, int y, char c )
{
	canvas.Locate(0, 0, x, y);
	canvas.Print(std::string(1, c));
}

static void PrintTime( AmigaScreen &canvas, int y, int time, bool hundredths )
{
	PrintAtPixel(canvas, 237, y, static_cast<char>('0' + time / 6000));
	PrintAtPixel(canvas, 243, y, ':');
	PrintAtPixel(canvas, 248, y, static_cast<char>('0' + time / 1000 % 6));
	PrintAtPixel(canvas, 255, y, static_cast<char>('0' + time / 100 % 10));
	PrintAtPixel(canvas, 261, y - 2, '.');
	if (hundredths)
	{
		PrintAtPixel(canvas, 266, y, static_cast<char>('0' + time / 10 % 10));
		PrintAtPixel(canvas, 273, y, static_cast<char>('0' + time % 10));
	}
}

// '<' moves by half a character, '!' starts the second line
static void DrawPrompt( AmigaScreen &canvas, const char *text, bool two_lines )
{
	int x = 19 * 7 + 3, y = 4 * 8 + (two_lines ? 0 : 5);

	for (const char *c = text; *c; c++)
	{
		if (*c == '!')
		{
			x = 19 * 7 + 3;
			y = 5 * 8 + 2;
		}
		else if (*c == '<')
			x += 4;
		else
		{
			PrintAtPixel(canvas, x, y, *c);
			x += 8;
		}
	}
}

static void DrawTimes( AmigaScreen &canvas )
{
	const int first_line = 22 * 8 + 2, second_line = 23 * 8 + 4;

	if (race.shown_time != RACE_NOT_SHOWN)
		PrintTime(canvas, first_line, race.shown_time, race.shown_time_in_full);
	if (race.shown_best_lap != RACE_NOT_SHOWN)
		PrintTime(canvas, second_line, race.shown_best_lap, true);
}

static void DrawRacePrompt( AmigaScreen &canvas )
{
	canvas.text_colour = race.shown_in_white ? TEXT_WHITE : TEXT_BLACK;
	switch (race.shown_prompt)
	{
	case PROMPT_DROP_START:	DrawPrompt(canvas, " DROP !<START", true);	break;
	case PROMPT_PRESS_FIRE:	DrawPrompt(canvas, "<PRESS! FIRE ", true);	break;
	case PROMPT_WRECK:		DrawPrompt(canvas, "<WRECK", false);		break;
	case PROMPT_RACE_WON:	DrawPrompt(canvas, " RACE !< WON  ", true);	break;
	case PROMPT_RACE_LOST:	DrawPrompt(canvas, " RACE ! LOST ", true);	break;
	case PROMPT_LAPS_OVER:	DrawPrompt(canvas, " LAPS ! OVER ", true);	break;
	default: break;
	}
}

void DrawRaceDisplay( AmigaScreen &canvas, bool paused, float tick_part, bool wheel_sprites )
{
	canvas.SetColours(canvas.Picture("car"));
	canvas.origin_y = 0;
	canvas.narrow = false;
	canvas.background = -1;
	canvas.text_colour = TEXT_BLACK;

	DrawCockpit(canvas, tick_part);
	if (wheel_sprites)
		DrawWheelSprites(canvas, tick_part);

	PrintDigit(canvas, 5, 22, 2, 2, 'L');
	if (race.lap[PLAYER] > 0)
		PrintDigit(canvas, 6, 22, 3, 2, static_cast<char>('0' + race.lap[PLAYER]));
	PrintDigit(canvas, 8, 22, 4, 2, 'B');
	if (car.boost_left < road.boost)		// the units are only shown once one has been used
	{
		PrintDigit(canvas, 9, 22, 5, 2, static_cast<char>('0' + car.boost_left / 10));
		PrintDigit(canvas, 10, 22, 6, 2, static_cast<char>('0' + car.boost_left % 10));
	}

	char distance[8];
	snprintf(distance, sizeof(distance), "%c%04d", race.opponent_behind ? '-' : ' ', race.distance % 10000);
	for (int i = 0; race.distance_known && (i < 5); i++)
		PrintDigit(canvas, 6 + i, 23, 2 + i, 4, distance[i]);

	DrawTimes(canvas);
	canvas.DrawPart(race.winning ? PART_FLAG_BRIGHT : PART_FLAG_DULL);
	canvas.DrawPart(race.shown_best_by_player ? PART_WATCH_BRIGHT : PART_WATCH_DULL);

	if (paused || race.waits_for_fire)
		canvas.DrawPart(PART_MESSAGE_PANEL);
	canvas.text_colour = TEXT_BLACK;
	if (paused)
		DrawPrompt(canvas, "PAUSED", false);
	else
		DrawRacePrompt(canvas);
}

void DrawPause( AmigaScreen &canvas, const char *prompt, const std::string &help )
{
	if (prompt)
	{
		canvas.DrawPart(PART_MESSAGE_PANEL);
		canvas.text_colour = TEXT_BLACK;
		DrawPrompt(canvas, prompt, true);
	}

	// white letters with a black edge, over the landscape
	const int x = AMIGA_WIDTH / 2 - static_cast<int>(help.size()) * 7 / 2, y = 60;
	for (int i = 0; i < 9; i++)
	{
		canvas.text_colour = (i == 8) ? TEXT_WHITE : TEXT_BLACK;
		const int edge = (i < 4) ? i : i + 1;		// the middle one of the nine is the last one
		canvas.Locate(0, 0, x + ((i == 8) ? 0 : edge % 3 - 1), y + ((i == 8) ? 0 : edge / 3 - 1));
		canvas.Print(help);
	}
}
