/**************************************************************************

    Keys.cpp - How the players choose their keys

 **************************************************************************/

#include <ctype.h>
#include <algorithm>
#include <sstream>
#include "Driving.h"
#include "Keys.h"

#define PROMPT_TIME		(0.9)		// seconds, as in the original
#define ANSWER_TIME		(0.1)
#define CHIME_VOLUME	(30)
#define MOST_PLAYERS	(100)


/*	======================================================================================= */
/*	Keys of each player																		*/
/*	======================================================================================= */

#define KEYS_HEADER		"Stunt Car Racer keys 1"
#define MOST_PLACES		(512)

static bool SameName( const std::string &a, const std::string &b )
{
	return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), []( char c, char d )
	{
		return toupper(static_cast<unsigned char>(c)) == toupper(static_cast<unsigned char>(d));
	});
}

PlayersKeys::PlayersKeys( const std::string &save_folder ) : folder(save_folder)
{
	std::string text;
	if (folder.LoadKeys(&text))
		Read(text);
}

KeySet PlayersKeys::Of( const std::string &name ) const
{
	for (size_t i = 0; i < players.size(); i++)
		if (SameName(players[i].name, name))
			return players[i].keys;
	return usual_keys;
}

void PlayersKeys::Set( const std::string &name, const KeySet &keys )
{
	const KeySet old = Of(name);
	if (std::equal(keys.key, keys.key + KEY_USES, old.key))
		return;
	players.erase(std::remove_if(players.begin(), players.end(), [&name]( const Player &p ) { return SameName(p.name, name); }), players.end());
	if (!std::equal(keys.key, keys.key + KEY_USES, usual_keys.key))
		players.push_back({ name, keys });
	if (players.size() > MOST_PLAYERS)
		players.erase(players.begin());
	folder.SaveKeys(Write());
}

std::string PlayersKeys::Write( void ) const
{
	std::ostringstream out;
	out << KEYS_HEADER "\n";
	for (size_t i = 0; i < players.size(); i++)
	{
		for (int use = 0; use < KEY_USES; use++)
			out << players[i].keys.key[use] << ' ';
		out << players[i].name << '\n';
	}
	return out.str();
}

// A line which is not understood is left out
void PlayersKeys::Read( const std::string &text )
{
	std::istringstream in(text);
	std::string line;

	if (!std::getline(in, line) || line != KEYS_HEADER)
		return;
	while (std::getline(in, line) && players.size() < MOST_PLAYERS)
	{
		std::istringstream values(line);
		Player player;
		bool good = true;
		for (int use = 0; use < KEY_USES; use++)
		{
			int &key = player.keys.key[use];
			good = good && (values >> key) && ((key > 0 && key < MOST_PLACES) || (key <= -'a' && key >= -'z'));
			for (int other = 0; good && other < use; other++)
				good = !SameKey(key, player.keys.key[other]);
		}
		if (good && values.get() == ' ' && std::getline(values, player.name) && player.name.size() <= NAME_LENGTH)
			players.push_back(player);
	}
}


/*	======================================================================================= */
/*	In the menus																			*/
/*	======================================================================================= */

#define MIDDLE			(144)			// of the menus
#define LABEL_LENGTH	(19)
#define KEY_LENGTH		(11)
#define HELP_COLOUR		(11)
static const int usual_line = KEY_USES;		// the line after the keys

static void Centred( AmigaScreen &screen, int row, const std::string &text, int colour )
{
	screen.text_colour = colour;
	screen.Locate(0, row, MIDDLE - static_cast<int>(text.size()) * 7 / 2);
	screen.Print(text);
}

static void DrawKeys( AmigaScreen &screen, const std::string &name, bool alone, const KeySet &keys, int selected, bool waiting, const char *message )
{
	static const char *const uses[] = { "Steer left", "Steer right", "Accelerate + boost", "Brake + boost", "Brake", "The usual keys" };

	screen.ClearMenu();
	Centred(screen, 9, "KEYS OF " + name, MENU_ORANGE);
	for (int i = 0; i <= usual_line; i++)
	{
		const bool chosen = (i == selected);
		std::string line = uses[i];
		if (i < KEY_USES)
			line += std::string(LABEL_LENGTH - line.size(), ' ') + ((chosen && waiting) ? "?" : KeyName(keys.key[i]).substr(0, KEY_LENGTH));
		screen.background = chosen ? 2 : -1;
		screen.text_colour = chosen ? MENU_BLACK : MENU_WHITE;
		screen.Locate(5, 11 + i + (i == usual_line));
		screen.Print(chosen ? ">" : " ");
		screen.Print(line + (chosen ? std::string(LABEL_LENGTH + KEY_LENGTH - line.size(), ' ') : ""));
	}
	screen.background = -1;
	Centred(screen, 19, "The arrows and Space drive too", HELP_COLOUR);
	Centred(screen, 20, "P pause       Esc leave a race", HELP_COLOUR);
	Centred(screen, 21, FULL_SCREEN_KEYS " full screen", HELP_COLOUR);
	if (!alone)
		Centred(screen, 22, "Left/Right another player", HELP_COLOUR);
	Centred(screen, 23, message, MENU_ORANGE);
}

static KeyPress WaitKey( FrontEndHost &host, const AmigaScreen &screen )
{
	KeyPress key;
	while (!host.NextKey(&key))
		host.Frame(screen);
	return key;
}

// A key has one use: the other one takes the key which is replaced
static void Choose( KeySet *keys, int use, int key )
{
	for (int i = 0; i < KEY_USES; i++)
		if (SameKey(keys->key[i], key))
			keys->key[i] = keys->key[use];
	keys->key[use] = key;
}

static void ChangeKey( FrontEndHost &host, AmigaScreen &screen, const std::string &name, bool alone, KeySet *keys, int use )
{
	const char *message = "Press the new key   Esc Cancel";
	int key = NO_KEY;

	TakePressedKey();
	while (key == NO_KEY || key == TAKEN_KEY)
	{
		DrawKeys(screen, name, alone, *keys, use, true, message);
		host.Frame(screen);
		KeyPress press;
		while (host.NextKey(&press))
			if (press.key == KEY_ESCAPE)
				return;
		key = TakePressedKey();
		if (key == TAKEN_KEY)
			message = "This key has another use";
	}
	Choose(keys, use, key);
	PlayCarSound(SOUND_CHIME, CHIME_VOLUME);
}

void ShowKeys( FrontEndHost &host, AmigaScreen &screen, PlayersKeys &players, const std::vector<std::string> &names )
{
	const bool alone = (names.size() < 2);
	int player = 0, selected = 0;

	for (;;)
	{
		KeySet keys = players.Of(names[player]);
		DrawKeys(screen, names[player], alone, keys, selected, false, "Return Change       Esc Back");
		const KeyPress press = WaitKey(host, screen);
		switch (press.key)
		{
		case KEY_ESCAPE:	return;
		case KEY_UP:		selected = std::max(selected - 1, 0); break;
		case KEY_DOWN:		selected = std::min(selected + 1, usual_line); break;
		case KEY_LEFT:		player = std::max(player - 1, 0); break;
		case KEY_RIGHT:		player = std::min(player + 1, static_cast<int>(names.size()) - 1); break;
		case KEY_FIRE:
			if (selected == usual_line)
			{
				players.Set(names[player], usual_keys);
				break;
			}
			ChangeKey(host, screen, names[player], alone, &keys, selected);
			players.Set(names[player], keys);
			break;
		}
	}
}


/*	======================================================================================= */
/*	During a pause																			*/
/*	======================================================================================= */

void KeyQuestions::Start( void )
{
	step = TITLE;
	again = false;
	left = PROMPT_TIME;
	question = 0;
}

void KeyQuestions::Wait( double seconds )
{
	const int key = TakePressedKey();

	left -= seconds;
	if (step == DONE || left > 0.0)
		return;
	if (step == FAULT)
	{
		Start();
		return;
	}
	step = QUESTION;
	if (question == KEY_USES)
	{
		if (again)
		{
			UseKeys(answers);
			step = DONE;
			return;
		}
		Start();
		again = true;
		return;
	}
	if (key == NO_KEY || key == TAKEN_KEY)
		return;
	if (again && !SameKey(key, answers.key[question]))
	{
		step = FAULT;
		left = PROMPT_TIME;
		return;
	}
	if (!again)
	{
		for (int i = 0; i < question; i++)
			if (SameKey(key, answers.key[i]))
				return;
		answers.key[question] = key;
	}
	PlayCarSound(SOUND_CHIME, CHIME_VOLUME);
	question++;
	left = ANSWER_TIME;
}

const char *KeyQuestions::Prompt( void ) const
{
	static const char *const questions[KEY_USES] = { "<STEER! LEFT ", "<STEER!<RIGHT", "<AHEAD!+BOOST", " BACK !+BOOST", " BACK " };

	switch (step)
	{
	case TITLE:		return again ? "VERIFY! KEYS " : "DEFINE! KEYS ";
	case QUESTION:	return questions[(left > 0.0) ? question - 1 : std::min(question, KEY_USES - 1)];
	case FAULT:		return "<FAULT!<FOUND";
	default:		return NULL;
	}
}
