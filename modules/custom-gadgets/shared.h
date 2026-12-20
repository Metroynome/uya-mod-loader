#ifndef CUSTOM_GADGETS_SHARED_H
#define CUSTOM_GADGETS_SHARED_H

#include "quickselect.h"
#include <libuya/graphics.h>
#include <libuya/player.h>
#include <libuya/camera.h>

int updateLinkBounds(Moby* link, GameCamera* camera);

typedef struct gadgetBank {
	/* 0x00 */ volatile u32 handle;
	/* 0x04 */ int requested;
} gadgetBank_t;

extern PartInstance_t* (*part61)(float, float, float, VECTOR, VECTOR, int, u32, int, int, int, int);
extern void (*damageDirect)(float, Moby*, Moby*, int, VECTOR, VECTOR);
void bindExtraMaterial(int canvas, u64* material);
int canRegisterClass(int id, int needed);
int readAsset(const moduleApi_t*, const char*, void*, int);
int validateModel(const u8*, u32);
u32 modelHash(const u8*, int);
int registerModel(int, u8*, const u8*, int, int);
void installTextureUpload(void);
void startModelAnimation(Moby*, int);
void bindTexture(int, u8*, u64*);
void requestBank(gadgetBank_t*, const moduleApi_t*, void*);
void unloadBank(gadgetBank_t*);
int playEffect(gadgetBank_t*, int);
void stopVoice(int);

#endif
