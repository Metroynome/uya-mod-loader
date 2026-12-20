#include <libuya/interop.h>
#include <libuya/player.h>
#include <libuya/game.h>
#include <libuya/math.h>
#include <libuya/collision.h>
#include "update.h"
#include "../../shared.h"

#define FLAIL_PATH "host0:uya/custom-gadgets/gadgets/gadget8454/assets/"
// Only the low byte of the imported ID selects a reserved candidate.
// Neither 0x61xx ID may index UYA's 8192-byte class lookup.
#define HANDLE_SCALE (1.75f)
#define HANDLE_CLASS (0x1d00 | (FLAIL_ID & 0xff))
#define HEAD_CLASS (0x1d00 | (FLAIL_HEAD_ID & 0xff))
#if UYA_PAL
#define HUD_BANK_PTR (0x00240280)
#else
#define HUD_BANK_PTR (0x00240400)
#endif
#define FLAIL_SPRITE (0xeaae)
#define SPIN_FRAMES (16)
#define WINDUP_TICKS (28)
#define SLAM_TICKS (60)
#define IMPACT_TICK (20)

typedef enum flailPhase {
	FLAIL_READY,
	FLAIL_WINDUP,
	FLAIL_SPIN,
	FLAIL_SLAM
} flailPhase_e;
#define SPIN_TICKS (2 * SPIN_FRAMES)
#define FLAIL_DAMAGE (20.0f)

typedef struct flailState {
	/* 0x00 */ Moby* head;
	/* 0x04 */ int uid;
	/* 0x08 */ float ticks;
	/* 0x0c */ int hit;
	/* 0x10 */ Moby* hero;
	/* 0x14 */ int heroUid;
	/* 0x18 */ u32 savedFrames[2];
	/* 0x20 */ float savedBlend;
	/* 0x24 */ Player* owner;
	/* 0x28 */ void* arms[2];
	/* 0x30 */ float weights[2];
	/* 0x38 */ flailPhase_e phase;
	/* 0x3c */ float releasePosition[3];
	/* 0x48 */ Moby* pendingHandle;
	/* 0x4c */ int handleUid;
	/* 0x50 */ float step;
} flailState_t;

static variableAddressCompact_t vaArmBlendCall = {
#if UYA_PAL
	.Bakisi = VA_COMPACT_BASE(0x004fe15c),
	.Hoven = VA_COMPACT_OFFSET(0x004fe15c, 0x00500274),
	.OutpostX12 = VA_COMPACT_OFFSET(0x004fe15c, 0x004f5b4c),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x004fe15c, 0x004f32e4),
	.Metropolis = VA_COMPACT_OFFSET(0x004fe15c, 0x004f2634),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x004fe15c, 0x004efecc),
	.CommandCenter = VA_COMPACT_OFFSET(0x004fe15c, 0x004efe94),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x004fe15c, 0x004f2714),
	.AquatosSewers = VA_COMPACT_OFFSET(0x004fe15c, 0x004f1a14),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x004fe15c, 0x004f1394),
#else
	.Bakisi = VA_COMPACT_BASE(0x004fb9d8),
	.Hoven = VA_COMPACT_OFFSET(0x004fb9d8, 0x004fda30),
	.OutpostX12 = VA_COMPACT_OFFSET(0x004fb9d8, 0x004f3348),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x004fb9d8, 0x004f0b60),
	.Metropolis = VA_COMPACT_OFFSET(0x004fb9d8, 0x004efeb0),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x004fb9d8, 0x004ed6c8),
	.CommandCenter = VA_COMPACT_OFFSET(0x004fb9d8, 0x004ed850),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x004fb9d8, 0x004f0090),
	.AquatosSewers = VA_COMPACT_OFFSET(0x004fb9d8, 0x004ef3d0),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x004fb9d8, 0x004eed10),
#endif
};

static variableAddressCompact_t vaAttachmentCall = {
#if UYA_PAL
	.Bakisi = VA_COMPACT_BASE(0x00510f70),
	.Hoven = VA_COMPACT_OFFSET(0x00510f70, 0x00513088),
	.OutpostX12 = VA_COMPACT_OFFSET(0x00510f70, 0x00508960),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x00510f70, 0x005060f8),
	.Metropolis = VA_COMPACT_OFFSET(0x00510f70, 0x00505448),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x00510f70, 0x00502ce0),
	.CommandCenter = VA_COMPACT_OFFSET(0x00510f70, 0x00502ca8),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x00510f70, 0x00505528),
	.AquatosSewers = VA_COMPACT_OFFSET(0x00510f70, 0x00504828),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x00510f70, 0x005041a8),
#else
	.Bakisi = VA_COMPACT_BASE(0x0050e758),
	.Hoven = VA_COMPACT_OFFSET(0x0050e758, 0x005107b0),
	.OutpostX12 = VA_COMPACT_OFFSET(0x0050e758, 0x005060c8),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x0050e758, 0x005038e0),
	.Metropolis = VA_COMPACT_OFFSET(0x0050e758, 0x00502c30),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x0050e758, 0x00500448),
	.CommandCenter = VA_COMPACT_OFFSET(0x0050e758, 0x005005d0),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x0050e758, 0x00502e10),
	.AquatosSewers = VA_COMPACT_OFFSET(0x0050e758, 0x00502150),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x0050e758, 0x00501a90),
#endif
};

static void (*nativeAttach)(Player*, Moby*);
static u32* attachCall;
static u32 savedAttach;
static void attachFlail(Player* player, Moby* hero);
static void updateChain(Player* player, Moby* handle, int canvas, float step);

static flailState_t players[4];
static float (*nativeArmBlend)(float*, float, float);
static u32* blendCall;
static u32 savedCall;

/*
 * NAME : blendFlailArm
 * DESCRIPTION : Keep the native wrench layer off the converted swing.
 * NOTES : The game raises this weight after the module update.
 * ARGS : weight, target, step
 * RETURN : Remaining blend distance.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static float blendFlailArm(float* weight, float target, float step)
{
	for (int i = 0; i < 4; ++i) {
		flailState_t* state = &players[i];
		if (!state->hero || state->phase == FLAIL_READY)
			continue;
		for (int j = 0; j < 2; ++j) {
			if (state->arms[j] && (u8*)weight == (u8*)state->arms[j] + 8) {
				*weight = 0;
				return 0;
			}
		}
	}
	return nativeArmBlend(weight, target, step);
}

static u8 handleSource[26240] __attribute__((aligned(16)));
static u8 headSource[86976] __attribute__((aligned(16)));
static u8 handleModel[sizeof(handleSource)] __attribute__((aligned(16)));
static u8 headModel[sizeof(headSource)] __attribute__((aligned(16)));
static u8 texture[17456] __attribute__((aligned(16)));
static u8 icon[2048] __attribute__((aligned(64)));
static u32 savedPalette;
static u32 savedImage;
static struct {
	/* 0x0000 */ u8 windup[11520];
	/* 0x2d00 */ u8 spin[13152];
	/* 0x6060 */ u8 slam[24640];
} clips __attribute__((aligned(16)));
/*
 * NAME : setFlailIcon
 * DESCRIPTION : Borrow the unused Rift Inducer sprite in the multiplayer HUD.
 * NOTES : Sarathos sprite 0x753c uses a 256-color palette and 32x32 indexed image.
 * ARGS : enable
 * RETURN : Nonzero when the expected HUD layout is available.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int setFlailIcon(int enable)
{
	u32 base = *(volatile u32*)HUD_BANK_PTR;
	if (base < 0x00100000 || base > 0x01ffe000 || (base & 3))
		return 0;
	u32* bank = (u32*)base;
	if (bank[0] != 0x00da008a || bank[1] != 0xb4 || bank[2] != 0x504 ||
		bank[3] != 0x86c || bank[4] != 0xd0c || bank[0x184 / 4] != (0x10000 | FLAIL_SPRITE) ||
		bank[0x188 / 4] != 56 || bank[0x5e4 / 4] != 0x0062001a || bank[0x1020 / 4] != 0x05050000)
		return 0;
	u32* palette = bank + (0x86c + 26 * 8) / 4;
	u32* image = bank + (0xd0c + 98 * 8) / 4;
	if (enable) {
		savedPalette = *palette;
		savedImage = *image;
		*palette = (u32)icon;
		*image = (u32)(icon + 1024);
	} else if (*palette == (u32)icon && *image == (u32)(icon + 1024)) {
		*palette = savedPalette;
		*image = savedImage;
	}
	return 1;
}

/*
 * NAME : leaveFlail
 * DESCRIPTION : Release the multiplayer HUD slot on map exit.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void leaveFlail(void)
{
	if (blendCall && *blendCall == (0x0c000000 | ((u32)blendFlailArm >> 2)))
		*blendCall = savedCall;
	blendCall = 0;
	if (attachCall && *attachCall == (0x0c000000 | ((u32)attachFlail >> 2)))
		*attachCall = savedAttach;
	attachCall = 0;
	setFlailIcon(0);
}

// Read original GIF usage records before UYA relocates their packet addresses.
/*
 * NAME : bindPackets
 * DESCRIPTION : Use one shared texture for the Flail's packet groups.
 * NOTES : The last record marks its packet address with bit 31.
 * ARGS : canvas, model, source, first
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void bindPackets(int canvas, u8* model, const u8* source, int first)
{
	const u32* usage = (const u32*)(source + *(const u32*)(source + 0x20));
	u32 packet;
	do {
		packet = usage[3];
		u64* material = (u64*)(model + (packet & 0x7fffffff) + 0x30);
		if (first)
			bindTexture(canvas, texture, material);
		else
			bindExtraMaterial(canvas, material);
		first = 0;
		usage += 4;
	} while (!(packet & 0x80000000));
}

/*
 * NAME : loadFlail
 * DESCRIPTION : Check the converted Sarathos assets before registration.
 * NOTES :
 * ARGS : api
 * RETURN : Zero on success.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int loadFlail(const moduleApi_t* api)
{
	if (!readAsset(api, FLAIL_PATH "model.bin", handleSource, sizeof(handleSource)) ||
		!readAsset(api, FLAIL_PATH "head.bin", headSource, sizeof(headSource)) ||
		!readAsset(api, FLAIL_PATH "icon.bin", icon, sizeof(icon)) ||
		modelHash(icon, sizeof(icon)) != 0x9d31b5f0 ||
		!readAsset(api, FLAIL_PATH "texture.bin", texture, sizeof(texture)) ||
		!readAsset(api, FLAIL_PATH "anim/hero/spin.bin", clips.spin, sizeof(clips.spin)) ||
		!readAsset(api, FLAIL_PATH "anim/hero/windup.bin", clips.windup, sizeof(clips.windup)) ||
		!readAsset(api, FLAIL_PATH "anim/hero/slam.bin", clips.slam, sizeof(clips.slam)))
		return -1;
	if (!validateModel(handleSource, sizeof(handleSource)) ||
		!validateModel(headSource, sizeof(headSource)) ||
		modelHash(handleSource, sizeof(handleSource)) != 0x349f7bae ||
		modelHash(headSource, sizeof(headSource)) != 0xf456aa21 ||
		modelHash(texture, sizeof(texture)) != 0x4c911b36 ||
		modelHash(clips.windup, sizeof(clips.windup)) != 0x4f2526ea ||
		modelHash(clips.slam, sizeof(clips.slam)) != 0xf66a59e0 ||
		modelHash(clips.spin, sizeof(clips.spin)) != 0x5b4ef99e)
		return -1;
	return 0;
}

/*
 * NAME : prepareFlail
 * DESCRIPTION : Register the two models without replacing any map classes.
 * NOTES :
 * ARGS :
 * RETURN : Nonzero on success.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int prepareFlail(void)
{
	const GadgetDef* grip = getGadgetDef(GADGET_ID_WRENCH);
	if (!grip || !damageDirect || !canRegisterClass(HANDLE_CLASS, 2) ||
		!canRegisterClass(HEAD_CLASS, 2))
		return 0;
	if (!registerModel(HANDLE_CLASS, handleModel, handleSource, sizeof(handleModel), 0x6e0) ||
		!registerModel(HEAD_CLASS, headModel, headSource, sizeof(headModel), 0xb80))
		return 0;
	// Sarathos gadget 15. Keep UYA grip, tags and sprite namespace.
	GadgetDef* def = &scorpionFlail.definition;
	*def = *grip;
	def->mobyClass2 = -1;
	def->isWeapon = 1;
	def->padButton = 0x20;
	def->ammoAmount = 20;
	def->metersPerSec = 1.0f;
	def->shotsPerSec = 2.0f;
	def->damage = FLAIL_DAMAGE;
	def->damage2 = 30.0f; // Fourth DL damage entry, unused by the current hit routine.
	def->gadgetTargetFunc = 0;
	def->mobyClass = HANDLE_CLASS;
	if (setFlailIcon(1))
		def->sprite = FLAIL_SPRITE;
	def->unk_20 &= 0xff;
	for (int i = 0; i < 4; ++i)
		players[i] = (flailState_t){.head = 0};
	u32* call = (u32*)GetAddressImmediate(&vaAttachmentCall);
	if (call && (*call >> 26) == 3 && call[-1] == 0x8e052524 && call[1] == 0x0200202d) {
		u32* fn = (u32*)((*call & 0x03ffffff) << 2);
		if ((u32)fn >= 0x00400000 && (u32)fn < 0x00600000 &&
			fn[0] == 0x27bdff50 && fn[1] == 0xffb20070) {
			nativeAttach = (void*)fn;
			savedAttach = *call;
			attachCall = call;
			*call = 0x0c000000 | ((u32)attachFlail >> 2);
		}
	}
	call = (u32*)GetAddressImmediate(&vaArmBlendCall);
	if (call && (*call >> 26) == 3 && call[1] == 0x26240008 && call[2] == 0xa6200030) {
		u32* fn = (u32*)((*call & 0x03ffffff) << 2);
		if ((u32)fn >= 0x00400000 && (u32)fn < 0x00600000 &&
			fn[0] == 0xc4800000 && fn[1] == 0x46006001) {
			nativeArmBlend = (void*)fn;
			savedCall = *call;
			blendCall = call;
			*call = 0x0c000000 | ((u32)blendFlailArm >> 2);
		}
	}
	return 1;
}

/*
 * NAME : restorePose
 * DESCRIPTION : Restore only frame pointers still owned by this swing.
 * NOTES :
 * ARGS : state
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void restorePose(flailState_t* state)
{
	Moby* hero = state->hero;
	if (hero && !mobyIsDestroyed(hero) && hero->UID == state->heroUid) {
		for (int i = 0; i < 2; ++i) {
			void* arm = state->owner->animLayers.pArmBlenders[i];
			if (arm && arm == state->arms[i] && ((float*)arm)[2] == 0)
				((float*)arm)[2] = state->weights[i];
			state->arms[i] = 0;
		}
		u32* frames = (u32*)((u8*)hero + 0x58);
		for (int i = 0; i < 2; ++i) {
			if (frames[i] - (u32)&clips < sizeof(clips)) {
				frames[i] = state->savedFrames[i];
				*(float*)((u8*)hero + 0x44) = state->savedBlend;
			}
		}
	}
	state->hero = 0;
	state->phase = FLAIL_READY;
	state->ticks = 0;
	state->hit = 0;
}

/*
 * NAME : attackPose
 * DESCRIPTION : Apply the current attack clip on the local hero only.
 * NOTES : Bakisi stores the current and next expanded frames at 0x58 and 0x5c.
 * ARGS : state, player
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void attackPose(flailState_t* state, Player* player)
{
	Moby* hero = player->pMoby;
	if (state->hero && (!hero || state->hero != hero || state->heroUid != hero->UID))
		restorePose(state);
	if (!hero || !hero->pClass || hero->pClass->joint_cnt != 86)
		return;
	u32* frames = (u32*)((u8*)hero + 0x58);
	float* blend = (float*)((u8*)hero + 0x44);
	// The wrench arm overlays otherwise replace the swing's wrist motion.
	state->owner = player;
	for (int i = 0; i < 2; ++i) {
		void* arm = player->animLayers.pArmBlenders[i];
		if (!arm)
			continue;
		float* weight = (float*)((u8*)arm + 0x08);
		if (state->arms[i] != arm || *weight != 0)
			state->weights[i] = *weight;
		state->arms[i] = arm;
		*weight = 0;
	}
	state->hero = hero;
	state->heroUid = hero->UID;
	if (frames[0] - (u32)&clips >= sizeof(clips))
		state->savedBlend = *blend;
	for (int i = 0; i < 2; ++i) {
		if (frames[i] - (u32)&clips >= sizeof(clips))
			state->savedFrames[i] = frames[i];
		const u8* clip = state->phase == FLAIL_SPIN ? clips.spin :
			state->phase == FLAIL_SLAM ? clips.slam : clips.windup;
		int key = (int)(state->ticks * 0.5f) + i;
		if (key >= clip[0x10])
			key = state->phase == FLAIL_SPIN ? 0 : clip[0x10] - 1;
		frames[i] = (u32)clip + ((const u32*)(clip + 0x1c))[key];
	}
	*blend = state->ticks * 0.5f - (int)(state->ticks * 0.5f);
}

/*
 * NAME : ownsHead
 * DESCRIPTION : Reject destroyed or recycled head instances.
 * NOTES :
 * ARGS : state
 * RETURN : Nonzero for a live Flail head.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int ownsHead(flailState_t* state)
{
	Moby* head = state->head;
	return head && !mobyIsDestroyed(head) && head->UID == state->uid && head->oClass == HEAD_CLASS;
}

/*
 * NAME : releaseFlail
 * DESCRIPTION : Stop spinning and remove the detached head.
 * NOTES :
 * ARGS : canvas
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void releaseFlail(int canvas)
{
	flailState_t* state = &players[canvas];
	restorePose(state);
	if (ownsHead(state))
		mobyDestroy(state->head);
	state->pendingHandle = 0;
	state->head = 0;
}

/*
 * NAME : hitPlayers
 * DESCRIPTION : Hit each opposing player once per revolution.
 * NOTES :
 * ARGS : state, owner, direction
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void hitPlayers(flailState_t* state, Player* owner, VECTOR direction)
{
	Moby* head = state->head;
	for (int i = 0; i < 8; ++i) {
		Player* target = playerGetAll()[i];
		if (!target || target == owner || !target->pMoby || target->mpTeam == owner->mpTeam ||
			(state->hit & (1 << i)))
			continue;
		VECTOR point = {0, 0, 0, 0};
		float distance = 0;
		for (int j = 0; j < 3; ++j) {
			point[j] = target->pMoby->position[j] + (j == 2 ? 1.0f : 0);
			float delta = point[j] - head->position[j];
			distance += delta * delta;
		}
		if (distance > 1.44f || (CollLine_Fix(owner->gadget.weapon.pMoby->position,
			point, 0, owner->pMoby, 0) && CollLine_Fix_GetHitMoby() != target->pMoby))
			continue;
		state->hit |= 1 << i;
		damageDirect(scorpionFlail.definition.damage, target->pMoby, owner->pMoby, 0, point, direction);
	}
}

/*
 * NAME : updateFlail
 * DESCRIPTION : Drive the spinning head from the same clock as the converted hero clip.
 * NOTES :
 * ARGS : handle, canvas
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void updateFlail(Moby* handle, int canvas)
{
	Player* player = playerGetFromSlot(canvas);
	flailState_t* state = &players[canvas];
	if (!player || !player->pMoby || (u32)player->mpIndex >= 8)
		return;
	bindPackets(canvas, handleModel, handleSource, 1);
	bindPackets(canvas, headModel, headSource, 0);

	if (!ownsHead(state)) {
		state->head = mobySpawn(HEAD_CLASS, 0);
		if (!state->head)
			return;
		state->uid = state->head->UID;
		state->head->pUpdate = 0;
		state->head->modeBits = MOBY_MODE_BIT_LOCK_ROTATION | MOBY_MODE_BIT_NO_UPDATE |
			MOBY_MODE_BIT_NO_POST_UPDATE;
		// Sarathos 0x00434578 scales the head independently of its handle.
		state->head->scale = 2.75f * state->head->pClass->gScale;
	}
	Moby* head = state->head;
	head->drawDist = handle->drawDist;
	head->alpha = handle->alpha;
	head->lights = handle->lights;
	int fire = scorpionFlail.definition.padButton;
	if (GAME_LOCAL_SETTINGS->FirstPersonModeOn[player->mpIndex])
		fire |= 0x08;
	int mode = playerGetState(player);
	int allowed = player->pPad && !player->pauseOn && !player->pauseTimer && !player->gadgetsOff &&
		!player->hideWeapon && !player->gadget.weapon.detached &&
		!(player->pPad->bits & 0x90) &&
		(mode == PLAYER_STATE_IDLE || mode == PLAYER_STATE_WALK || mode == PLAYER_STATE_SKID);
	// UYA lacks DL hero state 145. Keep its phases local to the equipped gadget.
	// Read raw forward pressure before suppressing locomotion. Keep a dead zone.
	int forward = allowed ? 104 - player->pPad->ljoy_v : 0;
	float step = 1.0f + (forward > 0 ? forward * (0.20f / 104.0f) : 0);
	int held = allowed && (player->pPad->bits & fire);
	if (!allowed || (state->phase == FLAIL_SLAM && state->ticks >= SLAM_TICKS))
		restorePose(state);
	if (state->phase == FLAIL_READY && held)
		state->phase = FLAIL_WINDUP;
	if ((state->phase == FLAIL_WINDUP || state->phase == FLAIL_SPIN) && !held) {
		for (int j = 0; j < 3; ++j)
			state->releasePosition[j] = head->position[j];
		state->phase = FLAIL_SLAM;
		state->ticks = state->hit = 0;
	} else if (state->phase == FLAIL_WINDUP && state->ticks >= WINDUP_TICKS) {
		state->phase = FLAIL_SPIN;
		state->ticks -= WINDUP_TICKS;
	}
	if (state->phase != FLAIL_READY) {
		// DL InitBodyState handles 0x91 internally. Never pass that ID to UYA.
		PlayerVTable* vt = (PlayerVTable*)player->guber.Vtable;
		if (vt && vt->ZeroMovement && state->phase == FLAIL_WINDUP && !state->ticks)
			vt->ZeroMovement(player);
		for (int j = 0; j < 2; ++j) {
			player->stickInput[j] = 0;
			player->move.behavior[j] = 0;
			player->move.actualFromBehavior2D[j] = 0;
		}
		player->move.speed2D = 0;
		player->move.forwardSpeed = 0;
		if (vt && vt->UpdateState && mode != PLAYER_STATE_IDLE)
			vt->UpdateState(player, PLAYER_STATE_IDLE, 1, 0, 0);
		// UYA's aim twist rotates the torso after the authored arm pose.
		// Leave head tracking and the other hand's independent layers alone.
		HeroTweaker* torso = &player->tweaker[1];
		if (torso->joint == 10 && torso->manip.jointId == 0x70000080) {
			for (int axis = 0; axis < 3; ++axis) {
				torso->rot[axis] = 0;
				torso->speed[axis] = 0;
				torso->target[axis] = 0;
			}
		}
		attackPose(state, player);
	}
	if (!attachCall) {
		updateChain(player, handle, canvas, step);
		return;
	}
	state->owner = player;
	state->pendingHandle = handle;
	state->handleUid = handle->UID;
	state->step = step;
}

/*
 * NAME : attachFlail
 * DESCRIPTION : Attach after the native hand matrices have been refreshed.
 * NOTES : Consume the pending update only once per local player.
 * ARGS : player, hero
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void attachFlail(Player* player, Moby* hero)
{
	nativeAttach(player, hero);
	for (int canvas = 0; canvas < 4; ++canvas) {
		flailState_t* state = &players[canvas];
		Moby* handle = state->pendingHandle;
		if (!handle || state->owner != player)
			continue;
		state->pendingHandle = 0;
		if (!hero || hero != player->pMoby || !ownsHead(state) || mobyIsDestroyed(handle) ||
			handle->UID != state->handleUid || handle->oClass != HANDLE_CLASS)
			return;
		updateChain(player, handle, canvas, state->step);
		return;
	}
}

/*
 * NAME : updateChain
 * DESCRIPTION : Use the same hand pose for the handle, chain and hit checks.
 * NOTES :
 * ARGS : player, handle, canvas, step
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void updateChain(Player* player, Moby* handle, int canvas, float step)
{
	flailState_t* state = &players[canvas];
	Moby* head = state->head;
	VECTOR* joint = player->joints.gadgetMtxs0;
	for (int j = 0; j < 3; ++j) {
		handle->rMtx.v0[j] = joint[0][j];
		handle->rMtx.v1[j] = joint[1][j];
		handle->rMtx.v2[j] = joint[2][j];
		handle->position[j] = joint[3][j];
	}
	head->rMtx = handle->rMtx;
	int slam = state->phase == FLAIL_SLAM;
	int impact = slam && state->ticks < IMPACT_TICK && state->ticks + step >= IMPACT_TICK;
	int spinning = state->phase == FLAIL_SPIN;
	int winding = state->phase == FLAIL_WINDUP;
	float extension = winding ? state->ticks / (float)WINDUP_TICKS : 1;
	extension *= extension * (3 - 2 * extension);
	float angle = spinning ? state->ticks * (6.2831853f / SPIN_TICKS) :
		winding ? (state->ticks - WINDUP_TICKS) * (6.2831853f / SPIN_TICKS) : 0;
	float x = cosf(angle);
	float z = sinf(angle);
	VECTOR direction = {0, 0, 0, 0};
	VECTOR start = {0, 0, 0, 0};
	for (int j = 0; j < 3; ++j) {
		// Bind position of handle joint 2 in the original 8454 skeleton.
		start[j] = handle->position[j] + HANDLE_SCALE * (0.289f * handle->rMtx.v0[j] -
			0.122f * handle->rMtx.v1[j] - 0.043f * handle->rMtx.v2[j]);
		direction[j] = x * player->pMoby->rMtx.v0[j] + z * player->pMoby->rMtx.v1[j];
		head->position[j] = start[j];
		if (spinning || winding) {
			float orbit = start[j] + (j == 2 ? -0.15f : direction[j] * 1.95f);
			head->position[j] += (orbit - head->position[j]) * extension;
		} else if (slam && state->ticks < IMPACT_TICK) {
			float blend = 1 - state->ticks / (float)IMPACT_TICK;
			head->position[j] += (state->releasePosition[j] - head->position[j]) * blend;
		}
	}
	if (spinning) {
		hitPlayers(state, player, direction);
	} else if (slam) {
		// Sequence 51 drops both hands at key 10. Recover towards the grip.
		float t = state->ticks < IMPACT_TICK && !impact ? state->ticks / IMPACT_TICK : 1;
		float reach = state->ticks <= 28 ? 1 : (SLAM_TICKS - state->ticks) / 32.0f;
		VECTOR above = {0, 0, 0, 0};
		VECTOR below = {0, 0, 0, 0};
		for (int j = 0; j < 3; ++j)
			above[j] = below[j] = player->pMoby->position[j] + 2.5f * direction[j];
		above[2] += 2;
		below[2] -= 2;
		float ground = player->pMoby->position[2];
		if (CollLine_Fix(above, below, 2, player->pMoby, 0))
			ground = CollLine_Fix_GetHitPosition()[2];
		for (int j = 0; j < 2; ++j)
			head->position[j] += (above[j] - head->position[j]) * t * reach;
		head->position[2] += (ground + 0.35f - head->position[2]) * t * t * reach +
			1.5f * sinf(t * 3.14159265f);
		if (impact)
			hitPlayers(state, player, direction);
	}
	if (state->phase != FLAIL_READY)
		state->ticks += step;
	if (spinning && state->ticks >= SPIN_TICKS) {
		state->ticks -= SPIN_TICKS;
		state->hit = 0;
	}
	GameCamera* camera = cameraGetGameCamera(canvas);
	if (!camera)
		return;
	int visible = updateLinkBounds(head, camera);
	if (!part61)
		return;
	VECTOR zero = {0, 0, 0, 0};
	// Sarathos 0x00436250 walks 19 spans and connects the last point to the head.
	// Shorten the strip as it retracts so particles never pile up at the grip.
	float lengthSq = 0;
	for (int j = 0; j < 3; ++j) {
		float delta = head->position[j] - start[j];
		lengthSq += delta * delta;
	}
	int spans = 1;
	while (spans < 20 && spans * spans * 0.01f < lengthSq)
		++spans;
	for (int i = 1; i < spans; ++i) {
		VECTOR link = {0, 0, 0, 0};
		float depth = 0;
		float t = (float)i / spans;
		for (int j = 0; j < 3; ++j) {
			link[j] = start[j] + (head->position[j] - start[j]) * t;
			depth += (link[j] - camera->pos[j]) * camera->uMtx.v0[j];
		}
		if (depth < 0.75f)
			continue;
		// Approximate the separate link faces with alternating broad and edge views.
		float size = i & 1 ? 24000 : 15000;
		// Sarathos uses 0xff202020 for both faces. GS alpha 0x80 is fully opaque.
		PartInstance_t* p = part61(size, size, 0, link, zero, 2, 0x80202020, 1, 0x3f, 0, 1);
		if (p) {
			p->tex = 0x0f;
			p->gs_alpha = 0x44;
		}
	}
	if (!visible || state->phase == FLAIL_READY)
		return;
	if (slam && !impact && state->ticks >= IMPACT_TICK)
		return;
	for (int i = 0; i < (impact ? 12 : 1); ++i) {
		float a = i * 0.5235988f;
		VECTOR v = {0, 0, 0.01f, 0};
		if (impact) {
			v[0] = cosf(a) * 0.09f;
			v[1] = sinf(a) * 0.09f;
			v[2] = 0.04f;
		}
		PartInstance_t* p = part61(42000, 12000, 0, head->position, v,
			impact ? 14 : 5, 0x604080ff, 1, 0x3f, 0, 1);
		if (p)
			p->tex = 0x0f;
	}
}

campaignGadget_t scorpionFlail = {
	.name = "Scorpion Flail",
	.load = loadFlail,
	.prepare = prepareFlail,
	.animationId = GADGET_ID_WRENCH,
	.idle = updateFlail,
	.scale = HANDLE_SCALE,
	.release = releaseFlail,
	.leave = leaveFlail
};
