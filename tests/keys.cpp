/**************************************************************************

    keys.cpp - The players choose their keys: in the menus, during a pause,
               and find them again in the file

 **************************************************************************/

#include <stdio.h>
#include <deque>
#include <fstream>
#include <SDL.h>
#include "../src/Controls.h"
#include "../src/Driving.h"
#include "../src/Keys.h"
#include "../src/RaceDisplay.h"
#include "pictures.h"

static int failures = 0;

#define CHECK( condition ) \
	do { if (!(condition)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); } } while (0)

static void Press( SDL_Keycode letter )
{
	SDL_Event event = SDL_Event();
	event.type = SDL_KEYDOWN;
	event.key.keysym.scancode = SDL_GetScancodeFromKey(letter);
	event.key.keysym.sym = letter;
	SDL_PushEvent(&event);
	ReadControls();
}

static int Pressed( SDL_Keycode letter )
{
	Press(letter);
	return TakeDriving();
}

static bool Same( const KeySet &a, const KeySet &b )
{
	for (int i = 0; i < KEY_USES; i++)
		if (!SameKey(a.key[i], b.key[i]))
			return false;
	return true;
}

// One key for each picture
class Player : public FrontEndHost
{
public:
	void Frame( const AmigaScreen &screen )
	{
		last = &screen;
		if (keys.empty())
			throw QuitGame();
		Press(keys.front());
		keys.pop_front();
	}
	double Time( void ) { return 0.0; }
	bool NextKey( KeyPress *key ) { return NextMenuKey(key); }
	void DrawPreview( AmigaScreen &, int, League, int ) {}
	RaceOutcome Race( const RaceSetup & ) { return RaceOutcome(); }

	std::deque<SDL_Keycode> keys;
	const AmigaScreen *last = NULL;
};

static void TestMenu( AmigaScreen &screen, const std::string &folder, const std::string &drawn )
{
	PlayersKeys keys(folder);
	Player player;
	const std::vector<std::string> one(1, "Helioth"), three = { "Ann", "Bob", "Cy" };

	// left with the letter a; the right keeps d
	player.keys = { SDLK_RETURN, SDLK_a, SDLK_ESCAPE };
	ShowKeys(player, screen, keys, one);
	CHECK(SameKey(keys.Of("Helioth").key[USE_LEFT], SDL_SCANCODE_A));
	CHECK(SameKey(keys.Of("helioth").key[USE_RIGHT], SDL_SCANCODE_D));
	CHECK(Same(keys.Of("Ann"), usual_keys));

	// the right with a: the left takes d.  P, F1 and Escape have another use
	player.keys = { SDLK_DOWN, SDLK_RETURN, SDLK_p, SDLK_F1, SDLK_a, SDLK_DOWN, SDLK_RETURN, SDLK_ESCAPE, SDLK_ESCAPE };
	ShowKeys(player, screen, keys, one);
	CHECK(player.keys.empty());
	CHECK(SameKey(keys.Of("Helioth").key[USE_LEFT], SDL_SCANCODE_D));
	CHECK(SameKey(keys.Of("Helioth").key[USE_RIGHT], SDL_SCANCODE_A));
	CHECK(SameKey(keys.Of("Helioth").key[USE_AHEAD_BOOST], SDL_SCANCODE_RETURN));

	// the third one of three people brakes with the space bar
	player.keys = { SDLK_LEFT, SDLK_RIGHT, SDLK_RIGHT, SDLK_RIGHT, SDLK_DOWN, SDLK_DOWN, SDLK_DOWN, SDLK_DOWN, SDLK_RETURN, SDLK_SPACE };
	try { ShowKeys(player, screen, keys, three); } catch (const QuitGame &) {}
	WritePicture(screen, screen.palette, drawn + "/keys.ppm");
	CHECK(SameKey(keys.Of("Cy").key[USE_BACK], SDL_SCANCODE_SPACE));
	UseKeys(keys.Of("Cy"));
	CHECK(Pressed(SDLK_SPACE) == DRIVE_BRAKE);
	CHECK(Pressed(SDLK_LSHIFT) == DRIVE_BOOST);
	UseKeys(usual_keys);
	CHECK(Pressed(SDLK_SPACE) == DRIVE_BOOST);

	// from the file
	const PlayersKeys again(folder);
	CHECK(Same(again.Of("Helioth"), keys.Of("Helioth")) && Same(again.Of("Cy"), keys.Of("Cy")) && Same(again.Of("Bob"), usual_keys));

	// the usual ones
	player.keys = { SDLK_DOWN, SDLK_DOWN, SDLK_DOWN, SDLK_DOWN, SDLK_DOWN, SDLK_DOWN, SDLK_RETURN, SDLK_ESCAPE };
	ShowKeys(player, screen, keys, one);
	CHECK(Same(keys.Of("Helioth"), usual_keys) && Same(PlayersKeys(folder).Of("Helioth"), usual_keys));
}

static void TestNames( void )
{
	CHECK(KeyName(usual_keys.key[USE_LEFT]) == "S" && KeyName(usual_keys.key[USE_AHEAD_BOOST]) == "Return");
	CHECK(KeyName(usual_keys.key[USE_BACK]) == "Backslash");		// on the keyboard which SDL makes up
	CHECK(KeyName(SDL_SCANCODE_0) == "0" && KeyName(SDL_SCANCODE_RSHIFT) == "Right Shift");
	for (int place = 1; place < SDL_NUM_SCANCODES; place++)
	{
		const std::string name = KeyName(place);
		CHECK(!name.empty() && name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 +-./:;=>?@_") == std::string::npos);
	}
}

static void TestFile( const std::string &folder )
{
	std::ofstream(folder + "/keys.txt") << "Stunt Car Racer keys 1\n"
		"4 7 40 42 49 Good one\n4 4 40 42 49 Twice\n4 7 40 42 Short\n4 7 40 42 9999 Far\n\n-115 -100 40 42 49 Letters\n4 7 40 42 49 \n";
	const PlayersKeys keys(folder);
	CHECK(SameKey(keys.Of("GOOD ONE").key[USE_LEFT], SDL_SCANCODE_A));
	CHECK(Same(keys.Of("Twice"), usual_keys) && Same(keys.Of("Short"), usual_keys) && Same(keys.Of("Far"), usual_keys));
	CHECK(Same(keys.Of("Letters"), usual_keys));
	std::ofstream(folder + "/keys.txt") << "Something else\n4 7 40 42 49 Good one\n";
	CHECK(Same(PlayersKeys(folder).Of("Good one"), usual_keys));
	std::ofstream(folder + "/keys.txt", std::ios::binary) << "Stunt Car Racer keys 1\r\n4 7 40 42 49 Good one\r\n";
	CHECK(SameKey(PlayersKeys(folder).Of("Good one").key[USE_LEFT], SDL_SCANCODE_A));
}

static void Answer( KeyQuestions &questions, SDL_Keycode key )
{
	while (questions.Asking() && std::string(questions.Prompt()).find("KEYS") != std::string::npos)
		questions.Wait(0.05);
	Press(key);
	questions.Wait(0.05);
	questions.Wait(0.2);
}

static void TestPause( AmigaScreen &screen, const std::string &drawn )
{
	static const SDL_Keycode five[KEY_USES] = { SDLK_LEFTBRACKET, SDLK_RIGHTBRACKET, SDLK_q, SDLK_SPACE, SDLK_RCTRL };
	KeyQuestions questions;

	UseKeys(usual_keys);
	CHECK(!questions.Asking());
	questions.Start();
	screen.SetColours(screen.Picture("car"));
	screen.origin_y = 0;
	screen.Clear(1);
	DrawPause(screen, questions.Prompt(), "Esc Cancel");
	WritePicture(screen, screen.palette, drawn + "/define_keys.ppm");
	for (int i = 0; i < KEY_USES; i++)
	{
		Answer(questions, SDLK_o);						// it has another use
		Answer(questions, i ? five[i - 1] : SDLK_ESCAPE);	// twice the same one
		Answer(questions, five[i]);
	}
	CHECK(std::string(questions.Prompt()) == "VERIFY! KEYS ");
	CHECK(Same(KeysInUse(), usual_keys));				// not before the end
	Answer(questions, five[0]);
	Answer(questions, five[2]);
	CHECK(std::string(questions.Prompt()) == "<FAULT!<FOUND");
	questions.Wait(1.0);
	CHECK(std::string(questions.Prompt()) == "DEFINE! KEYS ");
	for (int i = 0; i < 2 * KEY_USES; i++)
		Answer(questions, five[i % KEY_USES]);
	CHECK(!questions.Asking());
	CHECK(Pressed(SDLK_LEFTBRACKET) == DRIVE_LEFT && Pressed(SDLK_RIGHTBRACKET) == DRIVE_RIGHT);
	CHECK(Pressed(SDLK_q) == (DRIVE_ACCELERATE | DRIVE_BOOST) && Pressed(SDLK_SPACE) == (DRIVE_BRAKE | DRIVE_BOOST));
	CHECK(Pressed(SDLK_RCTRL) == DRIVE_BRAKE && Pressed(SDLK_s) == 0 && Pressed(SDLK_UP) == DRIVE_ACCELERATE);

	questions.Start();
	Answer(questions, SDLK_w);
	questions.Cancel();
	CHECK(!questions.Asking() && Pressed(SDLK_w) == 0);
}

int main( int argc, char **argv )
{
	if (argc < 3)
		return 2;
	const std::string data = argv[1], drawn = argv[2], folder = drawn + "/keys";
	AmigaScreen screen;

	SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
	if (SDL_Init(SDL_INIT_VIDEO) != 0)
	{
		printf("%s\n", SDL_GetError());
		return 1;
	}
	CHECK(screen.LoadPictures(data + "/pictures"));
	screen.Show("title");
	screen.origin_y = -8;
	screen.SetColours(screen.Picture("title"));
	TestMenu(screen, folder, drawn);
	TestFile(folder);
	TestNames();
	TestPause(screen, drawn);
	SDL_Quit();
	printf("%-14s %s\n", "keys", failures ? "FAILED" : "good");
	return failures ? 1 : 0;
}
