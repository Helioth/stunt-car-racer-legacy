/**************************************************************************

    Screens.cpp - The menus and pictures of the Amiga version

    Positions, colours and texts are those of the original program.

 **************************************************************************/

#include <stdio.h>
#include <string.h>
#include <algorithm>
#include "Screens.h"

// Column of the name of each track, centred under the pictures
static const int track_column[NUM_LEAGUE_TRACKS] = { 15, 13, 16, 16, 16, 15, 16, 13 };

// Tracks in the order of the Hall of Fame
static const int hall_track[NUM_LEAGUE_TRACKS] = { 5, 4, 7, 6, 3, 1, 2, 0 };
static const char *const hall_letters[NUM_LEAGUE_TRACKS] = { "DB", "SJ", "RC", "HJ", "BR", "SS", "HB", "LR" };

std::string Pad( const std::string &text, size_t width )
{
	std::string s = text.substr(0, width);
	return s + std::string(width - s.size(), ' ');
}

std::string Number( int value, int width )
{
	char text[16];
	snprintf(text, sizeof(text), "%*d", width, value);
	return text;
}

const std::string &Screens::DriverName( int driver ) const
{
	if (driver >= PLAYER_DRIVER && SeveralPeople())
		return championship->people[driver - PLAYER_DRIVER].name;
	return season.DriverName(driver);
}

// A driver's name as the original stored it: a space, then twelve characters
std::string Screens::Name13( int driver ) const
{
	return " " + Pad(DriverName(driver), NAME_LENGTH);
}

void Screens::MenuPicture( void )
{
	screen.Show("title");
	screen.origin_y = -8;
	screen.background = -1;
	screen.narrow = false;
	screen.ClearMenu();
	screen.text_colour = MENU_WHITE;
	screen.Locate(0, 0);
}

void Screens::Corner( const char *text )
{
	screen.text_colour = MENU_ORANGE;
	screen.PrintAt(35 - static_cast<int>(strlen(text)), 11, text);
	screen.text_colour = MENU_WHITE;
}

void Screens::Heading( League league, int division )
{
	screen.text_colour = MENU_ORANGE;
	if (SeveralPeople())
		screen.PrintAt(10, 9, "DRIVERS CHAMPIONSHIP");
	else if (league == SUPER_LEAGUE)
		screen.PrintAt(12, 9, "SUPER DIVISION " + Number(Season::DivisionNumber(division)));
	else
		screen.PrintAt(15, 9, "DIVISION " + Number(Season::DivisionNumber(division)));
	screen.text_colour = MENU_WHITE;
}

void Screens::Title( bool heading )
{
	MenuPicture();
	if (heading)
		Heading(season.league, season.division);
}

void Screens::Menu( const std::vector<std::string> &items, int selected, bool pressed, bool heading, const char *corner, const char *keys )
{
	Title(heading);
	screen.PrintAt(17, 11, "SELECT");
	Corner(corner);
	screen.text_colour = MENU_ORANGE;
	screen.PrintAt(5, 11, keys);
	screen.text_colour = MENU_WHITE;
	for (int i = 0; i < static_cast<int>(items.size()); i++)
	{
		screen.Bar(13 + i * 3, i != selected ? BAR_NORMAL : (pressed ? BAR_PRESSED : BAR_SELECTED));
		screen.Print(Number(i + 1) + ". " + items[i]);
	}
}

void Screens::Name( const std::string &typed, const char *corner )
{
	MenuPicture();
	Corner(corner);
	screen.PrintAt(18, 14, "NAME?");
	screen.Bar(16, BAR_NORMAL);
	for (int x = 106; x < 190; x++)
		screen.Plot(x, 133, 10);
	screen.background = 2;
	screen.Locate(14, 16, 0, 4);
	screen.Print(">" + typed);
	screen.background = -1;
}

// shift: the portrait is moved to the right and loses the grey line around it
void Screens::PortraitWithName( int driver, int x, int y, int shift )
{
	screen.Portrait(std::min(driver, PLAYER_DRIVER), x + shift, y, shift != 0);
	if (driver < PLAYER_DRIVER)
		return;		// the other names belong to the picture
	if (SeveralPeople())
		ColourPortrait(driver - PLAYER_DRIVER, x + shift, y);
	const std::string name = Pad(DriverName(driver), NAME_LENGTH);
	size_t blanks = 0;
	while (blanks < name.size() && name[name.size() - 1 - blanks] == ' ')
		blanks++;
	int old_origin = screen.origin_y, old_colour = screen.text_colour;
	screen.narrow = true;
	screen.origin_y = y + 44;
	screen.text_colour = MENU_WHITE;
	screen.Locate(static_cast<int>(blanks / 2), 0, x + shift + 3, 0);
	screen.Print(name.substr(0, NAME_LENGTH - blanks));
	screen.narrow = false;
	screen.origin_y = old_origin;
	screen.text_colour = old_colour;
}

void Screens::Drivers( void )
{
	screen.Show("people");
	screen.background = -1;
	for (int i = 0; i < NUM_DRIVERS; i++)
		PortraitWithName(season.driver_at[i], i / 3 * 80, 12 + i % 3 * 55);
}

void Screens::HallOfFameScreen( League league )
{
	screen.Show("hallfame");
	screen.origin_y = 0;
	screen.background = -1;
	if (league == SUPER_LEAGUE)
	{
		screen.text_colour = 7;
		screen.Locate(16, 5, 2);
		screen.Print("SUPER LEAGUE");
	}
	screen.text_colour = 8;
	screen.Locate(0, 7, 2);
	screen.Print("TRACK  DRIVER   LAP-TIME    DRIVER  RACE-TIME");
	for (int i = 0; i < NUM_LEAGUE_TRACKS; i++)
	{
		const TrackRecords &records = hall.tracks[league][hall_track[i]];
		screen.text_colour = 15;
		screen.Locate(0, 9 + i * 2, 1);
		screen.Print(hall_letters[i]);
		for (int kind = 0; kind < 2; kind++)
		{
			const Record &record = kind ? records.race : records.lap;
			screen.Locate(kind ? 25 : 3, 9 + i * 2, kind ? 2 : 4);
			screen.text_colour = 7;
			screen.Print(record.name.empty() ? "------------" : Pad(record.name, NAME_LENGTH));
			screen.text_colour = 15;
			screen.Locate(screen.column + 1, screen.row, kind ? 1 : 3);
			screen.Print(FormatTime(record.time));
		}
	}
}

void Screens::PreviewFrame( int track, bool instructions )
{
	screen.Show("preview");
	screen.origin_y = 0;
	screen.background = -1;
	screen.text_colour = 15;
	screen.Locate(track_column[track], 21, 0, 4);
	screen.Print(std::string("The ") + league_track_names[track]);
	screen.text_colour = 3;
	screen.PrintAt(1, 24, instructions ? "steer to rotate  fire to race  Esc to leave" : "");
}

void Screens::RaceNumber( int row, int fine_y, int race_number )
{
	screen.text_colour = MENU_WHITE;
	screen.Locate(14, row, 0, fine_y);
	const int races = SeveralPeople() ? championship->Count() * ROUNDS_PER_SEASON : RACES_PER_SEASON;
	screen.Print("RACE  " + Number(race_number + 1) + " of " + Number(races));
}

void Screens::TrackLine( int row, int track, int fine_y )
{
	// the heading of several people does not say in which league they are
	const bool super_league = SeveralPeople() && (season.league == SUPER_LEAGUE);
	screen.text_colour = MENU_ORANGE;
	screen.Locate(track_column[track] - (super_league ? 8 : 6), row, 0, fine_y);
	screen.Print(std::string("Track:  The ") + league_track_names[track]);
	if (super_league)
	{
		screen.Locate(33, row, 0, fine_y);
		screen.Print(" S.");
	}
}

void Screens::RecordLines( const TrackRecords &records, bool lap, bool race )
{
	const Record *lines[2] = { race ? &records.race : NULL, lap ? &records.lap : NULL };
	int row = screen.row;
	for (int i = 0; i < 2; i++)
		if (lines[i])
		{
			screen.Locate(5, row + i, 0, 4);
			screen.Print(i ? "Best Lap : " : "Race Time: ");
			screen.Print((lines[i]->name.empty() ? "------------" : Pad(lines[i]->name, NAME_LENGTH)) + " " + FormatTime(lines[i]->time));
		}
}

void Screens::RaceCard( const char *key, const char *what )
{
	int first, second, track = season.RaceTrack(), race = season.race;
	season.Pair(season.division, season.race, &first, &second);
	if (SeveralPeople())
	{
		first = championship->Driver();
		second = championship->Opponent();
		track = Season::Track(season.division, championship->round);
		race = championship->RaceNumber();
	}
	MenuPicture();
	Heading(season.league, season.division);
	RaceNumber(11, 0, race);
	screen.narrow = true;		// there is little room beside "RACE  10 of 16"
	screen.text_colour = MENU_ORANGE;
	screen.Locate(0, 11, 197);
	screen.Print(key);
	screen.Locate(0, 11, 212);
	screen.Print(what);
	screen.narrow = false;
	screen.text_colour = MENU_WHITE;
	screen.PrintAt(20, 15, "V");
	PortraitWithName(first, 48, 92);
	PortraitWithName(second, 160, 92);
	TrackLine(20, track);
	screen.Bar(22, BAR_RECORD, 2);
	RecordLines(hall.tracks[season.league][track], true, true);
}

void Screens::NewRecord( int track, League league, bool lap, bool race )
{
	MenuPicture();
	Heading(season.league, season.division);
	TrackLine(11, track);
	screen.text_colour = MENU_WHITE;
	screen.Locate(12, 15);
	screen.Print((lap && race) ? "New track records" : "New track record");
	screen.Bar(17, BAR_SELECTED, 2);
	RecordLines(hall.tracks[league][track], lap, race);
}

void Screens::Result( const RaceResult &result, int race_number )
{
	MenuPicture();
	Heading(season.league, season.division);
	RaceNumber(10, 4, race_number);
	screen.Bar(12, BAR_NORMAL);
	screen.Print(Name13(result.first) + " V " + Name13(result.second));
	screen.text_colour = MENU_WHITE;
	screen.Locate(17, 15);
	screen.Print("RESULT");
	screen.Locate(7, 16, 0, 4);
	screen.Print("Winner 2pts     Best Lap 1pt");
	PortraitWithName(result.winner, 48, 137);
	PortraitWithName(result.best_lap, 160, 137);
}

void Screens::StandingsScreen( const int order[DRIVERS_PER_DIVISION] )
{
	static const int x[DRIVERS_PER_DIVISION] = { 16, 96, 176 }, shift[DRIVERS_PER_DIVISION] = { 14, 9, 4 };
	static const char *const titles[4] = { " Raced  ", " Wins   ", " Laps   ", " Points " };
	static const int row[4] = { 19, 21, 22, 24 }, fine_y[4] = { 4, 0, 4, 0 };

	MenuPicture();
	Heading(season.league, season.division);
	for (int i = 0; i < DRIVERS_PER_DIVISION; i++)
		PortraitWithName(order[i], x[i], 86, shift[i]);
	screen.Draw(screen.Picture("title"), 256, 86, 2, 1, 256, 86);	// the post on the right stays in front
	screen.Draw(screen.Picture("title"), 257, 87, 1, 54, 257, 87);
	screen.text_colour = MENU_WHITE;
	screen.Locate(7, 10, 4, 4);
	screen.Print("First     Second     Third");
	for (int i = 0; i < DRIVERS_PER_DIVISION; i++)
	{
		const int driver = order[i];
		const int values[4] = { season.raced[driver], season.wins[driver], season.best_laps[driver], season.Points(driver) };
		for (int j = 0; j < 4; j++)
		{
			screen.Locate(4 + i * 11, row[j], 0, fine_y[j]);
			screen.text_colour = MENU_ORANGE;
			screen.Print(titles[j]);
			screen.text_colour = MENU_WHITE;
			screen.Print(Number(values[j], 2));
		}
	}
}

void Screens::ChangesScreen( const Season::Changes &changes, League old_league, int old_division )
{
	std::vector<std::string> lines;
	if (changes.champion)
		lines.push_back("EXCELLENT DRIVING - WELL DONE");
	if (changes.promoted >= 0)
		lines.push_back("Promotion for  " + Name13(changes.promoted));
	if (changes.to_super_league)
		lines.push_back("to the SUPER LEAGUE");
	if (changes.relegated >= 0)
		lines.push_back("Relegation for " + Name13(changes.relegated));

	MenuPicture();
	Heading(old_league, old_division);
	screen.PrintAt(15, 12, " CHANGES");
	for (size_t i = 0; i < lines.size(); i++)
	{
		screen.Bar(16 + static_cast<int>(i) * 3, BAR_NORMAL);
		screen.Print(lines[i]);
	}
}

void Screens::Lines( const std::vector<std::string> &lines )
{
	MenuPicture();
	for (size_t i = 0; i < lines.size(); i++)
	{
		screen.Locate(0, 13 + static_cast<int>(i) * 2, 144 - static_cast<int>(lines[i].size()) * 7 / 2);
		screen.Print(lines[i]);
	}
}

void Screens::Slots( bool saving, const std::vector<SaveSlot> &slots, int selected, const std::string &typed, const char *message,
					 const char *keys )
{
	MenuPicture();
	screen.text_colour = MENU_ORANGE;
	screen.PrintAt(11, 9, saving ? "SAVE game position" : "LOAD game position");
	screen.Draw(screen.Picture("title"), 0, 64, AMIGA_WIDTH, 1, 0, 64);	// the menu begins below the dots of the letters
	for (int i = 0; i < static_cast<int>(slots.size()); i++)
	{
		std::string name = (i == selected && saving) ? typed : slots[i].name;
		name.resize(SAVE_NAME_LENGTH, '_');
		screen.Locate(6 + i / SLOTS_PER_COLUMN * 10, 11 + i % SLOTS_PER_COLUMN);
		if (i == selected)
		{
			screen.background = 2;
			screen.text_colour = MENU_BLACK;
			screen.Locate(screen.column - 1, screen.row);
			screen.Print(">");
		}
		for (size_t c = 0; c < name.size(); c++)
		{
			if (i != selected)
				screen.text_colour = (name[c] == '_') ? 11 : MENU_ORANGE;
			screen.Print(name.substr(c, 1));
		}
		screen.background = -1;
	}
	screen.text_colour = MENU_ORANGE;
	screen.PrintAt(5, 22, keys);
	screen.text_colour = MENU_WHITE;
	screen.PrintAt(8, 23, message);
}
