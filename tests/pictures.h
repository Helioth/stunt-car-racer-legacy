/**************************************************************************

    pictures.h - Writes what the screen shows, for compare.py

 **************************************************************************/

#ifndef _TEST_PICTURES
#define _TEST_PICTURES

#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "../src/AmigaScreen.h"

static void WritePicture( const AmigaScreen &screen, const AmigaColour *colours, const std::string &file )
{
	FILE *f = fopen(file.c_str(), "wb");
	if (!f)
	{
		perror(file.c_str());
		exit(1);
	}
	fprintf(f, "P6 %d %d 255\n", AMIGA_WIDTH, AMIGA_HEIGHT);
	for (int y = 0; y < AMIGA_HEIGHT; y++)
		for (int x = 0; x < AMIGA_WIDTH; x++)
		{
			const AmigaColour &colour = colours[screen.pixels[y][x] & 15];
			const unsigned char rgb[3] = { colour.r, colour.g, colour.b };
			fwrite(rgb, 1, 3, f);
		}
	fclose(f);
}

#endif	/* _TEST_PICTURES */
