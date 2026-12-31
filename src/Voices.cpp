/**************************************************************************

    Voices.cpp - The four voices of the Amiga

    Each voice reads its sample at the pace of its period, counted in clocks of
    3.5 MHz.  Voices 0 and 3 are on the left, 1 and 2 on the right.  The Amiga 500
    cuts the high notes with two filters, which are part of its sound.  The game
    leaves both of them on.

 **************************************************************************/

#include <math.h>
#include <algorithm>
#include "Voices.h"

#define CLOCK			(3546895.0)		// European Amiga
#define SHORTEST_PERIOD	(124)
#define LONGEST_PERIOD	(0x3ffe)

#define ENGINE_REVS		(4800000)
#define ENGINE_IDLE		(378)
#define ENGINE_PITCHES	(7)				// each sample is twice as short as the one before

struct SoundDescription
{
	const char *sample;
	int period, voice;
};

// In the order of CarSound
static const SoundDescription descriptions[] =
{
	{ 0,			0,		0 },
	{ "wreck",		180,	1 },
	{ "hitcar",		238,	1 },
	{ "grounded",	400,	1 },
	{ "creak",		238,	2 },
	{ "smash",		280,	3 },
	{ "offroad",	500,	1 },
	{ "engine",		0,		0 },			// see EngineNote
	{ "chime",		150,	1 }
};
#define SOUNDS			(static_cast<int>(sizeof(descriptions) / sizeof(descriptions[0])))
#define VOICES			(4)

typedef std::vector<int8_t> Sample;

struct Voice
{
	const Sample *sample, *next;		// next: from its end on, NULL for silence
	bool again;							// next goes on without end
	size_t place;
	double left;						// clocks before the next value
	int period, next_period;
	int volume;							// 0 to 64
	int value;							// stays after the end of the sample: a voice stops without a click
};

struct Filter
{
	double first, a, b;					// the two filters against the high notes, the second one has two values
	double level;						// and what never changes
};

void (*lock_voices)( bool locked ) = NULL;

static Sample samples[SOUNDS], engine[ENGINE_PITCHES];
static int engine_period = 198;			// of the last note, even if the engine is silent
static Voice voices[VOICES];
static Filter filters[2];

namespace
{
struct Lock
{
	Lock()	{ if (lock_voices) lock_voices(true); }
	~Lock()	{ if (lock_voices) lock_voices(false); }
};
}


/*	======================================================================================= */
/*	Samples																					*/
/*	======================================================================================= */

const char *SampleName( CarSound sound )
{
	return descriptions[sound].sample;
}

void GiveSample( CarSound sound, const Sample &values )
{
	const Lock lock;

	samples[sound] = values;
	if ((sound != SOUND_ENGINE) || values.empty())
		return;
	// every other value for the notes which are higher by an octave
	engine[0] = values;
	for (int i = 1; i < ENGINE_PITCHES; i++)
	{
		const size_t length = engine[i - 1].size() / 2;
		engine[i].resize(std::max<size_t>(length & ~1, 2));
		for (size_t n = 0; n < engine[i].size(); n++)
			engine[i][n] = engine[i - 1][std::min(n * 2, engine[i - 1].size() - 1)];
	}
}


/*	======================================================================================= */
/*	Mixing																					*/
/*	======================================================================================= */

// Average of the voice during this time
static double Read( Voice &voice, double clocks )
{
	double sum = 0.0, time = clocks;

	while ((time > 0.0) && voice.sample)
	{
		const double part = std::min(time, voice.left);
		voice.value = (*voice.sample)[voice.place];
		sum += voice.value * part;
		time -= part;
		voice.left -= part;
		if (voice.left > 0.0)
			break;
		if (++voice.place >= voice.sample->size())
		{
			voice.sample = voice.next;
			voice.period = voice.next_period;
			voice.place = 0;
			if (!voice.again)
				voice.next = NULL;
		}
		voice.left = voice.period;
	}
	return (sum + voice.value * std::max(time, 0.0)) * voice.volume / clocks;
}

// 6 decibels per octave above 4.4 kHz, then 12 above 3.1 kHz, and 6 under 5 Hz
static double Filtered( Filter &filter, double value, int rate )
{
	const double step = 2.0 * M_PI / rate, damping = 1.0 / 0.66;
	filter.first += (value - filter.first) * (1.0 - exp(-4420.0 * step));

	const double f = 2.0 * sin(std::min(3090.0 * step / 2.0, 0.5));
	filter.b += f * filter.a;
	filter.a += f * (filter.first - filter.b - damping * filter.a);
	filter.level += (filter.b - filter.level) * (1.0 - exp(-5.13 * step));
	return filter.b - filter.level;
}

void MixSounds( int16_t *out, int count, int rate )
{
	const double clocks = CLOCK / rate;

	for (int i = 0; i < count; i++)
	{
		double value[VOICES];
		for (int v = 0; v < VOICES; v++)
			value[v] = Read(voices[v], clocks);
		const double sides[2] = { value[0] + value[3], value[1] + value[2] };
		for (int side = 0; side < 2; side++)
			*out++ = static_cast<int16_t>(std::max(-32768.0, std::min(Filtered(filters[side], sides[side] * 2.0, rate), 32767.0)));
	}
}


/*	======================================================================================= */
/*	Playing																					*/
/*	======================================================================================= */

// The original does not wait until a voice is quiet before it asks for another sound.  A voice which
// plays then takes the new volume and the new period at once, but the new sample only at the end of
// its own one: the wheels beside the road make a steady noise, though it is asked for at each update
void PlaySound( CarSound sound, int volume, int period )
{
	const Lock lock;

	if (sound == SOUND_SILENCE)
	{
		for (int v = 0; v < VOICES; v++)
			voices[v].sample = voices[v].next = NULL;
		return;
	}
	Voice &voice = voices[descriptions[sound].voice];
	const Sample *sample = samples[sound].empty() ? NULL : &samples[sound];
	voice.again = (sound == SOUND_ENGINE);
	voice.volume = volume;
	voice.period = voice.next_period = voice.again ? engine_period : period ? period : descriptions[sound].period;
	if (!voice.sample)
	{
		voice.sample = sample;
		voice.place = 0;
		voice.left = voice.period;
		sample = voice.again ? sample : NULL;
	}
	voice.next = sample;
}

void EngineNote( int revs, int *pitch, int *period )
{
	*period = std::max(std::min(ENGINE_REVS / (revs + ENGINE_IDLE), LONGEST_PERIOD), SHORTEST_PERIOD);
	for (*pitch = ENGINE_PITCHES - 1; *period >= 256; *period >>= 1)
		*pitch = std::max(*pitch - 1, 0);
}

// The new note begins once the sample has reached its end
void SetEngineSound( int revs )
{
	int pitch;

	const Lock lock;
	EngineNote(revs, &pitch, &engine_period);
	Voice &voice = voices[descriptions[SOUND_ENGINE].voice];
	if (!voice.sample || engine[pitch].empty())
		return;
	voice.next = &engine[pitch];
	voice.next_period = engine_period;
}
