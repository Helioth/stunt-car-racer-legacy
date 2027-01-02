/**************************************************************************

    Display.cpp - The window

    Everything is placed in 640 x 480 units, the shape of a television, in the
    largest rectangle of that shape which the window can hold.  Each Amiga pixel
    is first enlarged a whole number of times, then the picture is reduced to its
    place in the window: the pixels keep sharp and even edges whatever its size.

 **************************************************************************/

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include <SDL.h>
#include <SDL_opengl.h>
#include "Bands.h"
#include "Cockpit.h"
#include "Display.h"

#define WIDTH			(640)
#define HEIGHT			(480)
#define PIXEL_WIDTH		(2.0f)			// of the Amiga
#define PIXEL_HEIGHT	(2.4f)
#define LARGEST_SCALE	(6)
#define LARGEST_WINDOW	(960)			// lines
#define TITLE_BAR		(40)
#define PICTURES_PER_SECOND	(60)
#define CLOSE_TO_PINK	(12)			// in the palette of a race

static SDL_Window *window;
static SDL_GLContext context;
static bool vertical_sync;
static double picture_start;


/*	======================================================================================= */
/*	Window																					*/
/*	======================================================================================= */

double Seconds( void )
{
	return static_cast<double>(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency();
}

// The largest of these windows which leaves room for the panels of the desktop
static int WindowHeight( void )
{
	SDL_Rect usable;
	int height = HEIGHT;

	if (SDL_GetDisplayUsableBounds(0, &usable) == 0)
		while ((height < LARGEST_WINDOW) && ((height + 240) * 4 / 3 <= usable.w) && (height + 240 + TITLE_BAR <= usable.h))
			height += 240;
	return height;
}

static SDL_Window *MakeWindow( const char *title, bool full_screen, bool smooth_edges )
{
	Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | (full_screen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
	const int height = WindowHeight();
#ifdef __APPLE__
	flags |= SDL_WINDOW_ALLOW_HIGHDPI;		// all the pixels of a Retina screen
#endif

	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, smooth_edges ? 1 : 0);
	SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, smooth_edges ? 4 : 0);
	return SDL_CreateWindow(title, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, height * 4 / 3, height, flags);
}

bool OpenWindow( const char *title, bool full_screen, bool smooth_edges )
{
	window = MakeWindow(title, full_screen, smooth_edges);
	if (window)
		context = SDL_GL_CreateContext(window);
	if (!context && smooth_edges)
	{
		// some drivers cannot do it
		if (window)
			SDL_DestroyWindow(window);
		window = MakeWindow(title, full_screen, false);
		if (window)
			context = SDL_GL_CreateContext(window);
	}
	if (!context)
	{
		fprintf(stderr, "Cannot open the window: %s\n", SDL_GetError());
		return false;
	}
	SDL_ShowCursor(full_screen ? SDL_DISABLE : SDL_ENABLE);
	vertical_sync = (SDL_GL_SetSwapInterval(1) == 0) && (SDL_GL_GetSwapInterval() == 1);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	return true;
}

void SetWindowIcon( const uint32_t *pixels, int width, int height )
{
	SDL_Surface *icon = SDL_CreateRGBSurfaceWithFormatFrom(const_cast<uint32_t *>(pixels), width, height, 32, width * 4, SDL_PIXELFORMAT_RGBA32);
	if (!icon)
		return;
	SDL_SetWindowIcon(window, icon);
	SDL_FreeSurface(icon);
}

void ToggleFullScreen( void )
{
	const bool full_screen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
	SDL_SetWindowFullscreen(window, full_screen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
	SDL_ShowCursor(full_screen ? SDL_ENABLE : SDL_DISABLE);
}

void CloseWindow( void )
{
	if (context)
		SDL_GL_DeleteContext(context);
	if (window)
		SDL_DestroyWindow(window);
	context = NULL;
	window = NULL;
}

void BeginPicture( void )
{
	int width, height;

	picture_start = Seconds();
	SDL_GL_GetDrawableSize(window, &width, &height);
	const double scale = std::min(static_cast<double>(width) / WIDTH, static_cast<double>(height) / HEIGHT);
	const int w = static_cast<int>(WIDTH * scale + 0.5), h = static_cast<int>(HEIGHT * scale + 0.5);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	glViewport((width - w) / 2, (height - h) / 2, w, h);
}

static void WaitUntil( double time )
{
	const double left = time - Seconds();
	if (left > 0.0)
		SDL_Delay(static_cast<Uint32>(left * 1000.0));
}

// Never above 60 pictures per second, whatever the screen; when the screen gives the
// pace itself, at 60 pictures, the time is already spent and there is nothing to wait for
void EndPicture( void )
{
	const double time = 1.0 / PICTURES_PER_SECOND;

#ifdef __APPLE__
	// here SDL always shows the picture at the next refresh of the screen.  Where there are many more than 60 of
	// them per second, as on a MacBook Pro, some must go by first, always as many: else the movement is uneven
	static double shown;
	SDL_DisplayMode mode;
	if (vertical_sync)
	{
		if ((SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(window), &mode) == 0) && (mode.refresh_rate > 80))
			WaitUntil(shown + 0.75 * time);
		SDL_GL_SwapWindow(window);
		shown = Seconds();
		return;
	}
#endif
	SDL_GL_SwapWindow(window);
	WaitUntil(picture_start + time - (vertical_sync ? 0.002 : 0.0));
}


/*	======================================================================================= */
/*	Pictures																				*/
/*	======================================================================================= */

struct ShownScreen
{
	GLuint texture;
	int scale;
	uint8_t pixels[AMIGA_HEIGHT][AMIGA_WIDTH];
	AmigaColour palette[AMIGA_COLOURS];
};

static ShownScreen menu_screen, cockpit_screen;

static void Update( ShownScreen &shown, const AmigaScreen &screen )
{
	GLint viewport[4], largest = 0;
	glGetIntegerv(GL_VIEWPORT, viewport);
	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &largest);
	int scale = std::min((viewport[3] + AMIGA_HEIGHT - 1) / AMIGA_HEIGHT, LARGEST_SCALE);
	scale = std::max(1, std::min(scale, static_cast<int>(largest / AMIGA_WIDTH)));

	const bool created = (shown.texture == 0);
	if (created)
		glGenTextures(1, &shown.texture);
	glBindTexture(GL_TEXTURE_2D, shown.texture);
	if (!created && (shown.scale == scale) && !memcmp(shown.pixels, screen.pixels, sizeof(shown.pixels)) &&
		!memcmp(shown.palette, screen.palette, sizeof(shown.palette)))
		return;

	const int width = AMIGA_WIDTH * scale;
	static std::vector<uint32_t> buffer;
	buffer.resize(width * AMIGA_HEIGHT * scale);
	uint32_t colours[AMIGA_PINK + 1];
	for (int i = 0; i < AMIGA_COLOURS; i++)
	{
		const uint8_t bytes[4] = { screen.palette[i].r, screen.palette[i].g, screen.palette[i].b, 255 };
		memcpy(&colours[i], bytes, 4);
	}
	colours[AMIGA_TRANSPARENT] = 0;
	// this one is not in the palette: it fades with the closest colour, $D99
	const AmigaColour &close = screen.palette[CLOSE_TO_PINK];
	const uint8_t pink[4] = { std::min<uint8_t>(close.r, 0xcc), std::min<uint8_t>(close.g, 0x88), std::min<uint8_t>(close.b, 0x88), 255 };
	memcpy(&colours[AMIGA_PINK], pink, 4);
	for (int y = 0; y < AMIGA_HEIGHT; y++)
	{
		uint32_t *line = &buffer[y * scale * width], *out = line;
		for (int x = 0; x < AMIGA_WIDTH; x++)
			for (int i = 0; i < scale; i++)
				*out++ = colours[std::min<int>(screen.pixels[y][x], AMIGA_PINK)];
		for (int i = 1; i < scale; i++)
			memcpy(line + i * width, line, width * sizeof(uint32_t));
	}

	if (created || (shown.scale != scale))
	{
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, AMIGA_HEIGHT * scale, 0, GL_RGBA, GL_UNSIGNED_BYTE, &buffer[0]);
	}
	else
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, AMIGA_HEIGHT * scale, GL_RGBA, GL_UNSIGNED_BYTE, &buffer[0]);
	shown.scale = scale;
	memcpy(shown.pixels, screen.pixels, sizeof(shown.pixels));
	memcpy(shown.palette, screen.palette, sizeof(shown.palette));
}

static void Begin2D( void )
{
	glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glOrtho(0, WIDTH, HEIGHT, 0, -1, 1);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

static void End2D( void )
{
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();
	glPopAttrib();
}

static void DrawShown( ShownScreen &shown, const AmigaScreen &screen )
{
	Begin2D();
	glEnable(GL_TEXTURE_2D);
	Update(shown, screen);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	glBegin(GL_QUADS);
	glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, 0.0f);
	glTexCoord2f(1.0f, 0.0f); glVertex2f(WIDTH, 0.0f);
	glTexCoord2f(1.0f, 1.0f); glVertex2f(WIDTH, HEIGHT);
	glTexCoord2f(0.0f, 1.0f); glVertex2f(0.0f, HEIGHT);
	glEnd();
	glBindTexture(GL_TEXTURE_2D, 0);
	End2D();
}

void PresentAmigaScreen( const AmigaScreen &screen )
{
	// the borders of the Amiga screen have its colour 0
	const AmigaColour &border = screen.palette[0];
	glClearColor(border.r / 255.0f, border.g / 255.0f, border.b / 255.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	DrawShown(menu_screen, screen);
}

static void AddCorner( double x, double y )
{
	glVertex2f(static_cast<float>(x), static_cast<float>(y));
}

static void DrawFourCorners( const ViewPoint &a, const ViewPoint &b, const ViewPoint &c, const ViewPoint &d )
{
	AddCorner(a.x, a.y); AddCorner(b.x, b.y); AddCorner(c.x, c.y);
	AddCorner(a.x, a.y); AddCorner(c.x, c.y); AddCorner(d.x, d.y);
}

static void DrawShape( const ViewShape &shape )
{
	static std::vector<ViewBand> bands;

	CutIntoBands(shape.points, &bands);
	for (size_t i = 0; i < bands.size(); i++)
	{
		const ViewBand &b = bands[i];
		const ViewPoint corners[4] = { { b.top_left, b.top }, { b.top_right, b.top }, { b.bottom_right, b.bottom }, { b.bottom_left, b.bottom } };
		DrawFourCorners(corners[0], corners[1], corners[2], corners[3]);
	}
}

// As thick as a pixel of the Amiga
static void DrawLine( const ViewPoint &a, const ViewPoint &b )
{
	const bool across = fabs(b.x - a.x) > fabs(b.y - a.y);
	const double x = across ? 0.0 : 0.5, y = across ? 0.5 : 0.0;
	const ViewPoint p[4] = { { a.x - x, a.y - y }, { a.x + x, a.y + y }, { b.x + x, b.y + y }, { b.x - x, b.y - y } };
	DrawFourCorners(p[0], p[1], p[2], p[3]);
}

void PresentTrackView( const std::vector<ViewShape> &shapes, const AmigaColour palette[] )
{
	GLint viewport[4];
	glGetIntegerv(GL_VIEWPORT, viewport);

	Begin2D();
	glPushAttrib(GL_SCISSOR_BIT);
	glDisable(GL_TEXTURE_2D);
	glDisable(GL_BLEND);

	// one pixel more on each side, which the edges of the cockpit cover
	const float across = viewport[2] * PIXEL_WIDTH / WIDTH, down = viewport[3] * PIXEL_HEIGHT / HEIGHT;
	const int x1 = static_cast<int>(VIEW_X * across) - 1, x2 = static_cast<int>((VIEW_X + VIEW_WIDTH) * across) + 2;
	const int y1 = static_cast<int>(viewport[3] - (VIEW_Y + VIEW_HEIGHT) * down) - 1, y2 = static_cast<int>(viewport[3] - VIEW_Y * down) + 2;
	glScissor(viewport[0] + x1, viewport[1] + y1, x2 - x1, y2 - y1);
	glEnable(GL_SCISSOR_TEST);

	glScalef(PIXEL_WIDTH, PIXEL_HEIGHT, 1.0f);
	glTranslatef(VIEW_X, VIEW_Y, 0.0f);
	glBegin(GL_TRIANGLES);
	for (size_t i = 0; i < shapes.size(); i++)
	{
		const AmigaColour &colour = palette[shapes[i].colour];
		glColor3ub(colour.r, colour.g, colour.b);
		if (shapes[i].kind == VIEW_LINE)
			DrawLine(shapes[i].points[0], shapes[i].points[1]);
		else
			DrawShape(shapes[i]);
	}
	glEnd();
	glPopAttrib();
	End2D();
}

void PresentOverView( const AmigaScreen &screen )
{
	DrawShown(cockpit_screen, screen);
}
