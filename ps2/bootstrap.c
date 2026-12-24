/* Small raw-cheat entry. Requires an already mounted filesystem. */
typedef unsigned int u32;
#include "unpack.h"
typedef int (*open_t)(const char*, int, int);
typedef int (*read_t)(int, void*, int);
typedef int (*close_t)(int);

void prepareLoader(int mp)
{
	unsigned char* image = (unsigned char*)0x000c8000;
	volatile u32* tag = (volatile u32*)0x000ff7fc;
	open_t openFile = (open_t)(mp ? 0x0012aa38 : 0x00123430);
	read_t readFile = (read_t)(mp ? 0x0012b080 : 0x00123840);
	close_t closeFile = (close_t)(mp ? 0x0012acc8 : 0x001236c0);
	void (*flush)(int) = (void*)(mp ? 0x001264e0 : 0x0011f0a0);
	if (*tag != IMAGE_TAG || *(u32*)(image + 4) != 0x444c5955) {
		/* Do not overwrite OPL's module storage on an unfamiliar layout. */
		for (volatile u32* p = (volatile u32*)0x00084000; p < (volatile u32*)0x00096c88; ++p)
			if (p[0] == 0x4d614730 && p[1] == 0x4d616731 && p[0x168 / 4] > 0x000c8000)
				return;
		int fd = openFile("host0:uya/loader.bin", 1, 0);
		if (fd < 0)
			fd = openFile("mass:/uya/loader.bin", 1, 0);
		if (fd < 0)
			return;
		unsigned char* bundle = (unsigned char*)0x000e0000;
		int pos = 0;
		while (pos < IMAGE_SIZE) {
			int n = readFile(fd, bundle + pos, IMAGE_SIZE - pos);
			if (n <= 0)
				break;
			pos += n;
		}
		closeFile(fd);
		u32 sum = 0;
		for (int i = 0; i < pos; ++i)
			sum = (sum * 33) + bundle[i];
		if (pos != IMAGE_SIZE || sum != IMAGE_TAG)
			return;
		for (int i = 0; i < RESIDENT_SIZE; i += 4)
			*(u32*)(image + i) = 0;
		unpackLoader((u32*)image, (u32*)bundle, REGION);
		*tag = IMAGE_TAG;
	}
	volatile u32* hook = (volatile u32*)(mp ? 0x00139e08 : 0x0012c908);
	hook[0] = 0x08000000 | ((mp ? MP_ENTRY : SP_ENTRY) >> 2);
	flush(0);
	flush(2);
}
