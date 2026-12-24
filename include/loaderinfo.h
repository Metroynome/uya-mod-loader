#ifndef UYA_LOADER_INFO_H
#define UYA_LOADER_INFO_H

#include "module.h"

#define UYA_LOADER_INFO_SERVICE (0x444c494e)
#define UYA_SETTINGS_SERVICE (0x444c5354)
#define UYA_SETTINGS_COMBO (0x0009) /* Select + Start */

typedef struct loaderSettings {
	/* 0x00 */ int (*open)(void);
} loaderSettings_t;

#define UYA_LIST_BYTES (2048)

/* Read-only runtime information. Offsets are for the 32-bit EE ABI. */
typedef struct loaderInfo {
	/* 0x00 */ const moduleTable_t* table;
	/* 0x04 */ const char* root;
	/* 0x08 */ const char* listPath;
	/* 0x0c */ u32 capacity;
	/* 0x10 */ u32 available;
	/* 0x14 */ u32 contexts;
	/* 0x18 */ int (*parse)(char* line, char** name, u32* modes);
	/* 0x1c */ int (*resolve)(const char* name, char* filename);
	/* 0x20 */ int (*write)(int, const void*, int);
	/* 0x24 */ const char* platform;
} loaderInfo_t;
static inline int loaderUsesUsb(const moduleApi_t* api)
{
	const loaderInfo_t* info = api->findService ? api->findService(UYA_LOADER_INFO_SERVICE, 1) : 0;
	return info && info->root[0] == 'm';
}
#endif
