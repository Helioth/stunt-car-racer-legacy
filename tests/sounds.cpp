/**************************************************************************

    sounds.cpp - Do the voices behave as those of the Amiga?

    sounds DATA

 **************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <vector>
#include "../src/Sound.h"
#include "../src/Voices.h"

#define RATE	(48000)
#define LEFT	(0)				// the engine and the holes
#define RIGHT	(1)				// everything else

static int failures = 0;

#define CHECK( condition ) \
	do { if (!(condition)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); } } while (0)

typedef std::vector<int16_t> Wave;

static Wave Mix( double seconds )
{
	Wave wave(static_cast<size_t>(seconds * RATE) * 2);
	MixSounds(&wave[0], static_cast<int>(wave.size() / 2), RATE);
	return wave;
}

static int Loudest( const Wave &wave, int side )
{
	int loudest = 0;
	for (size_t i = side; i < wave.size(); i += 2)
		loudest = std::max(loudest, abs(wave[i]));
	return loudest;
}

static void Quiet( void )
{
	PlaySound(SOUND_SILENCE, 0, 0);
	Mix(3.0);
}

// The noise beside the road is asked for at each update, but it only starts again at its end: 7120 values, 0.9 second
static void TestSteadyNoise( void )
{
	PlaySound(SOUND_OFF_ROAD, 64, 450);
	Mix(1.0);									// a voice keeps its last value: the same one for both waves
	Quiet();
	PlaySound(SOUND_OFF_ROAD, 64, 450);
	const Wave once = Mix(1.0);
	Quiet();
	PlaySound(SOUND_OFF_ROAD, 64, 450);
	Wave often;
	for (int i = 0; i < 8; i++)
	{
		const Wave part = Mix(0.11);
		often.insert(often.end(), part.begin(), part.end());
		PlaySound(SOUND_OFF_ROAD, 64, 450);
	}
	int difference = 0;
	for (size_t i = 0; i < std::min(once.size(), often.size()); i++)
		difference = std::max(difference, abs(once[i] - often[i]));
	CHECK(difference <= 2);
	CHECK(Loudest(once, RIGHT) > 1000);
	CHECK(Loudest(once, LEFT) <= 1);
	Mix(0.7);
	CHECK(Loudest(Mix(0.2), RIGHT) > 1000);		// once more, as a whole
	Mix(0.5);
	CHECK(Loudest(Mix(0.2), RIGHT) < 200);
}

static void TestEngine( void )
{
	int pitch, period;

	EngineNote(0, &pitch, &period);
	CHECK((pitch == 0) && (period == 198));
	EngineNote(1000000, &pitch, &period);
	CHECK((pitch == 6) && (period == 124));
	Quiet();
	SetEngineSound(0);
	PlaySound(SOUND_ENGINE, 48, 0);
	Mix(5.0);
	CHECK(Loudest(Mix(0.2), LEFT) > 500);			// it goes on
	PlaySound(SOUND_SILENCE, 0, 0);
	Mix(1.0);
	CHECK(Loudest(Mix(0.2), LEFT) < 10);
}

int main( int argc, char **argv )
{
	if ((argc < 2) || !LoadSounds(std::string(argv[1]) + "/sounds"))
		return 1;
	TestSteadyNoise();
	TestEngine();
	printf("%-14s %s\n", "sounds", failures ? "FAILED" : "good");
	return failures ? 1 : 0;
}
