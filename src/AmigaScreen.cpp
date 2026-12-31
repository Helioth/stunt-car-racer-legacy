/**************************************************************************

    AmigaScreen.cpp - The 320 x 200, 16 colour screen of the Amiga

 **************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "AmigaScreen.h"
#include "Files.h"
#include "Inflate.h"

/*	========= */
/*	Constants */
/*	========= */

// Printed by tools/extract_amiga.py, in the order of the original
const AmigaPart amiga_parts[NUM_AMIGA_PARTS] =
{
	{   0,   0,  32,  58, 256, 119 },		// 0
	{  32,   0,  32,  58, 256, 119 },		// 1
	{  64,   0,  32,  58, 256, 119 },		// 2
	{  96,   0,  32,  58,  32, 119 },		// 3
	{ 128,   0,  32,  58,  32, 119 },		// 4
	{ 160,   0,  32,  58,  32, 119 },		// 5
	{ 192,   0,  64,  28,  32, 123 },		// 6
	{ 256,   0,  64,  28,  32, 123 },		// 7
	{   0,  58,  64,  28, 224, 123 },		// 8
	{  64,  58,  64,  28, 224, 123 },		// 9
	{   0,  86, 256,  21,  32, 123 },		// 10
	{ 256,  86,  32,  15,  32, 144 },		// 11
	{ 288,  86,  32,  15, 256, 144 },		// 12
	{   0, 107,  16,   6,  32,  16 },		// 13
	{  16, 107,  16,   6, 272,  16 },		// 14
	{  32, 107,  16,   8,  96, 190 },		// 15
	{  48, 107,  16,   8,  96, 190 },		// 16
	{  64, 107,  16,   8, 208, 190 },		// 17
	{  80, 107,  16,   8, 208, 190 },		// 18
	{  96, 107,  16,   8,  64,  16 },		// 19
	{ 112, 107,  16,   8,  64,  24 },		// 20
	{ 128, 107,  16,   8, 240,  16 },		// 21
	{ 144, 107,  16,   8, 240,  24 },		// 22
	{ 160, 107,  32,   8,  64,   0 },		// 23
	{ 192, 107,  32,   8,  64,   0 },		// 24
	{ 224, 107,  32,   8,  64,   0 },		// 25
	{ 256, 107,  32,   8,  64,   0 },		// 26
	{ 288, 107,  32,   8,  64,   0 },		// 27
	{   0, 115,  32,   8,  64,   0 },		// 28
	{  32, 115,  64,  34,   0,   0 },		// 29
	{  96, 115,  64,  31,   0,   0 },		// 30
	{ 160, 115,  64,  38,   0,   0 },		// 31
	{ 224, 115,  80,  36,   0,   0 },		// 32
	{   0, 153,  48,  28,   0,   0 },		// 33
	{  48, 153,  64,  34,   0,   0 },		// 34
	{ 112, 153,  64,  34,   0,   0 },		// 35
	{ 176, 153,  64,  36,   0,   0 },		// 36
	{ 240, 153,  16,  16, 272, 119 },		// 37
	{ 256, 153,  16,  16, 272, 119 },		// 38
	{ 272, 153,  16,  16, 272, 119 },		// 39
	{ 288, 153,  16,  16,  32, 119 },		// 40
	{ 304, 153,  16,  16,  32, 119 },		// 41
	{   0, 189,  16,  16,  32, 119 },		// 42
	{  16, 189,  16,  16, 272, 119 },		// 43
	{  32, 189,  16,  16, 272, 119 },		// 44
	{  48, 189,  16,  16, 272, 119 },		// 45
	{  64, 189,  16,  16,  32, 119 },		// 46
	{  80, 189,  16,  16,  32, 119 },		// 47
	{  96, 189,  16,  16,  32, 119 },		// 48
	{ 112, 189,  64,  28,  32, 123 },		// 49
	{ 176, 189,  64,  28, 224, 123 },		// 50
	{ 240, 189,  64,  28, 128,  27 },		// 51
};

// The inside of the wooden frame
#define MENU_X		(32)
#define MENU_Y		(65)
#define MENU_WIDTH	(224)
#define MENU_HEIGHT	(127)

// Menu bars: first line of each style in the menu picture, behind the frame
static const int bar_line[] = { 95, 119, 143, 167, 71 };

// Portrait (numbered from the top, column after column) of each driver in the picture
#define PORTRAIT_WIDTH	(80)
#define PORTRAIT_HEIGHT	(55)
#define PORTRAIT_TOP	(12)
static const int portrait_of_driver[] = { 3, 7, 11, 9, 6, 8, 10, 4, 0, 1, 5, 2 };


/*	======================================================================================= */
/*	Pictures: PNG files with a palette, of which the colour numbers are kept				*/
/*	======================================================================================= */

static uint32_t Big32( const uint8_t *p )
{
	return (static_cast<uint32_t>(p[0]) << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

static bool Unfilter( uint8_t *data, int row_bytes, int rows )
{
	// one byte per pixel at most: the pixel on the left is always the previous byte
	for (int y = 0; y < rows; y++)
	{
		uint8_t *line = data + y * (row_bytes + 1);
		const uint8_t *above = y ? line - row_bytes : NULL;	// first byte after its filter
		int filter = *line++;
		if (filter > 4) return false;
		for (int x = 0; x < row_bytes; x++)
		{
			int left = x ? line[x-1] : 0, up = above ? above[x] : 0, corner = (x && above) ? above[x-1] : 0;
			int add = 0;
			if (filter == 1) add = left;
			else if (filter == 2) add = up;
			else if (filter == 3) add = (left + up) / 2;
			else if (filter == 4)
			{
				int p = left + up - corner;
				int a = abs(p - left), b = abs(p - up), c = abs(p - corner);
				add = (a <= b && a <= c) ? left : (b <= c ? up : corner);
			}
			line[x] = static_cast<uint8_t>(line[x] + add);
		}
	}
	return true;
}

bool AmigaPicture::Load( const std::string &file )
{
	std::vector<uint8_t> data, packed;
	FILE *f = OpenToRead(file);
	if (f)
	{
		uint8_t buffer[4096];
		size_t n;
		while ((n = fread(buffer, 1, sizeof(buffer), f)) > 0)
			data.insert(data.end(), buffer, buffer + n);
		fclose(f);
	}
	if (data.size() < 33 || memcmp(&data[1], "PNG", 3) != 0)
	{
		printf("Cannot read picture %s\n", file.c_str());
		return false;
	}

	int depth = 0;
	memset(palette, 0, sizeof(palette));
	for (size_t at = 8; at + 12 <= data.size(); )
	{
		uint32_t size = Big32(&data[at]);
		const uint8_t *type = &data[at+4], *body = &data[at+8];
		if (size > data.size() - at - 12) break;
		if (!memcmp(type, "IHDR", 4) && size >= 13)
		{
			width = static_cast<int>(Big32(body));
			height = static_cast<int>(Big32(body + 4));
			depth = body[8];
			if (body[9] != 3 || body[12] != 0 || depth > 8 || width < 1 || width > 4096 || height < 1 || height > 4096)
			{
				printf("%s: not a picture with a palette\n", file.c_str());
				return false;
			}
		}
		else if (!memcmp(type, "PLTE", 4))
		{
			for (uint32_t i = 0; i < AMIGA_COLOURS && i*3+2 < size; i++)
			{
				palette[i].r = body[i*3];
				palette[i].g = body[i*3+1];
				palette[i].b = body[i*3+2];
			}
		}
		else if (!memcmp(type, "IDAT", 4))
			packed.insert(packed.end(), body, body + size);
		at += size + 12;
	}

	const int row_bytes = (width * depth + 7) / 8;
	std::vector<uint8_t> raw;
	const bool good = depth && Inflate(packed, &raw) && (raw.size() >= static_cast<size_t>((row_bytes + 1) * height)) &&
					  Unfilter(&raw[0], row_bytes, height);
	if (good)
	{
		pixels.resize(width * height);
		for (int y = 0; y < height; y++)
		{
			const uint8_t *line = &raw[y * (row_bytes + 1) + 1];
			for (int x = 0; x < width; x++)
				pixels[y*width + x] = (line[x*depth/8] >> (8 - depth - (x*depth & 7))) & ((1 << depth) - 1);
		}
	}
	else
		printf("Cannot unpack picture %s\n", file.c_str());
	return good;
}


/*	======================================================================================= */
/*	Pictures																				*/
/*	======================================================================================= */

AmigaScreen::AmigaScreen() : column(0), row(0), column_fine_x(0), row_fine_y(0),
	text_colour(MENU_WHITE), background(-1), narrow(false), origin_y(0)
{
	memset(pixels, 0, sizeof(pixels));
	memset(palette, 0, sizeof(palette));
	memset(target, 0, sizeof(target));
}

bool AmigaScreen::LoadPictures( const std::string &folder )
{
	static const char *names[] = { "loading", "title", "people", "hallfame", "preview", "car",
								   "won", "lost", "wreck", "promotion", "font", "parts" };
	pictures.clear();
	for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
	{
		Named n;
		n.name = names[i];
		if (!n.picture.Load(folder + "/" + names[i] + ".png"))
			return false;
		pictures.push_back(n);
	}
	return true;
}

const AmigaPicture &AmigaScreen::Picture( const char *name ) const
{
	static const AmigaPicture none;
	for (size_t i = 0; i < pictures.size(); i++)
		if (pictures[i].name == name)
			return pictures[i].picture;
	return none;
}

void AmigaScreen::Clear( int colour )
{
	memset(pixels, colour, sizeof(pixels));
}

void AmigaScreen::Plot( int x, int y, int colour )
{
	if (x >= 0 && x < AMIGA_WIDTH && y >= 0 && y < AMIGA_HEIGHT)
		pixels[y][x] = static_cast<uint8_t>(colour);
}

void AmigaScreen::Fill( int x, int y, int width, int height, int colour )
{
	for (int j = 0; j < height; j++)
		for (int i = 0; i < width; i++)
			Plot(x + i, y + j, colour);
}

void AmigaScreen::Draw( const AmigaPicture &source, int sx, int sy, int width, int height, int x, int y )
{
	for (int j = 0; j < height; j++)
	{
		if (sy + j < 0 || sy + j >= source.height) continue;
		for (int i = 0; i < width; i++)
		{
			if (sx + i < 0 || sx + i >= source.width) continue;
			uint8_t colour = source.pixels[(sy+j) * source.width + sx + i];
			if (colour != AMIGA_TRANSPARENT)
				Plot(x + i, y + j, colour);
		}
	}
}

void AmigaScreen::Show( const char *name )
{
	Draw(Picture(name), 0, 0, AMIGA_WIDTH, AMIGA_HEIGHT, 0, 0);
	memcpy(target, Picture(name).palette, sizeof(target));
}

void AmigaScreen::DrawPart( int part )
{
	DrawPart(part, amiga_parts[part].screen_x, amiga_parts[part].screen_y);
}

void AmigaScreen::DrawPart( int part, int x, int y )
{
	const AmigaPart &p = amiga_parts[part];
	Draw(Picture("parts"), p.x, p.y, p.width, p.height, x, y);
}


/*	======================================================================================= */
/*	Text																					*/
/*	======================================================================================= */

void AmigaScreen::Locate( int c, int r, int fine_x, int fine_y )
{
	column = c;
	row = r;
	column_fine_x = fine_x;
	row_fine_y = fine_y;
}

void AmigaScreen::PrintCharacter( unsigned char c )
{
	if (c < 32 || c > 126) c = ' ';
	c = static_cast<unsigned char>(c - 32);

	const int cell = narrow ? 6 : 7;
	const int x = column * cell + column_fine_x, y = row * 8 + row_fine_y + origin_y;
	const AmigaPicture &font = Picture("font"), &title = Picture("title");

	for (int j = 0; j < 8; j++)
		for (int i = 0; i < cell; i++)
		{
			bool set;
			if (narrow)
			{
				// these letters are hidden in the menu picture, 32 to a row and one row every 24 lines
				int at = (87 + (c / 32) * 24 + j) * title.width + 32 + (c % 32) * 6 + i;
				set = at < static_cast<int>(title.pixels.size()) && (title.pixels[at] & 1);
			}
			else
				set = !font.pixels.empty() && font.pixels[(c / 16 * 8 + j) * font.width + c % 16 * 8 + i];
			if (set)
				Plot(x + i, y + j, text_colour);
			else if (background >= 0)
				Plot(x + i, y + j, background);
		}
	column++;
}

void AmigaScreen::Print( const std::string &text )
{
	for (size_t i = 0; i < text.size(); i++)
		PrintCharacter(static_cast<unsigned char>(text[i]));
}


/*	======================================================================================= */
/*	Menus																					*/
/*	======================================================================================= */

void AmigaScreen::ClearMenu( void )
{
	// the first two lines leave the beginning of the title alone
	Fill(MENU_X + 32, MENU_Y, MENU_WIDTH - 32, 2, MENU_GREY);
	Fill(MENU_X, MENU_Y + 2, MENU_WIDTH, MENU_HEIGHT - 2, MENU_GREY);
}

void AmigaScreen::Bar( int bar_row, BarStyle style, int rows )
{
	const AmigaPicture &title = Picture("title");
	int y = bar_row * 8 - 9;
	Draw(title, MENU_X, bar_line[style], MENU_WIDTH, style == BAR_TALL ? 25 : 17, MENU_X, y);
	for (int i = 1; i < rows; i++)
		Draw(title, MENU_X, bar_line[style] + 1, MENU_WIDTH, 16, MENU_X, y + 1 + i * 8);
	text_colour = MENU_BLACK;
	Locate(5, bar_row, 0, 4);
}

void AmigaScreen::Portrait( int driver, int x, int y, bool cut_corners )
{
	int n = portrait_of_driver[driver], margin = cut_corners ? 2 : 0;
	Draw(Picture("people"), n / 3 * PORTRAIT_WIDTH + margin, PORTRAIT_TOP + n % 3 * PORTRAIT_HEIGHT,
		 PORTRAIT_WIDTH - 2 * margin, PORTRAIT_HEIGHT, x + margin, y);
}


/*	======================================================================================= */
/*	Fades: every colour moves by one step of the Atari ST (3 bits) at a time				*/
/*	======================================================================================= */

void AmigaScreen::SetColours( const AmigaColour *colours )
{
	memcpy(palette, colours, sizeof(palette));
	memcpy(target, colours, sizeof(target));
}

void AmigaScreen::FadeTo( const AmigaColour *colours )
{
	memcpy(target, colours, sizeof(target));
}

void AmigaScreen::FadeOut( AmigaColour colour )
{
	for (int i = 0; i < AMIGA_COLOURS; i++)
		target[i] = colour;
}

static bool StepComponent( uint8_t &value, uint8_t wanted )
{
	if (value == wanted) return false;
	int level = value ? (value / 17 - 1) / 2 : 0;		// 0 to 7
	level += (wanted > value) ? 1 : -1;
	int next = (level > 0) ? (level * 2 + 1) * 17 : 0;
	if ((wanted > value) ? (next > wanted) : (next < wanted))
		next = wanted;
	value = static_cast<uint8_t>(next);
	return true;
}

bool AmigaScreen::FadeStep( void )
{
	bool changed = false;
	for (int i = 0; i < AMIGA_COLOURS; i++)
	{
		changed |= StepComponent(palette[i].r, target[i].r);
		changed |= StepComponent(palette[i].g, target[i].g);
		changed |= StepComponent(palette[i].b, target[i].b);
	}
	return changed;
}
