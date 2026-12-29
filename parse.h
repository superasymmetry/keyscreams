// for parsing the wav file

#ifndef WAV_H
#define WAV_H

#include <stdint.h>
#include <string.h>

typedef struct {
	int16_t *samples;
	uint32_t frames;
	uint32_t sample_rate;
	uint16_t channels;
} Sound;


int load_wav(const char *path, Sound *sound);
void free_wav(Sound *sound);

#endif

