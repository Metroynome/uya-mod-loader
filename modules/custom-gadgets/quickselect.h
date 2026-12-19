#ifndef CUSTOM_GADGETS_QUICKSELECT_H
#define CUSTOM_GADGETS_QUICKSELECT_H

#include "module.h"
#include <libuya/weapon.h>
#include <libuya/moby.h>

typedef struct campaignGadget {
	/* 0x00 */ const char* name;
	/* 0x04 */ int (*load)(const moduleApi_t*);
	/* 0x08 */ int (*prepare)(void);
	/* 0x0c */ int animationId;
	/* 0x10 */ void (*idle)(Moby*, int);
	/* 0x14 */ float scale;
	/* 0x18 */ void (*release)(int);
	/* 0x1c */ GadgetDef definition;
	/* 0x9c */ void (*update)(void);
	/* 0xa0 */ void (*leave)(void);
	/* 0xa4 */ int nativeSlot;
} campaignGadget_t;

typedef char checkDefinitionOffset[sizeof(campaignGadget_t) == 0xa8 ? 1 : -1];

#define RANGED_GRIP (8)
#define CUSTOM_GADGET_START (GADGET_ID_WRENCH_V2 + 1)

const GadgetDef* getGadgetDef(int id);
campaignGadget_t* customGadget(int id);
extern int available[];
extern int availableCount;
void quickSelectReset(void);
void quickSelectUpdate(void);

#endif
