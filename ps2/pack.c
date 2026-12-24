/* Keep the USB driver and common code once, like the DL card image. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef uint32_t u32;
#include "unpack.h"

#ifndef WORDS
#define WORDS (16384)
#endif
static u32 images[3][WORDS], bundle[WORDS * 6], check[WORDS];
static u32 sizes[3], used = 3;

static void encodeRegion(u32 region)
{
	u32 pos = 0, size = sizes[region];
	bundle[region] = used;
	while (pos < size) {
		u32 literals = used++;
		bundle[literals] = 0;
		while (pos < size) {
			u32 start = 0, length = 0;
			for (u32 i = 0; region && i < sizes[0]; ++i) {
				u32 n = 0;
				while (pos + n < size && i + n < sizes[0] &&
				       images[0][i+n] == images[region][pos+n])
					++n;
				if (n > length) {
					length = n;
					start = i;
				}
			}
			if (length >= 3) {
				bundle[used++] = (length << 16) | (start + 4);
				pos += length;
				break;
			}
			bundle[used++] = images[region][pos++];
			++bundle[literals];
		}
	}
	bundle[used++] = 0;
	bundle[used++] = 0;
}

int main(int argc, char** argv)
{
	if (argc != 5)
		return 1;
	for (u32 i = 0; i < 3; ++i) {
		FILE* file = fopen(argv[i+1], "rb");
		if (!file)
			return 1;
		sizes[i] = fread(images[i], sizeof(u32), WORDS, file);
		if (!sizes[i] || fgetc(file) != EOF || ftell(file) != (long)sizes[i] * 4 || fclose(file))
			return 1;
		encodeRegion(i);
		if (used > WORDS)
			return 1;
	}
	for (u32 i = 0; i < 3; ++i) {
		memset(check, 0, sizeof(check));
		unpackLoader(check, bundle, i);
		if (memcmp(check, images[i], sizeof(check)))
			return 1;
	}
	FILE* out = fopen(argv[4], "wb");
	return !out || fwrite(bundle, sizeof(u32), used, out) != used || fclose(out);
}
