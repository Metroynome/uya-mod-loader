#include <libuya/player.h>
#include "update.h"
#include "../../shared.h"
#include <libuya/camera.h>
#include <libuya/collision.h>
#include <libuya/game.h>
#include <libuya/math.h>
#include <libuya/interop.h>

#define COIL_PATH "host0:uya/custom-gadgets/gadgets/gadget3146/assets/"
#define COIL_CLASS (0x0c4a)
#define COIL_SHOTS (4)
#define COIL_LIFETIME (160)
#define COIL_COOLDOWN (22)
#define COIL_SPEED (15.0f / 60.0f)
#define COIL_DAMAGE (20.0f)

typedef struct coilShot {
	/* 0x00 */ VECTOR position;
	/* 0x10 */ VECTOR velocity;
	/* 0x20 */ int ticks;
	/* 0x24 */ int canvas;
	/* 0x28 */ u8 hit;
} coilShot_t;

static variableAddressCompact_t vaDamageDirect = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x00482c00),
	.Hoven = VA_COMPACT_OFFSET(0x00482c00, 0x004847c0),
	.OutpostX12 = VA_COMPACT_OFFSET(0x00482c00, 0x0047b5c0),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x00482c00, 0x00479140),
	.Metropolis = VA_COMPACT_OFFSET(0x00482c00, 0x00478480),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x00482c00, 0x00475a38),
	.CommandCenter = VA_COMPACT_OFFSET(0x00482c00, 0x00476580),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x00482c00, 0x00478e00),
	.AquatosSewers = VA_COMPACT_OFFSET(0x00482c00, 0x00478100),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x00482c00, 0x00477a80),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x00480e08),
	.Hoven = VA_COMPACT_OFFSET(0x00480e08, 0x00482908),
	.OutpostX12 = VA_COMPACT_OFFSET(0x00480e08, 0x00479748),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x00480e08, 0x00477348),
	.Metropolis = VA_COMPACT_OFFSET(0x00480e08, 0x00476688),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x00480e08, 0x00473bc0),
	.CommandCenter = VA_COMPACT_OFFSET(0x00480e08, 0x004748c8),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x00480e08, 0x00477108),
	.AquatosSewers = VA_COMPACT_OFFSET(0x00480e08, 0x00476448),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x00480e08, 0x00475d88),
#endif
};

static variableAddressCompact_t vaReticles = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x00253a40),
	.Hoven = VA_COMPACT_OFFSET(0x00253a40, 0x00253b80),
	.OutpostX12 = VA_COMPACT_OFFSET(0x00253a40, 0x00253a80),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x00253a40, 0x00253900),
	.Metropolis = VA_COMPACT_OFFSET(0x00253a40, 0x00253940),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x00253a40, 0x00253900),
	.CommandCenter = VA_COMPACT_OFFSET(0x00253a40, 0x002534c0),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x00253a40, 0x00253600),
	.AquatosSewers = VA_COMPACT_OFFSET(0x00253a40, 0x00253640),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x00253a40, 0x002535c0),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x00253bc0),
	.Hoven = VA_COMPACT_OFFSET(0x00253bc0, 0x00253d00),
	.OutpostX12 = VA_COMPACT_OFFSET(0x00253bc0, 0x00253c00),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x00253bc0, 0x00253a80),
	.Metropolis = VA_COMPACT_OFFSET(0x00253bc0, 0x00253ac0),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x00253bc0, 0x00253a80),
	.CommandCenter = VA_COMPACT_OFFSET(0x00253bc0, 0x00253640),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x00253bc0, 0x00253780),
	.AquatosSewers = VA_COMPACT_OFFSET(0x00253bc0, 0x002537c0),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x00253bc0, 0x00253740),
#endif
};

static u8 model[54704] __attribute__((aligned(16)));
static u8 source[sizeof(model)] __attribute__((aligned(16)));
static u8 texture[17456] __attribute__((aligned(16)));
static u8 sounds[0x8800] __attribute__((aligned(64)));
static const moduleApi_t* loader;
static gadgetBank_t bank;
static int hasSound;
static int cooldown[4];
static coilShot_t shots[COIL_SHOTS];
static void (*damageDirect)(float, Moby*, Moby*, int, VECTOR, VECTOR);

static struct RETICULE* reticles;

/*
 * NAME : queueSight
 * DESCRIPTION : Use the game's screen-centered effect queue.
 * NOTES :
 * ARGS : held, canvas
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void queueSight(Moby* held, int canvas)
{
	if (!reticles || (u32)reticles->numActive >= 14)
		return;
	for (int i = 0; i < reticles->numActive; ++i)
		if (reticles->instance[i].pMoby == held)
			return;
	SUB_RETICULE* r = &reticles->instance[reticles->numActive++];
	r->scale = 0.8f;
	r->rgba = 0x60ffffff;
	r->fxTex = FX_RETICLE_LAVA_GUN;
	r->rotAmt = 0;
	r->pMoby = held;
	r->type = 0;
	r->cameraIndex = canvas;
	r->segments = 0;
	r->segment_rot = 1.5707963f;
	r->draw_style = 2;
	r->retX = r->retY = 0.5f;
	r->retWidth = r->retHeight = 40;
}

/*
 * NAME : loadCoil
 * DESCRIPTION : Check the campaign resources before relocation.
 * NOTES :
 * ARGS : api
 * RETURN : Zero on success.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int loadCoil(const moduleApi_t* api)
{
	loader = api;
	if (!readAsset(api, COIL_PATH "model.bin", source, sizeof(source)) ||
		!validateModel(source, sizeof(source)) || modelHash(source, sizeof(source)) != 0xe9786b4e ||
		!readAsset(api, COIL_PATH "texture.bin", texture, sizeof(texture)) ||
		modelHash(texture, sizeof(texture)) != 0x8d581dbe)
		return -1;
	hasSound = readAsset(api, COIL_PATH "sounds/bank.bin", sounds, sizeof(sounds)) &&
		modelHash(sounds, sizeof(sounds)) == 0x4989a5e5;
	return 0;
}

/*
 * NAME : prepareCoil
 * DESCRIPTION : Bind the base Plasma Coil to the current overlay.
 * NOTES :
 * ARGS :
 * RETURN : One on success.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int prepareCoil(void)
{
	damageDirect = (void*)GetAddressImmediate(&vaDamageDirect);
	if (!damageDirect || *(u32*)damageDirect != 0x27bdffb0 ||
		!registerModel(COIL_CLASS, model, source, sizeof(model), 0x33a0))
		return 0;
	reticles = (void*)GetAddressImmediate(&vaReticles);
	GadgetDef* def = &plasmaCoil.definition;
	def->mobyClass = COIL_CLASS;
	def->sprite = 0xea71;
	def->ammoAmount = 15;
	def->metersPerSec = 15;
	return 1;
}

/*
 * NAME : glow
 * DESCRIPTION : Draw one short-lived plasma particle.
 * NOTES :
 * ARGS : position, size
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void glow(VECTOR position, float size)
{
	VECTOR zero = {0, 0, 0, 0};
	if (!part61)
		return;
	PartInstance_t* p = part61(size, size * 0.5f, 0, position, zero, 3, 0x60ffc070, 1, 0x3f, 0, 1);
	if (p)
		p->tex = 0x0f;
}

/*
 * NAME : fireCoil
 * DESCRIPTION : Launch a bolt along the local camera axis.
 * NOTES :
 * ARGS : held, canvas
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void fireCoil(Moby* held, int canvas)
{
	if (held->animSeqId != 1)
		startModelAnimation(held, 1);
	bindTexture(canvas, texture, (u64*)(model + 0x33a0));
	Player* player = playerGetFromSlot(canvas);
	GameCamera* camera = cameraGetGameCamera(canvas);
	if (!player || !camera || !player->pPad || player->pauseOn || player->pauseTimer ||
		player->gadgetsOff || player->hideWeapon || (u32)player->mpIndex >= 8)
		return;
	if (player->fps.active || playerGetState(player) == PLAYER_STATE_LOOK)
		queueSight(held, canvas);
	if (cooldown[canvas])
		return;
	PAD* pad = player->pPad;
	int fire = GAME_LOCAL_SETTINGS->FirstPersonModeOn[player->mpIndex] ? 0x28 : 0x20;
	if (!(pad->bits & fire) || (pad->bits & 0x90))
		return;
	for (int i = 0; i < COIL_SHOTS; ++i) {
		coilShot_t* shot = &shots[i];
		if (shot->ticks)
			continue;
		// Trace the sight first, then aim from the hand at that world point.
		VECTOR target = {0, 0, 0, 0};
		for (int j = 0; j < 3; ++j)
			target[j] = camera->pos[j] + camera->uMtx.v0[j] * (COIL_LIFETIME * COIL_SPEED);
		float* hit = CollLine_Fix(camera->pos, target, 0, player->pMoby, 0) ?
			CollLine_Fix_GetHitPosition() : 0;
		float lengthSq = 0;
		float forward = 0;
		for (int j = 0; j < 3; ++j) {
			float delta = (hit ? hit[j] : target[j]) - held->position[j];
			shot->position[j] = held->position[j];
			shot->velocity[j] = delta;
			lengthSq += delta * delta;
			forward += delta * camera->uMtx.v0[j];
		}
		float scale = forward > 0.01f ? COIL_SPEED / sqrtf(lengthSq) : 0;
		for (int j = 0; j < 3; ++j)
			shot->velocity[j] = scale ? shot->velocity[j] * scale : camera->uMtx.v0[j] * COIL_SPEED;
		shot->ticks = COIL_LIFETIME;
		shot->canvas = canvas;
		shot->hit = 0;
		cooldown[canvas] = COIL_COOLDOWN;
		playEffect(&bank, 2);
		return;
	}
}

/*
 * NAME : arcToPlayers
 * DESCRIPTION : Apply a single visible arc to each nearby opponent.
 * NOTES :
 * ARGS : shot, owner
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void arcToPlayers(coilShot_t* shot, Player* owner)
{
	for (int i = 0; i < 8; ++i) {
		Player* target = playerGetAll()[i];
		if (!target || target == owner || !target->pMoby || target->mpTeam == owner->mpTeam ||
			(shot->hit & (1 << i)))
			continue;
		VECTOR point = {0, 0, 0, 0};
		float distance = 0;
		for (int j = 0; j < 3; ++j) {
			point[j] = target->pMoby->position[j] + (j == 2 ? 1.0f : 0);
			float delta = point[j] - shot->position[j];
			distance += delta * delta;
		}
		if (distance > 16 || (CollLine_Fix(shot->position, point, 0, owner->pMoby, 0) &&
			CollLine_Fix_GetHitMoby() != target->pMoby))
			continue;
		shot->hit |= 1 << i;
		damageDirect(COIL_DAMAGE, target->pMoby, owner->pMoby, 0, point, shot->velocity);
		for (int k = 0; k < 12; ++k) {
			VECTOR spark = {0, 0, 0, 0};
			for (int j = 0; j < 3; ++j)
				spark[j] = shot->position[j] + (point[j] - shot->position[j]) * k / 12;
			glow(spark, 24000);
		}
	}
}

/*
 * NAME : updateCoil
 * DESCRIPTION : Advance existing bolts independently of the equipped weapon.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void updateCoil(void)
{
	if (hasSound)
		requestBank(&bank, loader, sounds);
	for (int i = 0; i < 4; ++i)
		if (cooldown[i])
			--cooldown[i];
	for (int i = 0; i < COIL_SHOTS; ++i) {
		coilShot_t* shot = &shots[i];
		if (!shot->ticks)
			continue;
		Player* owner = playerGetFromSlot(shot->canvas);
		if (!owner || !owner->pMoby) {
			shot->ticks = 0;
			continue;
		}
		VECTOR next = {0, 0, 0, 0};
		for (int j = 0; j < 3; ++j)
			next[j] = shot->position[j] + shot->velocity[j];
		arcToPlayers(shot, owner);
		if (CollLine_Fix(shot->position, next, 0, owner->pMoby, 0)) {
			glow(shot->position, 115000);
			shot->ticks = 0;
			continue;
		}
		for (int j = 0; j < 3; ++j)
			shot->position[j] = next[j];
		glow(shot->position, 82000);
		--shot->ticks;
	}
}

/*
 * NAME : leaveCoil
 * DESCRIPTION : Discard projectiles and release the bank on map changes.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void leaveCoil(void)
{
	for (int i = 0; i < COIL_SHOTS; ++i)
		shots[i].ticks = 0;
	for (int i = 0; i < 4; ++i) {
		cooldown[i] = 0;
	}
	unloadBank(&bank);
}

campaignGadget_t plasmaCoil = {
	.name = "Plasma Coil",
	.animationId = GADGET_ID_BLITZ,
	.nativeSlot = RANGED_GRIP,
	.load = loadCoil,
	.prepare = prepareCoil,
	.idle = fireCoil,
	.update = updateCoil,
	.leave = leaveCoil
};
