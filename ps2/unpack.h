#ifndef UYA_UNPACK_H
#define UYA_UNPACK_H

/* Verified build data only. Offsets and lengths count 32-bit words.
 * Each run copies new words, then reuses a span of the NTSC-U image. */
static inline __attribute__((always_inline)) void unpackLoader(u32* dest, const u32* bundle, int region)
{
	const u32* run = bundle + bundle[region];
	for (;;) {
		u32 literal = *run++;
		while (literal--)
			*dest++ = *run++;
		u32 span = *run++;
		if (!span)
			return;
		const u32* source = bundle + (span & 0xffff);
		u32 count = span >> 16;
		while (count--)
			*dest++ = *source++;
	}
}

#endif
