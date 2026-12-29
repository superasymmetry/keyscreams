#include "parse.h"
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t le16(const unsigned char *p) {
	return p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t le32(const unsigned char *p) {
	return le16(p) | ((uint32_t)le16(p + 2) << 16);
}

static bool read_header(FILE *file, uint32_t *remaining) {
	unsigned char header[12];
	if (fread(header, 1, sizeof header, file) != sizeof header) return false;
	if (memcmp(header, "RIFF", 4) || memcmp(header + 8, "WAVE", 4)) return false;

	// The RIFF size includes the four bytes of "WAVE" we already read.
	uint32_t riff_size = le32(header + 4);
	if (riff_size < 4) return false;

	*remaining = riff_size - 4;
	return true;
}

enum { PCM_FORMAT_SIZE = 16 };

static bool read_format(FILE *file, Sound *sound) {
	unsigned char fmt[PCM_FORMAT_SIZE];
	if (fread(fmt, 1, sizeof fmt, file) != sizeof fmt) return false;

	uint16_t encoding = le16(fmt);
	uint16_t channels = le16(fmt + 2);
	uint32_t sample_rate = le32(fmt + 4);
	uint16_t block_align = le16(fmt + 12);
	uint16_t bits_per_sample = le16(fmt + 14);

	// Only uncompressed 16-bit PCM fits our sample buffer.
	if (encoding != 1 || bits_per_sample != 16) return false;
	if (!channels || !sample_rate) return false;
	if (block_align != channels * sizeof(int16_t)) return false;

	sound->channels = channels;
	sound->sample_rate = sample_rate;
	return true;
}

static bool read_samples(FILE *file, Sound *sound, uint32_t size) {
	if (!sound->channels || !size) return false;

	size_t frame_size = sound->channels * sizeof(int16_t);
	if (size % frame_size != 0) return false;

	sound->samples = malloc(size);
	if (!sound->samples) return false;
	if (fread(sound->samples, 1, size, file) != size) return false;

	// Convert little-endian samples to host byte order in place.
	const unsigned char *bytes = (const unsigned char *)sound->samples;
	for (size_t i = 0; i < size / 2; ++i) {
		sound->samples[i] = (int16_t)le16(bytes + 2 * i);
	}

	sound->frames = size / frame_size;
	return true;
}

static bool read_chunks(FILE *file, Sound *sound, uint32_t remaining) {
	unsigned char chunk[8];
	while (remaining >= sizeof chunk) {
		if (fread(chunk, 1, sizeof chunk, file) != sizeof chunk) return false;
		remaining -= sizeof chunk;

		// Odd-sized chunks have one padding byte after their contents.
		uint32_t size = le32(chunk + 4);
		uint64_t padded_size = (uint64_t)size + size % 2;
		if (padded_size > remaining) return false;
		remaining -= padded_size;

		if (memcmp(chunk, "data", 4) == 0) {
			return read_samples(file, sound, size);
		}

		uint64_t skip = padded_size;
		if (memcmp(chunk, "fmt ", 4) == 0) {
			if (size < PCM_FORMAT_SIZE || !read_format(file, sound)) return false;
			skip -= PCM_FORMAT_SIZE;
		}

		if (skip > LONG_MAX) return false;
		if (skip && fseek(file, (long)skip, SEEK_CUR) != 0) return false;
	}

	return false;
}

void free_wav(Sound *sound) {
	if (!sound) return;
	free(sound->samples);
	*sound = (Sound){0};
}

int load_wav(const char *path, Sound *sound) {
	if (!sound) return -1;
	*sound = (Sound){0};
	if (!path) return -1;

	FILE *file = fopen(path, "rb");
	if (!file) return -1;

	uint32_t remaining;
	bool loaded = read_header(file, &remaining) && read_chunks(file, sound, remaining);
	fclose(file);

	if (!loaded) {
		free_wav(sound);
		return -1;
	}
	return 0;
}
