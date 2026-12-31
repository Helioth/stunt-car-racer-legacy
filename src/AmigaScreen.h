/**************************************************************************

    AmigaScreen.h - The 320 x 200, 16 colour screen of the Amiga

    Everything which the original draws in two dimensions (menus, pictures,
    cockpit) is drawn here with its own pictures, extracted from the disk by
    tools/extract_amiga.py, and its own coordinates.  Nothing here knows about
    the window: Display.cpp shows the result.

 **************************************************************************/

#ifndef _AMIGA_SCREEN
#define _AMIGA_SCREEN

#include <stdint.h>
#include <string>
#include <vector>

#define AMIGA_WIDTH			(320)
#define AMIGA_HEIGHT		(200)
#define AMIGA_COLOURS		(16)
#define AMIGA_TRANSPARENT	(16)
#define AMIGA_PINK			(17)	// colour of the wheel sprites, $C88

// Colours of the menus
#define MENU_BLACK	(0)
#define MENU_WHITE	(1)
#define MENU_GREY	(3)
#define MENU_ORANGE	(15)

struct AmigaColour
{
	uint8_t r, g, b;
};

struct AmigaPicture
{
	int width, height;
	std::vector<uint8_t> pixels;	// colour numbers, AMIGA_TRANSPARENT where nothing is drawn
	AmigaColour palette[AMIGA_COLOURS];

	AmigaPicture() : width(0), height(0) {}
	bool Load( const std::string &file );	// indexed PNG
};

// Rectangles of data/pictures/parts.png
struct AmigaPart
{
	int x, y, width, height;	// in parts.png
	int screen_x, screen_y;
};

// Their numbers in the original
enum AmigaPartNumber
{
	PART_RIGHT_WHEEL = 0,			// 3 pictures
	PART_LEFT_WHEEL = 3,			// 3, in the other direction
	PART_LEFT_FLAMES = 6,			// 2, the third one is further
	PART_RIGHT_FLAMES = 8,
	PART_ENGINE = 10,
	PART_LEFT_EXHAUST = 11,
	PART_RIGHT_EXHAUST = 12,
	PART_LEFT_CORNER = 13,
	PART_RIGHT_CORNER = 14,
	PART_FLAG_BRIGHT = 15,
	PART_FLAG_DULL = 16,
	PART_WATCH_BRIGHT = 17,
	PART_WATCH_DULL = 18,
	PART_LEFT_CHAIN_TOP = 19,
	PART_LEFT_CHAIN_BOTTOM = 20,
	PART_RIGHT_CHAIN_TOP = 21,
	PART_RIGHT_CHAIN_BOTTOM = 22,
	PART_HOLE = 23,					// 2 pictures each: they start on every eighth pixel
	PART_SMASH = 25,
	PART_NO_HOLE = 27,
	PART_DUST = 29,					// 8 clouds
	PART_RIGHT_WHEEL_SPRITE = 37,	// 3
	PART_LEFT_WHEEL_SPRITE = 40,	// 3
	PART_HIGH_WHEEL_SPRITES = 6,	// from the previous ones to those of a raised wheel
	PART_LEFT_FLAMES_3 = 49,
	PART_RIGHT_FLAMES_3 = 50,
	PART_MESSAGE_PANEL = 51,
	NUM_AMIGA_PARTS
};

enum BarStyle
{
	BAR_PRESSED = 0,	// brown
	BAR_SELECTED = 1,	// orange
	BAR_NORMAL = 2,		// grey
	BAR_TALL = 3,		// grey, 25 lines
	BAR_RECORD = 4		// green
};

class AmigaScreen
{
public:
	AmigaScreen();

	bool LoadPictures( const std::string &folder );
	const AmigaPicture &Picture( const char *name ) const;

	void Clear( int colour );
	void Show( const char *name );				// copies a picture and takes its colours
	void Draw( const AmigaPicture &source, int sx, int sy, int width, int height, int x, int y );
	void DrawPart( int part );
	void DrawPart( int part, int x, int y );
	void Plot( int x, int y, int colour );
	void Fill( int x, int y, int width, int height, int colour );

	// Text.  A character cell is 7 x 8 pixels (6 x 8 with the narrow letters of the portraits)
	void Locate( int column, int row, int fine_x = 0, int fine_y = 0 );
	void Print( const std::string &text );
	void PrintAt( int column, int row, const std::string &text ) { Locate(column, row); Print(text); }

	int column, row;
	int column_fine_x, row_fine_y;	// print.fine.x and print.fine.y
	int text_colour;
	int background;					// colour behind the letters, or -1 for none
	bool narrow;
	int origin_y;					// the menus print one row higher than the numbers say

	// Menus
	void ClearMenu( void );
	void Bar( int row, BarStyle style, int rows = 1 );
	void Portrait( int driver, int x, int y, bool cut_corners = false );

	// Fade.  Returns FALSE when the colours have been reached
	void SetColours( const AmigaColour *colours );
	void SetColours( const AmigaPicture &picture ) { SetColours(picture.palette); }
	void FadeTo( const AmigaColour *colours );
	void FadeOut( AmigaColour colour );
	bool FadeStep( void );

	uint8_t pixels[AMIGA_HEIGHT][AMIGA_WIDTH];
	AmigaColour palette[AMIGA_COLOURS];
	AmigaColour target[AMIGA_COLOURS];

private:
	void PrintCharacter( unsigned char c );

	struct Named { std::string name; AmigaPicture picture; };
	std::vector<Named> pictures;
};

extern const AmigaPart amiga_parts[NUM_AMIGA_PARTS];

#endif	/* _AMIGA_SCREEN */
