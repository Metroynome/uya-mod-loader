#include "shared.h"
#include <libuya/interop.h>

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

static variableAddressCompact_t vaRegisterClass = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x0046cae0),
	.Hoven = VA_COMPACT_OFFSET(0x0046cae0, 0x0046e690),
	.OutpostX12 = VA_COMPACT_OFFSET(0x0046cae0, 0x00465490),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x0046cae0, 0x00463020),
	.Metropolis = VA_COMPACT_OFFSET(0x0046cae0, 0x00462360),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x0046cae0, 0x0045fb90),
	.CommandCenter = VA_COMPACT_OFFSET(0x0046cae0, 0x00460488),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x0046cae0, 0x00462d08),
	.AquatosSewers = VA_COMPACT_OFFSET(0x0046cae0, 0x00462008),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x0046cae0, 0x00461988),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x0046af78),
	.Hoven = VA_COMPACT_OFFSET(0x0046af78, 0x0046ca68),
	.OutpostX12 = VA_COMPACT_OFFSET(0x0046af78, 0x004638a8),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x0046af78, 0x004614b8),
	.Metropolis = VA_COMPACT_OFFSET(0x0046af78, 0x004607f8),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x0046af78, 0x0045dfa8),
	.CommandCenter = VA_COMPACT_OFFSET(0x0046af78, 0x0045ea60),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x0046af78, 0x004612a0),
	.AquatosSewers = VA_COMPACT_OFFSET(0x0046af78, 0x004605e0),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x0046af78, 0x0045ff20),
#endif
};

static variableAddressCompact_t vaModelAnimation = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x004812c0),
	.Hoven = VA_COMPACT_OFFSET(0x004812c0, 0x00482e80),
	.OutpostX12 = VA_COMPACT_OFFSET(0x004812c0, 0x00479c80),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x004812c0, 0x00477800),
	.Metropolis = VA_COMPACT_OFFSET(0x004812c0, 0x00476b40),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x004812c0, 0x00474380),
	.CommandCenter = VA_COMPACT_OFFSET(0x004812c0, 0x00474c40),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x004812c0, 0x004774c0),
	.AquatosSewers = VA_COMPACT_OFFSET(0x004812c0, 0x004767c0),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x004812c0, 0x00476140),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x0047f4e8),
	.Hoven = VA_COMPACT_OFFSET(0x0047f4e8, 0x00480fe8),
	.OutpostX12 = VA_COMPACT_OFFSET(0x0047f4e8, 0x00477e28),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x0047f4e8, 0x00475a28),
	.Metropolis = VA_COMPACT_OFFSET(0x0047f4e8, 0x00474d68),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x0047f4e8, 0x00472528),
	.CommandCenter = VA_COMPACT_OFFSET(0x0047f4e8, 0x00472fa8),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x0047f4e8, 0x004757e8),
	.AquatosSewers = VA_COMPACT_OFFSET(0x0047f4e8, 0x00474b28),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x0047f4e8, 0x00474468),
#endif
};

static variableAddressCompact_t vaParticle61 = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x004a4dd0),
	.Hoven = VA_COMPACT_OFFSET(0x004a4dd0, 0x004a6ee8),
	.OutpostX12 = VA_COMPACT_OFFSET(0x004a4dd0, 0x0049c7c0),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x004a4dd0, 0x00499f58),
	.Metropolis = VA_COMPACT_OFFSET(0x004a4dd0, 0x004992a8),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x004a4dd0, 0x00496b40),
	.CommandCenter = VA_COMPACT_OFFSET(0x004a4dd0, 0x00496b38),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x004a4dd0, 0x004993b8),
	.AquatosSewers = VA_COMPACT_OFFSET(0x004a4dd0, 0x004986b8),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x004a4dd0, 0x00498038),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x004a29b8),
	.Hoven = VA_COMPACT_OFFSET(0x004a29b8, 0x004a4a10),
	.OutpostX12 = VA_COMPACT_OFFSET(0x004a29b8, 0x0049a328),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x004a29b8, 0x00497b40),
	.Metropolis = VA_COMPACT_OFFSET(0x004a29b8, 0x00496e90),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x004a29b8, 0x004946a8),
	.CommandCenter = VA_COMPACT_OFFSET(0x004a29b8, 0x00494860),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x004a29b8, 0x004970a0),
	.AquatosSewers = VA_COMPACT_OFFSET(0x004a29b8, 0x004963e0),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x004a29b8, 0x00495d20),
#endif
};

static variableAddressCompact_t vaTextureCall = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x0047817c),
	.Hoven = VA_COMPACT_OFFSET(0x0047817c, 0x00479d3c),
	.OutpostX12 = VA_COMPACT_OFFSET(0x0047817c, 0x00470b3c),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x0047817c, 0x0046e6bc),
	.Metropolis = VA_COMPACT_OFFSET(0x0047817c, 0x0046d9fc),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x0047817c, 0x0046b23c),
	.CommandCenter = VA_COMPACT_OFFSET(0x0047817c, 0x0046bafc),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x0047817c, 0x0046e37c),
	.AquatosSewers = VA_COMPACT_OFFSET(0x0047817c, 0x0046d67c),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x0047817c, 0x0046cffc),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x004763dc),
	.Hoven = VA_COMPACT_OFFSET(0x004763dc, 0x00477edc),
	.OutpostX12 = VA_COMPACT_OFFSET(0x004763dc, 0x0046ed1c),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x004763dc, 0x0046c91c),
	.Metropolis = VA_COMPACT_OFFSET(0x004763dc, 0x0046bc5c),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x004763dc, 0x0046941c),
	.CommandCenter = VA_COMPACT_OFFSET(0x004763dc, 0x00469e9c),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x004763dc, 0x0046c6dc),
	.AquatosSewers = VA_COMPACT_OFFSET(0x004763dc, 0x0046ba1c),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x004763dc, 0x0046b35c),
#endif
};

static variableAddressCompact_t vaClassCount = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x00248440),
	.Hoven = VA_COMPACT_OFFSET(0x00248440, 0x00248640),
	.OutpostX12 = VA_COMPACT_OFFSET(0x00248440, 0x00248540),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x00248440, 0x002483c0),
	.Metropolis = VA_COMPACT_OFFSET(0x00248440, 0x00248440),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x00248440, 0x002483c0),
	.CommandCenter = VA_COMPACT_OFFSET(0x00248440, 0x00247fc0),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x00248440, 0x002480c0),
	.AquatosSewers = VA_COMPACT_OFFSET(0x00248440, 0x002480c0),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x00248440, 0x002480c0),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x002485c0),
	.Hoven = VA_COMPACT_OFFSET(0x002485c0, 0x002487c0),
	.OutpostX12 = VA_COMPACT_OFFSET(0x002485c0, 0x002486c0),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x002485c0, 0x00248540),
	.Metropolis = VA_COMPACT_OFFSET(0x002485c0, 0x002485c0),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x002485c0, 0x00248540),
	.CommandCenter = VA_COMPACT_OFFSET(0x002485c0, 0x00248140),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x002485c0, 0x00248240),
	.AquatosSewers = VA_COMPACT_OFFSET(0x002485c0, 0x00248240),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x002485c0, 0x00248240),
#endif
};

static variableAddressCompact_t vaClassLookup = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x0026e7d0),
	.Hoven = VA_COMPACT_OFFSET(0x0026e7d0, 0x0026e910),
	.OutpostX12 = VA_COMPACT_OFFSET(0x0026e7d0, 0x0026e810),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x0026e7d0, 0x0026e690),
	.Metropolis = VA_COMPACT_OFFSET(0x0026e7d0, 0x0026e6d0),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x0026e7d0, 0x0026e690),
	.CommandCenter = VA_COMPACT_OFFSET(0x0026e7d0, 0x0027f250),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x0026e7d0, 0x0027f390),
	.AquatosSewers = VA_COMPACT_OFFSET(0x0026e7d0, 0x0027f3d0),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x0026e7d0, 0x0027f350),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x0026e950),
	.Hoven = VA_COMPACT_OFFSET(0x0026e950, 0x0026ea90),
	.OutpostX12 = VA_COMPACT_OFFSET(0x0026e950, 0x0026e990),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x0026e950, 0x0026e810),
	.Metropolis = VA_COMPACT_OFFSET(0x0026e950, 0x0026e850),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x0026e950, 0x0026e810),
	.CommandCenter = VA_COMPACT_OFFSET(0x0026e950, 0x0027f3d0),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x0026e950, 0x0027f510),
	.AquatosSewers = VA_COMPACT_OFFSET(0x0026e950, 0x0027f550),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x0026e950, 0x0027f4d0),
#endif
};

// Resident multiplayer 989snd client, shared by all level overlays.
#if UYA_PAL
#define BANK_LOAD (0x00193a00)
#define BANK_BUSY (0x00240bc8)
#define SOUND_COMMAND (0x00193f90)
#define SOUND_UNLOAD (0x00193b80)
#define SOUND_STOP (0x00193d98)
#else
#define BANK_LOAD (0x00193af0)
#define BANK_BUSY (0x00240d48)
#define SOUND_COMMAND (0x00194080)
#define SOUND_UNLOAD (0x00193c70)
#define SOUND_STOP (0x00193e88)
#endif

/*
 * NAME : readAsset
 * DESCRIPTION : Read one bounded native asset, including partial hostfs reads.
 * NOTES : Reject truncated files and files larger than the destination.
 * ARGS : loader: services; path: filename; data: destination; size: expected bytes.
 * RETURN : One on success, zero on failure.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int readAsset(const moduleApi_t* loader, const char* path, void* data, int size)
{
	int fd = loader->open(path, 0, 0);
	int offset = 0;
	u8 extra;
	if (fd < 0) {
		loader->print("custom-gadgets: missing %s\n", path);
		return 0;
	}
	while (offset < size) {
		int count = loader->read(fd, (u8*)data + offset, size - offset);
		if (count <= 0 || count > size - offset) {
			loader->close(fd);
			loader->print("custom-gadgets: incomplete %s\n", path);
			return 0;
		}
		offset += count;
	}
	int end = loader->read(fd, &extra, 1);
	loader->close(fd);
	if (end != 0) {
		loader->print("custom-gadgets: unexpected length %s\n", path);
		return 0;
	}
	return 1;
}

/*
 * NAME : validateModel
 * DESCRIPTION : Check the original relative-pointer class header.
 * NOTES : This is a preliminary header check, not runtime relocation.
 * ARGS : bytes: native class data; size: available bytes.
 * RETURN : One if the initial class references are within the file.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int validateModel(const u8* bytes, u32 size)
{
	if (size < 0x48) {
		return 0;
	}
	const u32* words = (const u32*)bytes;
	u32 count = bytes[4] + bytes[5] + bytes[6];
	u32 table = words[0];
	u32 i;
	if (bytes[0x0b] || bytes[0x2c] || bytes[0x2e] || bytes[0x2f]) {
		return 0;
	}
	if ((table & 0x0f) || table < 0x48 || table > size || count > (size - table) / 16) {
		return 0;
	}
	for (i = 4; i <= 10; ++i) {
		if (i != 9 && words[i] && (words[i] >= size || (words[i] & 3))) {
			return 0;
		}
	}
	return 1;
}

/*
 * NAME : modelHash
 * DESCRIPTION : Identify the exact model revision before native relocation.
 * NOTES : The GIF offsets below depend on this layout.
 * ARGS : data, size
 * RETURN : FNV-1a checksum.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
u32 modelHash(const u8* data, int size)
{
	u32 hash = 0x811c9dc5;
	while (size--)
		hash = (hash ^ *data++) * 0x01000193;
	return hash;
}

PartInstance_t* (*part61)(float, float, float, VECTOR, VECTOR, int, u32, int, int, int, int);
static u32 (*uploadLevelTextures)(u32);
static u32** dmaCursor;
static u8* textures[4];
void (*damageDirect)(float, Moby*, Moby*, int, VECTOR, VECTOR);
#define MAX_MATERIALS (16)
static u64* materials[4][MAX_MATERIALS];
static int materialCount[4];
static int textureFrames[4];
void FlushCache(int operation);

/*
 * NAME : uploadImage
 * DESCRIPTION : Append one indexed image or palette to the native VIF1 chain.
 * NOTES : The input resource must remain resident through DMA completion.
 * ARGS : source, block, width, height, format, quadwords
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void uploadImage(const void* source, u32 block, int width, int height, int format, int quadwords)
{
	u32* packet = *dmaCursor;
	for (int i = 0; i < 28; ++i)
		packet[i] = 0;
	packet[0] = 0x10000005;
	packet[3] = 0x50000005;
	packet[4] = 3;
	packet[5] = 0x10000000;
	packet[6] = 0x0e;
	packet[9] = block | ((width + 63) / 64 << 16) | (format << 24);
	packet[10] = 0x50;
	packet[12] = width;
	packet[13] = height;
	packet[14] = 0x52;
	packet[18] = 0x53;
	packet[20] = 0x8000 | quadwords;
	packet[21] = 0x08000000;
	packet[24] = 0x30000000 | quadwords;
	packet[25] = (u32)source;
	packet[27] = 0x50000000 | quadwords;
	*dmaCursor = packet + 28;
}

/*
 * NAME : uploadTextures
 * DESCRIPTION : Reserve the front of this frame's moby texture pool.
 * NOTES : 64 blocks for 128x128 PSMT8 and four for the 256-color CLUT.
 * ARGS : base
 * RETURN : End of the native texture allocation.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static u32 uploadTextures(u32 base)
{
	for (int i = 0; i < 4; ++i) {
		if (!textureFrames[i] || !base || (base & 0xff) || base > 0x003ebc00 || !*dmaCursor)
			continue;
		--textureFrames[i];
		u8* texture = textures[i];
		u32 block = base >> 8;
		uploadImage(texture + 0x30, block + 64, 16, 16, 0, 64);
		uploadImage(texture + 0x430, block, 128, 128, 0x13, 1024);
		u64 tex0 = 0x8000000000000000ULL | ((u64)(block + 64) << 37) |
			((u64)1 << 34) | ((u64)7 << 30) | (7 << 26) | (0x13 << 20) | (2 << 14) | block;
		for (int j = 0; j < materialCount[i]; ++j)
			*materials[i][j] = tex0;
		base += 0x4400;
	}
	return uploadLevelTextures(base);
}

/*
 * NAME : installTextureUpload
 * DESCRIPTION : Locate the level's texture allocator and DMA cursor.
 * NOTES : Fall back to the untextured material on incompatible overlays.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void installTextureUpload(void)
{
	damageDirect = (void*)GetAddressImmediate(&vaDamageDirect);
	if (damageDirect && *(u32*)damageDirect != 0x27bdffb0)
		damageDirect = 0;
	part61 = (void*)GetAddressImmediate(&vaParticle61);
	u32* call = (u32*)GetAddressImmediate(&vaTextureCall);
	u32 hook = 0x0c000000 | ((u32)uploadTextures >> 2);
	for (int i = 0; i < 4; ++i)
		textureFrames[i] = 0;
	if (!call || *call == hook || (*call >> 26) != 3 || call[1] != 0x8f848330 ||
		(call[-24] >> 16) != 0x3c02 || (call[-23] >> 16) != 0x8c42)
		return;
	dmaCursor = (u32**)((call[-24] << 16) + (short)call[-23]);
	uploadLevelTextures = (void*)((*call & 0x03ffffff) << 2);
	*call = hook;
	FlushCache(0);
	FlushCache(2);
}

/*
 * NAME : bindTexture
 * DESCRIPTION : Reserve the held model's PIF2 image for this frame.
 * NOTES :
 * ARGS : canvas, texture, material
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void bindTexture(int canvas, u8* texture, u64* material)
{
	textures[canvas] = texture;
	materials[canvas][0] = material;
	materialCount[canvas] = 1;
	textureFrames[canvas] = 2;
}

/*
 * NAME : bindExtraMaterial
 * DESCRIPTION : Share the current texture with another model packet.
 * NOTES :
 * ARGS : canvas, material
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void bindExtraMaterial(int canvas, u64* material)
{
	if (materialCount[canvas] < MAX_MATERIALS)
		materials[canvas][materialCount[canvas]++] = material;
}

/*
 * NAME : canRegisterClass
 * DESCRIPTION : Check class lookup bounds and remaining level capacity.
 * NOTES :
 * ARGS : id, needed
 * RETURN : Nonzero if the requested slot is free.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int canRegisterClass(int id, int needed)
{
	volatile u8* lookup = (void*)GetAddressImmediate(&vaClassLookup);
	volatile int* count = (void*)GetAddressImmediate(&vaClassCount);
	return (u32)id < 0x2000 && lookup && count && *count > 0 &&
		needed > 0 && needed <= 240 - *count && lookup[id] == 0xff;
}

/*
 * NAME : registerModel
 * DESCRIPTION : Register a verified model in an unused native class slot.
 * NOTES :
 * ARGS : id, model, source, size, material
 * RETURN : Success.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int registerModel(int id, u8* model, const u8* source, int size, int material)
{
	u32 address = GetAddressImmediate(&vaRegisterClass);
	volatile u8* lookup = (void*)GetAddressImmediate(&vaClassLookup);
	volatile int* count = (void*)GetAddressImmediate(&vaClassCount);
	u8 remap[16] __attribute__((aligned(16)));
	u32 descriptors[8] __attribute__((aligned(16))) = {0, 0x00010001};
	if (!address || !lookup || !count || *(volatile u32*)address != 0x27bdfff0 ||
		*(volatile u32*)(address + 4) != 0x0080402d ||
		!canRegisterClass(id, 1))
		return 0;
	int first = *count;
	for (int i = 0; i < 16; ++i)
		remap[i] = 0xff;
	for (int i = 0; i < size; ++i)
		model[i] = source[i];
	*(int*)(model + material) = -1;
	((void (*)(void*, void*, u8*, int))address)(model, descriptors + 4, remap, id);
	return *count == first + 1 && lookup[id] == first;
}


static gadgetBank_t* pending;

/*
 * NAME : bankLoaded
 * DESCRIPTION : Complete the outstanding 989snd request.
 * NOTES :
 * ARGS : handle, context
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void bankLoaded(u32 handle, u64 context)
{
	(void)context;
	gadgetBank_t* bank = pending;
	pending = 0;
	if (!handle || handle == 0xffffffff)
		return;
	if (bank && bank->requested)
		bank->handle = handle;
	else
		((void (*)(u32))SOUND_UNLOAD)(handle);
}

/*
 * NAME : requestBank
 * DESCRIPTION : Serialize bank transfers through the resident driver.
 * NOTES :
 * ARGS : bank, api, data
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void requestBank(gadgetBank_t* bank, const moduleApi_t* api, void* data)
{
	if (pending || bank->requested || *(volatile int*)BANK_BUSY ||
		*(volatile u32*)BANK_LOAD != 0x27bdffc0 || *(volatile u32*)(BANK_LOAD + 0xe4) != 0x24050057)
		return;
	typedef int (*loadBank_t)(void*, void (*)(u32, u64), u64);
	api->flushCache(0);
	pending = bank;
	bank->requested = 1;
	if (((loadBank_t)BANK_LOAD)(data, bankLoaded, 0) < 0)
		pending = 0;
}

/*
 * NAME : unloadBank
 * DESCRIPTION : Release the weapon's private bank.
 * NOTES :
 * ARGS : bank
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void unloadBank(gadgetBank_t* bank)
{
	bank->requested = 0;
	if (bank->handle)
		((void (*)(u32))SOUND_UNLOAD)(bank->handle);
	bank->handle = 0;
}

/*
 * NAME : stopVoice
 * DESCRIPTION : Stop a persistent effect.
 * NOTES :
 * ARGS : voice
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void stopVoice(int voice)
{
	((void (*)(int))SOUND_STOP)(voice);
}

/*
 * NAME : playEffect
 * DESCRIPTION : Play one program from the private bank.
 * NOTES : Use the driver directly so no shared multiplayer bank slot is replaced.
 * ARGS : bank, effect
 * RETURN : Voice handle or zero.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int playEffect(gadgetBank_t* bank, int effect)
{
	if (!bank->handle)
		return 0;
	int args[] = {bank->handle, effect, 0x300, 0, 0, 0};
	int voice = ((int (*)(int, int, int*))SOUND_COMMAND)(0x11, sizeof(args), args);
	return voice == -1 ? 0 : voice;
}

/*
 * NAME : startModelAnimation
 * DESCRIPTION : Start a sequence embedded in a registered weapon model.
 * NOTES : Hero animations are separate.
 * ARGS : model, sequence
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void startModelAnimation(Moby* model, int sequence)
{
	u32 address = GetAddressImmediate(&vaModelAnimation);
	if (!address || *(u32*)address != 0x27bdffe0 || (u32)sequence >= (u8)model->pClass->seq_cnt)
		return;
	model->modeBits &= ~MOBY_MODE_BIT_NO_UPDATE;
	((void (*)(Moby*, int, int))address)(model, sequence, 0);
}

/*
 * NAME : updateLinkBounds
 * DESCRIPTION : Update chain bounds and hide meshes touching the camera.
 * NOTES :
 * ARGS : link, camera
 * RETURN : Nonzero when visible.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int updateLinkBounds(Moby* link, GameCamera* camera)
{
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
		return 0;
	}
	link->modeBits &= ~MOBY_MODE_BIT_HIDDEN;
	return 1;
}
