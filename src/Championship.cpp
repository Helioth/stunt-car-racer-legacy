/**************************************************************************

    Championship.cpp - Rules of the game for several people, as in the Amiga version

 **************************************************************************/

#include <algorithm>
#include <sstream>
#include "AmigaMath.h"
#include "Championship.h"

Championship::Championship() : round(0), turn(0), last_draw(0), last_racer(0)
{
	Restart();
}

void Championship::NewGame( const std::vector<std::string> &names )
{
	people.clear();
	for (size_t i = 0; i < names.size() && i < MAX_COMPETITORS; i++)
	{
		people.push_back(Competitor());
		people.back().name = names[i].substr(0, NAME_LENGTH);
	}
	round = turn = 0;
	Restart();
}

void Championship::Restart( void )
{
	for (int i = 0; i < Count(); i++)
	{
		Competitor &c = people[i];
		c.raced = c.wins = c.best_laps = 0;
		c.holes_left = MAX_HOLES;
		c.lap_time = c.race_time = NO_TIME;
	}
	season = 0;
	for (int i = 0; i < ROUNDS_PER_SEASON; i++)
		opponents[i] = Season::FirstPosition(0);
}

// Division 4 always has the same two drivers.  In the others they are drawn: never twice the same
// one in a row, even from one season to the next one
void Championship::StartSeason( int division )
{
	for (int i = 0; i < ROUNDS_PER_SEASON; i++)
	{
		int place = ROUNDS_PER_SEASON - 1 - i;
		if (division != 0)
			place = last_draw = (last_draw + 1 + (Random() & 1)) % DRIVERS_PER_DIVISION;
		opponents[i] = Season::FirstPosition(division) + place;
	}
}

void Championship::StartRound( int number )
{
	round = number;
	turn = 0;
	for (int i = 0; i < Count(); i++)
		people[i].lap_time = people[i].race_time = NO_TIME;
}

const Competitor &Championship::Racer( void ) const
{
	return people[std::min(turn, Count() - 1)];
}

void Championship::EndRace( bool won, bool best_lap, int lap_time, int race_time, int holes_left )
{
	Competitor &c = people[turn];
	for (int i = 0; i < NUM_DRIVERS + 1; i++)
		Random();		// the original draws the strength of the other drivers, who do not race
	c.raced++;
	c.wins += won;
	c.best_laps += best_lap;
	c.lap_time = std::min(lap_time, NO_TIME);
	c.race_time = std::min(race_time, NO_TIME);
	c.holes_left = std::min(c.holes_left, holes_left);
	last_racer = turn;
}

void Championship::AbandonRace( void )
{
	EndRace(false, false, NO_TIME, NO_TIME, MAX_HOLES);
}

int Championship::PracticeHoles( void ) const
{
	return (last_racer < Count()) ? people[last_racer].holes_left : MAX_HOLES;
}

int Championship::BestRace( void ) const
{
	int best = NOBODY;
	for (int i = 0, time = NO_TIME; i < Count(); i++)
		if (people[i].race_time < time)
			time = people[best = i].race_time;
	return best;
}

int Championship::BestLap( void ) const
{
	int best = NOBODY;
	for (int i = 0, time = NO_TIME; i < Count(); i++)
		if (people[i].lap_time < time)
			time = people[best = i].lap_time;
	return best;
}

void Championship::GiveBonus( void )
{
	const int race = BestRace(), lap = BestLap();
	if (race != NOBODY)
		people[race].wins++;
	if (lap != NOBODY)
		people[lap].best_laps++;
}

void Championship::EndSeason( void )
{
	if (++season == SEASONS_IN_CHAMPIONSHIP)
		Restart();
}

std::vector<int> Championship::Order( void ) const
{
	std::vector<int> order;
	for (int i = 0; i < Count(); i++)
		order.push_back(i);
	std::stable_sort(order.begin(), order.end(), [this]( int a, int b )
	{
		const Competitor &first = people[a], &second = people[b];
		return first.Points() != second.Points() ? first.Points() > second.Points() : first.wins > second.wins;
	});
	return order;
}


/*	======================================================================================= */
/*	File: one value per line with its name, then one line per person						*/
/*	======================================================================================= */

#define CHAMPIONSHIP_HEADER	"Stunt Car Racer championship 1"
#define MOST_RACES			(1000000)

std::string Championship::Write( int division, League league ) const
{
	std::ostringstream out;
	out << CHAMPIONSHIP_HEADER "\n" << "super_league " << static_cast<int>(league) << "\ndivision " << division << "\nseason " << season << '\n';
	for (int i = 0; i < Count(); i++)
	{
		const Competitor &c = people[i];
		out << "driver " << c.raced << ' ' << c.wins << ' ' << c.best_laps << ' ' << c.holes_left << ' ' << c.name << '\n';
	}
	return out.str();
}

static bool ReadCompetitor( std::istream &values, Competitor *c )
{
	*c = Competitor();
	c->lap_time = c->race_time = NO_TIME;
	if (!(values >> c->raced >> c->wins >> c->best_laps >> c->holes_left)) return false;
	std::getline(values, c->name);
	if (!c->name.empty()) c->name.erase(0, 1);	// the space before it
	// a race gives one win and one best lap, and the round once more
	return CleanName(c->name, NAME_LENGTH) && c->raced >= 0 && c->raced <= MOST_RACES &&
		c->wins >= 0 && c->wins <= 2 * c->raced && c->best_laps >= 0 && c->best_laps <= 2 * c->raced &&
		c->holes_left >= 0 && c->holes_left <= MAX_HOLES;
}

bool Championship::Read( const std::string &text, int *division, League *league )
{
	std::istringstream in(text);
	std::string line, word;
	std::vector<Competitor> read;
	int super = -1, read_division = -1, read_season = -1;

	if (!std::getline(in, line) || line != CHAMPIONSHIP_HEADER) return false;
	while (std::getline(in, line))
	{
		std::istringstream values(line);
		values >> word;
		if (word == "super_league") values >> super;
		else if (word == "division") values >> read_division;
		else if (word == "season") values >> read_season;
		else if (word == "driver")
		{
			Competitor c;
			if (!ReadCompetitor(values, &c)) return false;
			read.push_back(c);
		}
	}
	if ((super != 0 && super != 1) || read_division < 0 || read_division >= NUM_DIVISIONS ||
		read_season < 0 || read_season >= SEASONS_IN_CHAMPIONSHIP ||
		read.size() < MIN_COMPETITORS || read.size() > MAX_COMPETITORS)
		return false;

	people = read;
	season = read_season;
	round = turn = 0;
	*division = read_division;
	*league = super ? SUPER_LEAGUE : STANDARD_LEAGUE;
	return true;
}
