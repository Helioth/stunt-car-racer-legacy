/**************************************************************************

    Multiplayer.cpp - Game for several people: their names, then the seasons of
                      their championship

 **************************************************************************/

#include "FrontEnd.h"

// Escape goes one step back: to the last name, then to the menu before it.
// Returns FALSE when nobody plays
bool FrontEnd::EnterCompetitors( void )
{
	std::vector<std::string> names;
	std::string name;

	for (bool typing = true; names.size() < MAX_COMPETITORS;)
	{
		if (typing)
		{
			if (EnterName(&name))
				names.push_back(name);
			else if (names.empty())
				return false;
			name.clear();
			typing = false;
			continue;
		}
		switch (Menu({ "Enter another driver", "Continue", DivisionLine() }, 0, false, "Esc Back"))
		{
		case 0:
			typing = true;
			break;
		case 2:
			ChooseDivision();
			break;
		case BACK:
			name = names.back();
			names.pop_back();
			typing = true;
			break;
		case 1:
			if (names.size() >= MIN_COMPETITORS)
			{
				championship.NewGame(names);
				return true;
			}
			// the Amiga showed the same menu again without a word
			Message({ "A championship is for two", "to eight drivers.", "", "Press any key to continue" });
			break;
		}
	}
	championship.NewGame(names);
	return true;
}

// The Amiga has no choice: several people race in division 4, unless they load the saved game of one
// person, of which only the division and the league are then taken.  This is still possible
std::string FrontEnd::DivisionLine( void ) const
{
	return std::string("Race in ") + (season.league == SUPER_LEAGUE ? "SUPER " : "") + "DIVISION " + Number(Season::DivisionNumber(season.division));
}

void FrontEnd::ChooseDivision( void )
{
	const int number = Menu({ "Race in DIVISION 1", "Race in DIVISION 2", "Race in DIVISION 3", "Race in DIVISION 4" },
							Season::DivisionNumber(season.division) - 1, false, "Esc Back");
	if (number == BACK)
		return;
	const int league = Menu({ "Standard League", "Super League" }, season.league, false, "Esc Back");
	if (league == BACK)
		return;
	season.division = NUM_DIVISIONS - 1 - number;
	season.league = league ? SUPER_LEAGUE : STANDARD_LEAGUE;
}

void FrontEnd::ResultsTable( void )
{
	screens.ResultsTable();
	WaitFire();
}

// Returns FALSE when the round is abandoned
bool FrontEnd::ChampionshipRace( void )
{
	const int track = Season::Track(season.division, championship.round);
	const int driver = championship.Driver(), opponent = championship.Opponent();

	for (bool ready = false; !ready;)
	{
		if (!ShowRaceCard())
			return false;
		ready = Preview(track, season.league);
		if (!ready)
			ShowTitle(true);
	}

	bool lap, race;
	const RaceOutcome outcome = RaceOnTrack(track, season.league, opponent);
	const RaceResult result = { driver, opponent, outcome.won ? driver : opponent, outcome.best_lap ? driver : opponent };
	KeepRecords(outcome, track, season.league, &lap, &race);
	championship.EndRace(outcome.won, outcome.best_lap, outcome.lap_time, outcome.race_time, outcome.holes_left);

	Picture(outcome.won ? "won" : outcome.wrecked ? "wreck" : "lost");
	ShowTitle(true);
	if (lap || race)
	{
		screens.NewRecord(track, season.league, lap, race);
		WaitFire();
	}
	screens.Result(result, championship.RaceNumber());
	WaitFire();
	ResultsTable();
	screens.TimesTable();
	WaitFire();
	return true;
}

// One season.  When a round is abandoned the computer wins all that is left of it
void FrontEnd::PlayChampionship( void )
{
	practised = -1;
	championship.StartSeason(season.division);
	for (int round = 0; round < ROUNDS_PER_SEASON; round++)
	{
		championship.StartRound(round);
		for (bool abandoned = false; !championship.RoundIsOver(); championship.NextTurn())
		{
			if (!abandoned)
				abandoned = !ChampionshipRace();
			if (abandoned)
				championship.AbandonRace();
		}
		championship.GiveBonus();
		screens.BonusPoints();
		WaitFire();
		ResultsTable();
	}
	championship.EndSeason();
}

// The saved game says which one it is
bool FrontEnd::LoadGame( int slot )
{
	std::string game;
	Season loaded;

	if (!saves.Load(slot, &game))
		return false;
	if (championship.Read(game, &season.division, &season.league))
	{
		season_start = season;
		return true;
	}
	if (!loaded.Read(game))
		return false;
	if (championship.Empty())
		season = season_start = loaded;
	else
	{
		// see DivisionLine
		season.division = loaded.division;
		season.league = loaded.league;
	}
	return true;
}
