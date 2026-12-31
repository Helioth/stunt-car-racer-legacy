/**************************************************************************

    preview.cpp - Draws the previews of the eight tracks into files, for compare.py

    preview DATA OUT

 **************************************************************************/

#include "../src/Road.h"
#include "../src/Screens.h"
#include "../src/TrackPreview.h"
#include "pictures.h"

int main( int argc, char **argv )
{
	static AmigaScreen screen;
	Season season;
	HallOfFame hall;
	Screens screens(screen, season, hall);

	if (argc < 3)
		return 2;
	const std::string data(argv[1]);
	if (!screen.LoadPictures(data + "/pictures") || !LoadRoads((data + "/roads.bin").c_str()))
		return 1;
	for (int road_number = 0; road_number < ROADS; road_number++)
		for (int view = 0; view < NUM_PREVIEW_VIEWS; view++)
		{
			if (!OpenRoad(road_number, false))
				return 1;
			SetDrawBridge();
			screens.PreviewFrame(road_number);
			DrawTrackPreview(screen, view);
			WritePicture(screen, screen.target, std::string(argv[2]) + "/track" + static_cast<char>('0' + road_number) + "_" + static_cast<char>('0' + view) + ".ppm");
		}
	return 0;
}
