/**************************************************************************

    Main.cpp - Stunt Car Racer Legacy

 **************************************************************************/

#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include <SDL.h>
#include "Controls.h"
#include "Display.h"
#include "Driving.h"
#include "FrontEnd.h"
#include "Game.h"
#include "Sound.h"
#include "Voices.h"

#define TITLE				"Stunt Car Racer Legacy"

#ifdef __APPLE__
void RemoveServicesMenu( void );		// in Mac.mm
#endif

static const char usage[] =
	"Usage: stuntcarracer [options]\n"
	"  -f, --fullscreen   fill the screen (" FULL_SCREEN_KEYS " changes it at any time)\n"
	"  -a, --amiga        the pixels of the Amiga, and only the pictures which it showed\n"
	"  -r, --rough        no smooth edges, for a slow graphics card\n"
	"  -s, --silent       no sound\n"
	"  -h, --help         this text\n"
	"  -v, --version      which one it is\n"
	"      --check        draw a few pictures and leave: does it work here?\n";

struct Options
{
	bool full_screen, amiga_view, rough, silent, help, version, check;
};

static bool ReadOptions( int count, char **words, Options *options )
{
	const struct { const char *letter, *word; bool *option; } known[] =
	{
		{ "-f", "--fullscreen", &options->full_screen },	{ "-a", "--amiga", &options->amiga_view },
		{ "-r", "--rough", &options->rough },				{ "-s", "--silent", &options->silent },
		{ "-h", "--help", &options->help },					{ "-v", "--version", &options->version },
		{ "", "--check", &options->check }
	};

	for (int i = 1; i < count; i++)
	{
		bool found = !strncmp(words[i], "-psn_", 5);		// macOS may add it when it starts an application for the first time
		for (size_t n = 0; n < sizeof(known) / sizeof(known[0]); n++)
			if (!strcmp(words[i], known[n].letter) || !strcmp(words[i], known[n].word))
				*known[n].option = found = true;
		if (!found)
		{
			fprintf(stderr, "Unknown option: %s\n%s", words[i], usage);
			return false;
		}
	}
	return true;
}

// The pictures, the tracks and the sounds are beside the program
static std::string DataFolder( void )
{
	std::string folder = "./";
	if (char *base = SDL_GetBasePath())
	{
		folder = base;
		SDL_free(base);
	}
	return folder + "data";
}

static void ShowIcon( const std::string &file )
{
	AmigaPicture picture;
	if (!strcmp(SDL_GetPlatform(), "Mac OS X") || !picture.Load(file))		// there the application has its own one
		return;
	std::vector<uint32_t> pixels(picture.pixels.size());
	for (size_t i = 0; i < pixels.size(); i++)
	{
		const int number = picture.pixels[i];
		if (number >= AMIGA_COLOURS)
			continue;
		const uint8_t bytes[4] = { picture.palette[number].r, picture.palette[number].g, picture.palette[number].b, 255 };
		memcpy(&pixels[i], bytes, 4);
	}
	SetWindowIcon(&pixels[0], picture.width, picture.height);
}

static int Play( const Options &options )
{
	const std::string data = DataFolder();
	Game game(options.amiga_view, SaveFolder::Default());
	FrontEnd menus(game, data + "/pictures", SaveFolder::Default());

	if (!menus.Ready() || !game.Load(data))
	{
		fprintf(stderr, "The pictures or the tracks are missing in %s\n", data.c_str());
		return 1;
	}
	if (!OpenWindow(TITLE, options.full_screen, !options.rough))
		return 1;
	ShowIcon(data + "/icon.png");
	if (!options.silent && LoadSounds(data + "/sounds") && OpenSound())
		car_sound_player = PlaySound;
	OpenControls();
	try
	{
		if (options.check)
			game.Check();
		else
			menus.Run();
	}
	catch (const QuitGame &)
	{
	}
	CloseControls();
	CloseSound();
	CloseWindow();
	return 0;
}

int main( int count, char **words )
{
	Options options = Options();

	if (!ReadOptions(count, words, &options))
		return 2;
	if (options.help)
	{
		fputs(usage, stdout);
		return 0;
	}
	if (options.version)
	{
		puts(TITLE " " VERSION);
		return 0;
	}
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) != 0)
	{
		fprintf(stderr, "%s\n", SDL_GetError());
		return 1;
	}
#ifdef __APPLE__
	RemoveServicesMenu();
#endif
	if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
		fprintf(stderr, "No sound: %s\n", SDL_GetError());
	const int result = Play(options);
	SDL_Quit();
	return result;
}
