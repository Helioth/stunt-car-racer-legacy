/**************************************************************************

    Sound.cpp - The sound card, which plays the four voices of the Amiga

 **************************************************************************/

#include <stdio.h>
#include <vector>
#include <SDL.h>
#include "Sound.h"
#include "Voices.h"

#define USUAL_RATE		(48000)

static SDL_AudioDeviceID device;

static bool LoadSample( const std::string &file, std::vector<int8_t> *values )
{
	SDL_AudioSpec spec;
	Uint8 *data;
	Uint32 length;

	if (!SDL_LoadWAV(file.c_str(), &spec, &data, &length))
	{
		fprintf(stderr, "Cannot read the sound %s: %s\n", file.c_str(), SDL_GetError());
		return false;
	}
	const bool good = (spec.format == AUDIO_U8) && (spec.channels == 1) && (length > 1);
	values->resize(good ? length : 0);
	for (size_t n = 0; n < values->size(); n++)
		(*values)[n] = static_cast<int8_t>(data[n] - 128);
	SDL_FreeWAV(data);
	if (!good)
		fprintf(stderr, "%s: not a sample of 8 bits\n", file.c_str());
	return good;
}

bool LoadSounds( const std::string &folder )
{
	for (int i = SOUND_SILENCE + 1; i <= SOUND_CHIME; i++)
	{
		const CarSound sound = static_cast<CarSound>(i);
		std::vector<int8_t> values;
		if (!LoadSample(folder + "/" + SampleName(sound) + ".wav", &values))
			return false;
		GiveSample(sound, values);
	}
	return true;
}

static void FillBuffer( void *, Uint8 *stream, int bytes )
{
	MixSounds(reinterpret_cast<int16_t *>(stream), bytes / 4, USUAL_RATE);
}

static void LockDevice( bool locked )
{
	if (locked)
		SDL_LockAudioDevice(device);
	else
		SDL_UnlockAudioDevice(device);
}

bool OpenSound( void )
{
	SDL_AudioSpec wanted, given;

	SDL_zero(wanted);
	wanted.freq = USUAL_RATE;
	wanted.format = AUDIO_S16SYS;
	wanted.channels = 2;
	wanted.samples = 1024;
	wanted.callback = FillBuffer;
	device = SDL_OpenAudioDevice(NULL, 0, &wanted, &given, 0);
	if (!device)
	{
		fprintf(stderr, "No sound: %s\n", SDL_GetError());
		return false;
	}
	lock_voices = LockDevice;
	SDL_PauseAudioDevice(device, 0);
	return true;
}

void CloseSound( void )
{
	lock_voices = NULL;
	if (device)
		SDL_CloseAudioDevice(device);
	device = 0;
}
