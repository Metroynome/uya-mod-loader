#include <libuya/player.h>
#include <libuya/camera.h>
#include <libuya/weapon.h>
#include "update.h"
#include "../../shared.h"
#include <libuya/graphics.h>
#include <libuya/game.h>
#include <libuya/math.h>
#include <libuya/random.h>
#include <libuya/collision.h>

#include <libuya/interop.h>

static variableAddressCompact_t vaParticle17 = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x0049b698),
	.Hoven = VA_COMPACT_OFFSET(0x0049b698, 0x0049d7b0),
	.OutpostX12 = VA_COMPACT_OFFSET(0x0049b698, 0x00493088),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x0049b698, 0x00490758),
	.Metropolis = VA_COMPACT_OFFSET(0x0049b698, 0x0048fb70),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x0049b698, 0x0048d408),
	.CommandCenter = VA_COMPACT_OFFSET(0x0049b698, 0x0048d400),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x0049b698, 0x0048fc80),
	.AquatosSewers = VA_COMPACT_OFFSET(0x0049b698, 0x0048ef80),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x0049b698, 0x0048e900),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x004993c8),
	.Hoven = VA_COMPACT_OFFSET(0x004993c8, 0x0049b420),
	.OutpostX12 = VA_COMPACT_OFFSET(0x004993c8, 0x00490d38),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x004993c8, 0x0048e488),
	.Metropolis = VA_COMPACT_OFFSET(0x004993c8, 0x0048d8a0),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x004993c8, 0x0048b0b8),
	.CommandCenter = VA_COMPACT_OFFSET(0x004993c8, 0x0048b270),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x004993c8, 0x0048dab0),
	.AquatosSewers = VA_COMPACT_OFFSET(0x004993c8, 0x0048cdf0),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x004993c8, 0x0048c730),
#endif
};

static variableAddressCompact_t vaParticle19 = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x0049bc38),
	.Hoven = VA_COMPACT_OFFSET(0x0049bc38, 0x0049dd50),
	.OutpostX12 = VA_COMPACT_OFFSET(0x0049bc38, 0x00493628),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x0049bc38, 0x00490cf8),
	.Metropolis = VA_COMPACT_OFFSET(0x0049bc38, 0x00490110),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x0049bc38, 0x0048d9a8),
	.CommandCenter = VA_COMPACT_OFFSET(0x0049bc38, 0x0048d9a0),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x0049bc38, 0x00490220),
	.AquatosSewers = VA_COMPACT_OFFSET(0x0049bc38, 0x0048f520),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x0049bc38, 0x0048eea0),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x00499918),
	.Hoven = VA_COMPACT_OFFSET(0x00499918, 0x0049b970),
	.OutpostX12 = VA_COMPACT_OFFSET(0x00499918, 0x00491288),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x00499918, 0x0048e9d8),
	.Metropolis = VA_COMPACT_OFFSET(0x00499918, 0x0048ddf0),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x00499918, 0x0048b608),
	.CommandCenter = VA_COMPACT_OFFSET(0x00499918, 0x0048b7c0),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x00499918, 0x0048e000),
	.AquatosSewers = VA_COMPACT_OFFSET(0x00499918, 0x0048d340),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x00499918, 0x0048cc80),
#endif
};

#define GADGET_PATH "host0:uya/custom-gadgets/gadgets/gadget6211/assets/"

typedef struct whipMotion {
	/* 0x00 */ int loop;
	/* 0x04 */ int attack;
	/* 0x08 */ int retry;
	/* 0x0c */ float length;
	/* 0x10 */ float stiffness;
} whipMotion_t;

static whipMotion_t motion[4];
static u8 soundBank[0xc000] __attribute__((aligned(64)));
static const moduleApi_t* soundApi;
static gadgetBank_t bank;
static int bankReady;


/* Native registration rewrites the working copies on each level load. */
static u8 whipModel[4816] __attribute__((aligned(16)));
static u8 modelSource[sizeof(whipModel)] __attribute__((aligned(16)));
static u8 texture[17456] __attribute__((aligned(16)));
static u8 segment[1280] __attribute__((aligned(16)));
static u8 segmentSource[sizeof(segment)] __attribute__((aligned(16)));
static u8 tip[1152] __attribute__((aligned(16)));
static u8 tipSource[sizeof(tip)] __attribute__((aligned(16)));

/*
 * NAME : plasmaWhipLoadAssets
 * DESCRIPTION : Load the held model, its texture and the chain/tip models.
 * NOTES : Does not install gameplay, callback, class or GS-memory changes.
 * ARGS : loader: hostfs services.
 * RETURN : Zero on success, negative on missing or incompatible data.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int plasmaWhipLoadAssets(const moduleApi_t* loader)
{
	if (!readAsset(loader, GADGET_PATH "model.bin", modelSource, sizeof(modelSource)) ||
		!readAsset(loader, GADGET_PATH "texture.bin", texture, sizeof(texture)) ||
		!readAsset(loader, GADGET_PATH "segments/gadget6202/model.bin", segmentSource, sizeof(segmentSource)) ||
		!readAsset(loader, GADGET_PATH "segments/gadget6204/model.bin", tipSource, sizeof(tipSource))) {
		return -1;
	}
	if (!validateModel(modelSource, sizeof(whipModel)) || !validateModel(segmentSource, sizeof(segment)) ||
		!validateModel(tipSource, sizeof(tip))) {
		loader->print("custom-gadgets: invalid Plasma Whip model header\n");
		return -1;
	}
	const u32* header = (const u32*)texture;
	if (header[0] != 1 || header[1] != 0x10 || header[4] != 0x50494632 ||
		header[6] != 128 || header[7] != 128 || header[8] != 0x13 || header[11] != 1) {
		loader->print("custom-gadgets: incompatible Plasma Whip texture header\n");
		return -1;
	}
	soundApi = loader;
	bankReady = readAsset(loader, GADGET_PATH "sounds/bank.bin", soundBank, sizeof(soundBank)) &&
		modelHash(soundBank, sizeof(soundBank)) == 0xf76a131b;
	if (!bankReady)
		loader->print("custom-gadgets: Plasma Whip audio unavailable\n");
	loader->print("custom-gadgets: loaded Plasma Whip model, texture and segment assets\n");
	return 0;
}

/*
 * NAME : plasmaWhipRegister
 * DESCRIPTION : Register the three Plasma Whip models with the native class loader.
 * NOTES : Start untextured until the first frame with an equipped whip.
 * ARGS :
 * RETURN : One after registration, zero for an incompatible level.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int plasmaWhipRegister(void)
{
	if (modelHash(modelSource, sizeof(whipModel)) != 0x3d9889ce ||
		modelHash(segmentSource, sizeof(segment)) != 0x174872a0 ||
		modelHash(tipSource, sizeof(tip)) != 0x07923191)
		return 0;

	return registerModel(PLASMA_WHIP_CLASS, whipModel, modelSource, sizeof(whipModel), 0x440) &&
		registerModel(PLASMA_WHIP_SEGMENT_CLASS, segment, segmentSource, sizeof(segment), 0x2a0) &&
		registerModel(PLASMA_WHIP_TIP_CLASS, tip, tipSource, sizeof(tip), 0x250);
}

#define WHIP_LINKS (9)

static Moby* links[4][WHIP_LINKS];
static short linkIds[4][WHIP_LINKS];
static VECTOR points[4][WHIP_LINKS + 1];
static PartInstance_t* (*part17)(float, float, float, float, VECTOR, int, VECTOR, u32, int);
static void (*part19)(float, float, VECTOR, VECTOR, int);

/*
 * NAME : prepareWhip
 * DESCRIPTION : Inherit native melee animations and grip offsets.
 * NOTES :
 * ARGS :
 * RETURN : One when the whip is available.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int prepareWhip(void)
{
	const GadgetDef* native = getGadgetDef(plasmaWhip.animationId);
	if (!native || !plasmaWhipRegister())
		return 0;

	for (int c = 0; c < 4; ++c)
		for (int i = 0; i < WHIP_LINKS; ++i)
			links[c][i] = 0;
	part17 = (void*)GetAddressImmediate(&vaParticle17);
	part19 = (void*)GetAddressImmediate(&vaParticle19);
	GadgetDef* def = &plasmaWhip.definition;
	*def = *native;
	def->mobyClass = PLASMA_WHIP_CLASS;
	def->sprite = PLASMA_WHIP_ICON;
	def->unk_20 &= 0xff;
	return 1;
}

/*
 * NAME : stopWhipSound
 * DESCRIPTION : Stop the persistent voice and reset the local swing.
 * NOTES :
 * ARGS : canvas
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void stopWhipSound(int canvas)
{
	if (motion[canvas].loop)
		stopVoice(motion[canvas].loop);
	motion[canvas] = (whipMotion_t){0, 0, 0, 0, 0};
}

/*
 * NAME : plasmaWhipLeave
 * DESCRIPTION : Release the bank before leaving Local Play or changing maps.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void plasmaWhipLeave(void)
{
	for (int i = 0; i < 4; ++i)
		stopWhipSound(i);
	unloadBank(&bank);
}

/*
 * NAME : requestWhipBank
 * DESCRIPTION : Queue the private sound bank when the retail loader is idle.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void requestWhipBank(void)
{
	if (bankReady)
		requestBank(&bank, soundApi, soundBank);
}

/*
 * NAME : whipFire
 * DESCRIPTION : Feed the configured weapon button into the native melee states.
 * NOTES : The game uses logical pad bits here. Leave Square and the physical pad untouched.
 * ARGS : player, state
 * RETURN : Current decoded state after any requested transition.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int whipFire(Player* player, int state)
{
	PAD* pad = player->pPad;
	if (!pad || player->pauseOn || player->pauseTimer || player->gadgetsOff ||
		player->hideWeapon || player->gadget.weapon.detached || (u32)player->mpIndex >= 8)
		return state;

	int camera = GAME_LOCAL_SETTINGS->FirstPersonModeOn[player->mpIndex];
	int fire = camera ? 0x28 : 0x20;
	if (!(pad->bitsOn & fire) || (pad->bits & 0x90))
		return state;

	int next = PLAYER_STATE_COMBO_ATTACK;
	switch (state) {
		case PLAYER_STATE_IDLE:
		case PLAYER_STATE_WALK:
		case PLAYER_STATE_SKID:
		case PLAYER_STATE_CROUCH:
		case PLAYER_STATE_LOOK:
			if (state == PLAYER_STATE_CROUCH || state == PLAYER_STATE_LOOK)
				next = PLAYER_STATE_THROW_ATTACK;
			break;
		case PLAYER_STATE_COMBO_ATTACK:
			if (player->timers.state < 7 || player->attack.id >= 2)
				return state;
			break;
		case PLAYER_STATE_FALL:
		case PLAYER_STATE_JUMP:
		case PLAYER_STATE_RUN_JUMP:
		case PLAYER_STATE_DOUBLE_JUMP:
		case PLAYER_STATE_FLIP_JUMP:
		case PLAYER_STATE_GLIDE:
			next = PLAYER_STATE_JUMP_ATTACK;
			break;
		default:
			return state;
	}
	PlayerVTable* vtable = (PlayerVTable*)player->guber.Vtable;
	if (vtable && vtable->UpdateState)
		vtable->UpdateState(player, next, 1, 0, 0);
	return playerGetState(player);
}

/*
 * NAME : updateWhipMotion
 * DESCRIPTION : Drive the links from the multiplayer melee animation.
 * NOTES : Phoenix uses combo sequences 23-25. Multiplayer retargets the same swings to 86 joints.
 * ARGS : canvas
 * RETURN : Current chain pose parameters.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static whipMotion_t* updateWhipMotion(int canvas)
{
	Player* player = playerGetFromSlot(canvas);
	whipMotion_t* pose = &motion[canvas];
	int state = whipFire(player, playerGetState(player));
	int ticks = player->timers.state;
	int attack = 0;
	if (state == PLAYER_STATE_COMBO_ATTACK)
		attack = 1 + player->attack.id;
	else if (state == PLAYER_STATE_JUMP_ATTACK || state == PLAYER_STATE_THROW_ATTACK)
		attack = -state;
	if (attack != pose->attack) {
		pose->attack = attack;
		if (attack)
			playEffect(&bank, 1);
	}
	if (!pose->loop && bank.handle && pose->retry-- <= 0) {
		pose->loop = playEffect(&bank, 0);
		pose->retry = 60;
	}
	if (!pose->length)
		pose->length = 0.2f;
	float length = 0.2f;
	float stiffness = 0.1f;
	if (state == PLAYER_STATE_COMBO_ATTACK) {
		length = ticks < 7 ? 0.25f : player->attack.id == 2 ? 0.6f : 0.9f;
		stiffness = ticks < 7 ? 0.5f : player->attack.id == 2 ? 0.8f : 0.9f;
	} else if (state == PLAYER_STATE_JUMP_ATTACK && ticks > 6) {
		length = stiffness = ticks > 20 ? 0.8f : 0.7f;
	}
	if (ticks < 7 && state == PLAYER_STATE_COMBO_ATTACK)
		pose->length = length;
	float delta = length - pose->length;
	pose->length += delta > 0.2f ? 0.2f : delta < -0.2f ? -0.2f : delta;
	pose->stiffness = stiffness;
	return pose;
}

/*
 * NAME : releaseWhip
 * DESCRIPTION : Release the eight segments and tip belonging to this handle.
 * NOTES :
 * ARGS : canvas
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void releaseWhip(int canvas)
{
	stopWhipSound(canvas);
	for (int i = 0; i < WHIP_LINKS; ++i) {
		Moby* link = links[canvas][i];
		if (link && !mobyIsDestroyed(link) && link->UID == linkIds[canvas][i] &&
			link->oClass == (i == WHIP_LINKS - 1 ? PLASMA_WHIP_TIP_CLASS : PLASMA_WHIP_SEGMENT_CLASS))
			mobyDestroy(link);
		links[canvas][i] = 0;
	}
}

/*
 * NAME : emitWhipParticles
 * DESCRIPTION : Emit the base campaign whip's idle particles along a link.
 * NOTES : Multiplayer dispatches each particle's own update routine.
 * ARGS : start, end
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void emitWhipParticles(VECTOR start, VECTOR end)
{
	VECTOR position, velocity = {0, 0, 0, 0};
	for (int i = 0; i < 2; ++i) {
		float t = randRangeFloat(0, 1);
		for (int j = 0; j < 3; ++j)
			position[j] = start[j] + (end[j] - start[j]) * t;
		position[3] = 0;
		u32 color = 0x5f404000 | randRangeInt(64, 100);
		PartInstance_t* p = part61(21000.0f, 46200.0f, 0, position, velocity,
			randRangeInt(6, 12), color, 1, 0x3f, 0, 1);
		if (p)
			p->tex = 0x0f;
		velocity[2] = randRangeFloat(0.0025f, 0.01f);
		if (!i) {
			p = part17(0, 0.99f, 0.995f, randRangeFloat(21000, 42000), position,
				randRangeInt(1, 5), velocity, 0x404000 | randRangeInt(70, 150), 2);
			if (p)
				p->gs_alpha = randRangeInt(0, 2) ? 0x48 : 0x44;
		}
		if (!randRangeInt(0, 99))
			part19(-1, 0, position, velocity, 0);
		velocity[2] = 0;
	}
}

/*
 * NAME : whipIdle
 * DESCRIPTION : Follow the grip with the nine-link chain during idles and attacks.
 * NOTES : The wrench grip supplies the anchor in place of the campaign hero joint.
 * ARGS : model, canvas
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void whipIdle(Moby* model, int canvas)
{
	GameCamera* camera = cameraGetGameCamera(canvas);
	whipMotion_t* pose = updateWhipMotion(canvas);
	bindTexture(canvas, texture, (u64*)(whipModel + 0x440));
	VECTOR* chain = points[canvas];
	for (int j = 0; j < 3; ++j)
		chain[0][j] = model->position[j] + 0.32f * model->rMtx.v0[j];

	for (int i = 0; i < WHIP_LINKS; ++i) {
		Moby* link = links[canvas][i];
		int type = i == WHIP_LINKS - 1 ? PLASMA_WHIP_TIP_CLASS : PLASMA_WHIP_SEGMENT_CLASS;
		float* start = chain[i];
		float* end = chain[i + 1];
		if (link && (mobyIsDestroyed(link) || link->UID != linkIds[canvas][i] || link->oClass != type)) {
			releaseWhip(canvas);
			return;
		}
		if (!link) {
			link = mobySpawn(type, 0x80);
			if (!link) {
				releaseWhip(canvas);
				return;
			}
			links[canvas][i] = link;
			linkIds[canvas][i] = link->UID;
			link->scale = link->pClass->gScale * 0.2f;
			link->pUpdate = 0;
			link->modeBits = MOBY_MODE_BIT_NO_UPDATE | MOBY_MODE_BIT_NO_POST_UPDATE |
				MOBY_MODE_BIT_LOCK_ROTATION | MOBY_MODE_BIT_DRAW_TRANSPARENT_WEIRD;
			link->alpha = 0x3c;
			link->primaryColor = 0x002040bf;
			link->drawDist = model->drawDist;
			for (int j = 0; j < 3; ++j)
				end[j] = start[j] + 0.1f * model->rMtx.v0[j];
		}
		Moby* parent = i ? links[canvas][i - 1] : model;
		VECTOR direction, from, to;
		for (int j = 0; j < 3; ++j) {
			direction[j] = end[j] - start[j];
			from[j] = to[j] = end[j];
		}
		from[3] = to[3] = direction[3] = 0;
		from[2] += 0.5f;
		to[2] -= 0.5f;
		float floor = -100000.0f;
		if (CollLine_Fix(from, to, 2, model, 0))
			floor = CollLine_Fix_GetHitPosition()[2] + 0.15f;

		float length = sqrtf(direction[0]*direction[0] + direction[1]*direction[1] + direction[2]*direction[2]);
		for (int j = 0; j < 3; ++j) {
			float target = parent->rMtx.v0[j];
			if (j == 2 && start[j] + pose->length * target < floor)
				target = (floor - start[j]) / pose->length;
			float previous = length > 0.0001f ? direction[j] / length : target;
			direction[j] = previous + (target - previous) * pose->stiffness;
		}
		float xy = sqrtf(direction[0]*direction[0] + direction[1]*direction[1]);
		length = sqrtf(xy*xy + direction[2]*direction[2]);
		if (length < 0.0001f)
			return;
		for (int j = 0; j < 3; ++j) {
			link->rMtx.v0[j] = direction[j] / length;
			link->position[j] = end[j] = start[j] + link->rMtx.v0[j] * pose->length;
		}
		link->rMtx.v1[0] = xy > 0.0001f ? -direction[1] / xy : 0;
		link->rMtx.v1[1] = xy > 0.0001f ? direction[0] / xy : 1;
		link->rMtx.v1[2] = 0;
		link->rMtx.v2[0] = -link->rMtx.v0[2] * link->rMtx.v1[1];
		link->rMtx.v2[1] = link->rMtx.v0[2] * link->rMtx.v1[0];
		link->rMtx.v2[2] = xy / length;
		// NO_POST_UPDATE skips the native bounds pass. Each link can swing
		// behind the camera even while the handle is in front of it.
		const float* bounds = link->pClass->bSphere;
		float depth = 0;
		for (int j = 0; j < 3; ++j) {
			float offset = bounds[0] * link->rMtx.v0[j] + bounds[1] * link->rMtx.v1[j] +
				bounds[2] * link->rMtx.v2[j];
			link->bSphere[j] = link->position[j] * 1024.0f + offset * link->scale;
			depth += (link->bSphere[j] - camera->pos[j] * 1024.0f) * camera->uMtx.v0[j];
		}
		link->bSphere[3] = bounds[3] * link->scale;
		// Keep the entire mesh outside the half-unit near-camera margin.
		// Always simulate the hidden links so the chain stays continuous.
		if (depth <= link->bSphere[3] + 512.0f) {
			link->modeBits |= MOBY_MODE_BIT_HIDDEN;
			continue;
		}
		link->modeBits &= ~MOBY_MODE_BIT_HIDDEN;
		if (i && part61 && part17 && part19)
			emitWhipParticles(start, end);
	}
}

campaignGadget_t plasmaWhip = {
	.scale = 0.3f,
	.idle = whipIdle,
	.release = releaseWhip,
	.name = "Plasma Whip",
	.load = plasmaWhipLoadAssets,
	.animationId = GADGET_ID_WRENCH,
	.prepare = prepareWhip,
	.update = requestWhipBank,
	.leave = plasmaWhipLeave
};
