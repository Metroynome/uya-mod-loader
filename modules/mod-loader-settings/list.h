#ifndef UYA_SETTINGS_LIST_H
#define UYA_SETTINGS_LIST_H

#include "loaderinfo.h"

#define SETTINGS_ROWS (64)

typedef struct settingsEntry {
	/* 0x00 */ u16 start;
	/* 0x02 */ u16 end;
	/* 0x04 */ u8 original;
	/* 0x05 */ u8 selected;
	/* 0x06 */ u8 previous;
	/* 0x07 */ u8 supported;
	/* 0x08 */ u32 memory;
	/* 0x0c */ char name[24];
} settingsEntry_t;

extern const moduleApi_t* loader;
extern const loaderInfo_t* info;
extern settingsEntry_t entries[SETTINGS_ROWS];
extern int entryCount, locked;
extern const char* labels[8];

const char* loadList(void);
const char* saveList(void);
const char* changeEntry(int index, int direction);
int listChanged(void);
void inspectEntry(int index);
#endif
