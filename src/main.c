/* UYA module loader. No heap resizing or game allocator patches.
 * Flow: choose the current game's API -> read modules.txt -> validate and
 * load each image -> initialize/update only modules matching the active mode.
 * Memory: discovery at 0x000a0000 (PNACH) or 0x000c8000 (PS2); code, table and state follow. Modules start at
 * the aligned loader end, or at 0x02000000 when expanded EE RAM is available.
 */
#include "module.h"
#include "config.h"
#include "exception.h"
#include "platform.h"
#include "strings.h"
#include "requirements.h"
#include "loaderinfo.h"
#include "reload.h"

#ifndef MODULE_START
#define MODULE_START (((u32)_loader_end + 63) & ~63)
#endif
#ifdef UYA_PS2
#define MODULE_END      (0x000ff800) /* Reserve the cheat-device bootstrap. */
#else
#define MODULE_END      (0x00100000)
#endif
#define EXTRA_RAM_START (0x02000000)
#define EXTRA_RAM_END   (0x08000000)
#define MODULE_LIMIT    (UYA_MODULE_LIMIT)
#define LOADER_MAGIC    (0x554d4c41)
#ifndef STATE
#define STATE (&loaderState)
#endif
#ifndef MODULE_TABLE
#define MODULE_TABLE (&moduleTable)
#endif
#define loaderApi (STATE->api)
#define printf    loaderApi.print
#define fileOpen  loaderApi.open
#define fileRead  loaderApi.read
#define fileClose loaderApi.close
/* Named list values carry a tag so legacy numeric modes retain their ABI. */
#define NAMED_CONTEXTS (0x100)

/* Internal EE layout; function pointers are wider in host test builds. */
typedef struct loadedModule {
	u32 address, size;
	ModuleUpdate update;
	ModuleInit init;
	u32 modes, initialized, contexts, policy, active;
	/* 0x24 */ u32 requirements;
	/* 0x28 */ u32 missing;
	ModuleLifecycle activate, deactivate;
} loadedModule_t;

typedef struct moduleService {
	u32 id, version, owner;
	const void* table;
} moduleService_t;

typedef struct loaderState {
	u32 magic, busy, count, mode, listLoaded, retryTicks, exceptionAttempted, exceptionReserved;
	loadedModule_t modules[MODULE_LIMIT];
	moduleApi_t api;
	int configBusy;
	u32 currentModule; /* index + 1; zero outside callbacks */
	moduleService_t services[8];
	u32 poolStart, poolEnd;
	/* 0x294 */ moduleReloadGuard_t guards[MODULE_LIMIT];
	/* 0x2b4 */ u32 reloadable;
	/* 0x2b8 */ u32 requested;
	/* 0x2bc */ u32 progress;
	/* 0x2c0 */ u32 total;
	/* 0x2c4 */ u32 delay;
	/* 0x2c8 */ u32 failed;
	/* 0x2cc */ u32 offsets[MODULE_LIMIT];
	/* 0x2ec */ u32 modes[MODULE_LIMIT];
	/* 0x30c */ char list[UYA_LIST_BYTES];
	/* 0xb0c */ loaderInfo_t info;
	/* 0xb34 */ int (*rawOpen)(const char*, int, u16);
	/* 0xb38 */ int usb;
	/* 0xb3c */ int opl;
	/* 0xb40 */ int expanded;
	/* 0xb44 */ u32 usbAttempt;
} loaderState_t;

extern u8 _loader_end[];
extern void* GetSyscallHandler(int syscall);

#ifdef _EE
/* Linker-placed after the payload, never overwritten by recurring PNACH writes. */
moduleTable_t moduleTable __attribute__((section(".loader.state")));
typedef char checkLoaderLayout[sizeof(loaderState_t) - 4 == 0xb44 ? 1 : -1];
static loaderState_t loaderState __attribute__((section(".loader.state")));
#endif

const moduleApi_t* moduleConfigApi(void)
{
	return &STATE->api;
}

/* Choose once per boot. Never probe unavailable RAM or move live modules.
 * PCSX2 reports expanded RAM through the normal GetMemorySize syscall.
 */
static void selectModulePool(u32 memorySize)
{
	STATE->poolStart = MODULE_START;
	STATE->poolEnd = MODULE_END;
	if (memorySize == EXTRA_RAM_END) {
		/* Inspect the handler, never invoke an unsupported BIOS syscall. */
		if (GetSyscallHandler(0x82)) {
			STATE->poolStart = EXTRA_RAM_START;
			STATE->poolEnd = EXTRA_RAM_END;
		} else {
			loaderApi.warnings |= UYA_WARNING_EXTRA_RAM_BIOS;
		}
	}
}

int* moduleConfigBusy(void)
{
	return &STATE->configBusy;
}

static u32 modeContexts(u32 mode)
{
	return (mode & 1 ? UYA_CONTEXT_CAMPAIGN : 0) | (mode & 2 ? (UYA_CONTEXT_LOCAL | UYA_CONTEXT_ONLINE) : 0);
}

static int moduleAllowed(const loadedModule_t* m)
{
#ifdef UYA_PS2
	if (loaderApi.context == UYA_CONTEXT_ONLINE)
		return 0;
#endif
	return !m->missing && (m->modes & STATE->mode) && (m->contexts & m->policy & loaderApi.context);
}

static int setLifecycle(ModuleLifecycle activate, ModuleLifecycle deactivate)
{
	loadedModule_t* m;
	if (!STATE->currentModule)
		return -1;
	m = &STATE->modules[STATE->currentModule - 1];
	m->activate = activate;
	m->deactivate = deactivate;
	return 0;
}

static int restrictContexts(u32 contexts)
{
	if (!STATE->currentModule || (contexts & ~UYA_CONTEXT_ALL))
		return -1;
	STATE->modules[STATE->currentModule - 1].policy = contexts;
	return 0;
}

/* Modules can export APIs without hard-coded addresses or load-order coupling.
 * Services are visible only while their owner's mode is active. */
static int publishService(u32 id, u32 version, const void* table)
{
	u32 i;
	if (!id || !version || !table || !STATE->currentModule)
		return -1;
	for (i = 0; i < 8; ++i) {
		moduleService_t* s = &STATE->services[i];
		if (s->id == id) {
			if (s->owner != STATE->currentModule || s->version != version || s->table != table)
				return -1;
			return 0; /* Idempotent retry by the same publisher. */
		}
	}
	for (i = 0; i < 8; ++i) {
		moduleService_t* s = &STATE->services[i];
		if (!s->id) {
			s->id = id;
			s->version = version;
			s->owner = STATE->currentModule;
			s->table = table;
			return 0;
		}
	}
	return -1;
}

static void allowReload(moduleReloadGuard_t guard)
{
	u32 i = STATE->currentModule;
	if (!i || i > STATE->count || STATE->modules[i - 1].initialized)
		return;
	STATE->guards[i - 1] = guard;
	STATE->reloadable |= 1 << (i - 1);
}

static int requestReload(int submit)
{
	if (!STATE->listLoaded || STATE->configBusy || STATE->progress || !platformReloadMenu(&loaderApi))
		return 0;
	for (u32 i = 0; i < STATE->count; ++i) {
		loadedModule_t* m = &STATE->modules[i];
		if (!m->initialized)
			continue;
		if (!(STATE->reloadable & (1 << i)))
			return 0;
		if (m->active && STATE->guards[i] && !STATE->guards[i]())
			return 0;
	}
	if (submit)
		STATE->requested = 1;
	return 1;
}

static const moduleReload_t reloadService = {allowReload, requestReload};
static const loaderInfo_t* getLoaderInfo(void);
static const void* findService(u32 id, u32 version)
{
	u32 i;
	if (id == UYA_LOADER_INFO_SERVICE && version == 1)
		return getLoaderInfo();
	if (id == UYA_RELOAD_SERVICE && version == 1)
		return &reloadService;

	for (i = 0; i < 8; ++i) {
		moduleService_t* s = &STATE->services[i];
		if (s->id == id && s->version == version && s->owner && moduleAllowed(&STATE->modules[s->owner - 1]))
			return s->table;
	}
	return 0;
}

static int readExact(int fd, void* buffer, u32 size)
{
	u32 done = 0;
	while (done < size) {
		int count = fileRead(fd, (char*)buffer + done, size - done);
		if (count <= 0 || (u32)count > size - done)
			return 0;
		done += count;
	}
	return 1;
}

static int atEnd(int fd)
{
	char extra;
	return fileRead(fd, &extra, 1) == 0;
}

static void syncCode(void)
{
	loaderApi.flushCache(0);
	loaderApi.flushCache(2);
}

#ifndef UYA_PS2
static void installExceptionHandler(void)
{
	u8* memory = (u8*)EXCEPTION_ADDRESS;
	u32 i, hash = 2166136261U;
	int fd, valid;
	u32 address;

	/* Optional and attempted once per boot, before any module initialization.
     * Missing/invalid payloads never prevent normal module loading. */
	if (STATE->exceptionAttempted)
		return;
	STATE->exceptionAttempted = 1;
	if (UYA_LOADER_DISCOVERY_ADDRESS < EXCEPTION_ADDRESS + EXCEPTION_MEMORY_SIZE && MODULE_START > EXCEPTION_ADDRESS)
		return; /* The loader itself must never overlap the fixed handler. */
	fd = fileOpen("host0:uya/mods/debug/exceptionhandler.bin", 1, 0);
	if (fd < 0) {
		printf("loader: optional exception handler unavailable (%d)\n", fd);
		return;
	}
	for (i = 0; i < EXCEPTION_MEMORY_SIZE; ++i) {
		if (memory[i]) {
			STATE->exceptionReserved = 1; /* Preserve existing code/workspace too. */
			printf("loader: exception handler area is occupied\n");
			fileClose(fd);
			return;
		}
	}
	valid = readExact(fd, memory, EXCEPTION_FILE_SIZE) && atEnd(fd);
	if (fileClose(fd) < 0)
		valid = 0;
	for (i = 0; valid && i < EXCEPTION_FILE_SIZE; ++i)
		hash = (hash ^ memory[i]) * 16777619U;
	if (!valid || hash != EXCEPTION_HASH) {
		memset(memory, 0, EXCEPTION_MEMORY_SIZE);
		printf("loader: rejected exception handler (size/read/hash)\n");
		return;
	}
	syncCode();
	printf("loader: installing exception handler at %08x\n", EXCEPTION_ADDRESS);
	STATE->exceptionReserved = 1;
	EXCEPTION_INSTALL();
	syncCode();
	printf("loader: exception handler installed\n");
}

#endif
static int validPath(const char* path)
{
	const char* start = path;
	if (!*path)
		return 0;
	for (;;) {
		if (*path == ':' || *path == '\\')
			return 0;
		if (!*path || *path == '/') {
			int length = path - start;
			if (!length || (length == 1 && start[0] == '.') || (length == 2 && start[0] == '.' && start[1] == '.'))
				return 0;
			if (!*path)
				return 1;
			start = path + 1;
		}
		++path;
	}
}

static int validEntry(u32 offset, u32 size)
{
	return offset == UYA_MODULE_NO_ENTRY || (!(offset & 3) && offset >= sizeof(moduleDiscovery_t) && offset < size);
}

/* A small monotonic allocator: slots are reclaimed together on reload.
 * Failed loads never consume space. No game heap edits or per-module addresses. */
static u32 nextModuleAddress(u32 size)
{
	u32 address = STATE->poolStart;
	if (STATE->count)
		address = (STATE->modules[STATE->count - 1].address + STATE->modules[STATE->count - 1].size + 63U) & ~63U;
	/* Keep each module contiguous. A module crossing the handler starts after
	 * its workspace; absent/rejected handlers leave the whole pool available. */
	if (STATE->exceptionReserved && address < EXCEPTION_ADDRESS + EXCEPTION_MEMORY_SIZE &&
	    (address >= EXCEPTION_ADDRESS || size > EXCEPTION_ADDRESS - address))
		address = EXCEPTION_ADDRESS + EXCEPTION_MEMORY_SIZE;
	return address;
}

#ifdef UYA_DISC_BOOT
void discPrepareSwitch(int mp);

u32 discResidentEnd(void)
{
	if (STATE->magic == LOADER_MAGIC && STATE->poolStart == MODULE_START)
		return nextModuleAddress(1);
	return MODULE_START;
}
#endif

static int validHeader(const moduleHeader_t* h)
{
	return h->magic == UYA_MODULE_MAGIC && h->version == UYA_MODULE_VERSION &&
	       (!h->region || h->region == UYA_MODULE_REGION) && h->address == 0x000f0000 && (h->modes & UYA_MODE_BOTH) &&
	       !(h->modes & ~(UYA_MODE_BOTH | UYA_REQUIRE_ALL)) && h->imageSize >= sizeof(moduleDiscovery_t) && !(h->imageSize & 3) &&
	       h->imageSize <= h->memorySize &&
	       h->relocationCount <= (h->imageSize - sizeof(moduleDiscovery_t)) / 4 &&
	       validEntry(h->initOffset, h->imageSize) && validEntry(h->updateOffset, h->imageSize);
}

/* The build preserves only references into the module. Game addresses stay
 * absolute. Read records incrementally so relocation metadata needs no heap. */
static int relocateModule(int fd, const moduleHeader_t* h, u32 address)
{
	u32 i, previous = 0;
	moduleDiscovery_t* discovery = (void*)address;
	u32 exports = discovery->exports;
	if (discovery->magic != UYA_MODULE_DISCOVERY_MAGIC || discovery->version != UYA_DISCOVERY_VERSION ||
	    discovery->size != sizeof(*discovery))
		return 0;
	if (exports &&
	    ((exports & 3) || exports < h->address + sizeof(*discovery) || exports - h->address > h->memorySize - 4))
		return 0;
	for (i = 0; i < h->relocationCount; ++i) {
		moduleRelocation_t r;
		u32 *word, value;
		if (!readExact(fd, &r, sizeof(r)) || (r.offset & 3) || r.offset < sizeof(moduleDiscovery_t) ||
		    r.offset >= h->imageSize || (i && r.offset <= previous))
			return 0;
		previous = r.offset;
		word = (u32*)(address + r.offset);
		value = address + r.value;
		switch (r.type) {
			case 2:
				*word = value;
				break; /* R_MIPS_32 */
			case 4:
				*word = (*word & 0xfc000000U) | ((value >> 2) & 0x03ffffffU);
				break;
			case 5:
				*word = (*word & 0xffff0000U) | (((value + 0x8000U) >> 16) & 0xffffU);
				break;
			case 6:
				*word = (*word & 0xffff0000U) | (value & 0xffffU);
				break;
			default:
				return 0;
		}
	}
	if (!atEnd(fd))
		return 0;
	/* Linker LONG() has no ELF relocation record; all C exports use normal ones. */
	discovery->exports = exports ? address + (exports - h->address) : 0;
	return 1;
}

static int sameText(const char* a, const char* b)
{
	while (*a && *a == *b) {
		++a;
		++b;
	}
	return *a == *b;
}

static int endsWith(const char* text, const char* suffix)
{
	u32 n = strlen(text), m = strlen(suffix);
	return n >= m && sameText(text + n - m, suffix);
}

/* Accept name[.region][.bin]. Return 0 for another explicit region, -1 for
 * invalid input, or 1 with a canonical filename. Legacy modules/ is optional.
 * No arbitrary directories: all module images now live directly in mods/. */
static int resolveModuleName(const char* name, char* filename)
{
	char base[112];
	const char* region = UYA_REGION_NAME;
	u32 i;
	if (strlen(name) > 96)
		return -1;
	if (name[0] == 'm' && strlen(name) >= 8) {
		const char* prefix = "modules/";
		for (i = 0; i < 8 && name[i] == prefix[i]; ++i) {
		}
		if (i == 8)
			name += 8;
	}
	strcpy(base, name);
	if (endsWith(base, ".bin"))
		base[strlen(base) - 4] = 0;
	if (endsWith(base, ".ntscu"))
		region = "ntscu";
	else if (endsWith(base, ".pal"))
		region = "pal";
	else if (endsWith(base, ".ntscj"))
		region = "ntscj";
	else
		region = 0;
	if (region)
		base[strlen(base) - strlen(region) - 1] = 0;
	if (base[0] < 'a' || base[0] > 'z')
		return -1;
	for (i = 0; base[i]; ++i) {
		char c = base[i];
		if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_'))
			return -1;
	}
	if (region && !sameText(region, UYA_REGION_NAME))
		return 0;
	strcpy(filename, base);
	strcat(filename, "." UYA_REGION_NAME ".bin");
	return 1;
}

/* Allocate, read, relocate, then publish. BSS is zeroed before initialization. */
static void loadModule(const char* name, u32 modes, char names[MODULE_LIMIT][112])
{
	char path[128], filename[112];
	u32 i;
	moduleHeader_t header;
	loadedModule_t* module;
	int fd, valid;
	u32 address;

	u32 contexts = (modes & NAMED_CONTEXTS) ? (modes & ~NAMED_CONTEXTS) : modeContexts(modes);
	if (modes & NAMED_CONTEXTS)
		modes = (contexts & 1 ? 1 : 0) | (contexts & 6 ? 2 : 0);
	if (!modes || (modes & ~3U) || (contexts & ~UYA_CONTEXT_ALL))
		return; /* Disabled entries never open a file or reserve memory. */
	valid = resolveModuleName(name, filename);
	if (!valid)
		return; /* Explicit entries for other regions are not errors. */
	if (valid < 0) {
		printf("loader: invalid module name: %s\n", name);
		return;
	}
	/* First successfully loaded, enabled entry wins; aliases cannot run twice. */
	for (i = 0; i < STATE->count; ++i) {
		if (sameText(filename, names ? names[i] : MODULE_TABLE->entries[i].name)) {
			printf("loader: duplicate module skipped: %s\n", name);
			return;
		}
	}
	if (STATE->count >= MODULE_LIMIT) {
		printf("loader: module limit reached: %s\n", name);
		return;
	}
	strcpy(path, "host0:uya/mods/");
	strcat(path, filename);
	fd = fileOpen(path, 1, 0);
	if (fd < 0) {
		printf("loader: open %s failed (%d)\n", path, fd);
		return;
	}
	if (!readExact(fd, &header, sizeof(header)) || !validHeader(&header)) {
		printf("loader: invalid module header/region: %s\n", name);
		fileClose(fd);
		return;
	}
	/* The list may narrow a binary's supported modes, never expand them. */
	if (modes & ~header.modes) {
		printf("loader: requested modes %u exceed supported modes %u: %s\n", modes, header.modes, name);
		fileClose(fd);
		return;
	}
	/* Reject RAM requirements before reserving or writing a large image. */
	if ((header.modes & UYA_REQUIRE_EXTRA_RAM) && STATE->poolStart != EXTRA_RAM_START) {
		moduleRequirementsNotice(filename, header.modes & UYA_REQUIRE_ALL);
		fileClose(fd);
		return;
	}
	address = nextModuleAddress(header.memorySize);
	if (address >= STATE->poolEnd || header.memorySize > STATE->poolEnd - address) {
		printf("loader: no free space: %s\n", name);
		fileClose(fd);
		return;
	}
	memset((void*)address, 0, header.memorySize);
	valid = readExact(fd, (void*)address, header.imageSize) && relocateModule(fd, &header, address);
	if (fileClose(fd) < 0)
		valid = 0;
	if (!valid) {
		memset((void*)address, 0, header.memorySize);
		printf("loader: incomplete image or invalid relocations: %s\n", name);
		return;
	}
	module = &STATE->modules[STATE->count++];
	if (names)
		strcpy(names[STATE->count - 1], filename);
	module->address = address;
	module->size = header.memorySize;
	module->update = 0;
	module->modes = modes;
	module->requirements = header.modes & UYA_REQUIRE_ALL;
	module->missing = 0;
	module->contexts = contexts;
	module->policy = UYA_CONTEXT_ALL;
	module->initialized = 0;
	module->init = header.initOffset == UYA_MODULE_NO_ENTRY ? 0 : (ModuleInit)(address + header.initOffset);
	if (header.updateOffset != UYA_MODULE_NO_ENTRY)
		module->update = (ModuleUpdate)(address + header.updateOffset);
	strcpy(MODULE_TABLE->entries[STATE->count - 1].name, filename);
	MODULE_TABLE->entries[STATE->count - 1].address = address;
	MODULE_TABLE->entries[STATE->count - 1].size = header.memorySize;
	MODULE_TABLE->entries[STATE->count - 1].modes = modes;
	MODULE_TABLE->count = STATE->count;
	syncCode();
	printf("loader: loaded %s at %08x (%u bytes)\n", name, address, header.memorySize);
}

static int isSpace(char c)
{
	return c == ' ' || c == '\t' || c == '\r';
}

/* Grammar: name[.region][.bin] <contexts or legacy digit 0..3> [// comment].
 * Return 0 for a blank/comment line, 1 for an entry, -1 for invalid syntax.
 * Splitting in place keeps memory use small; paths cannot contain whitespace.
 * Full-line # comments remain accepted for existing comment-only lines.
 */
static int parseModuleLine(char* line, char** name, u32* modes)
{
	while (isSpace(*line))
		++line;
	if (!*line || *line == '#' || (line[0] == '/' && line[1] == '/'))
		return 0;
	*name = line;
	while (*line && !isSpace(*line))
		++line;
	if (!*line)
		return -1; /* Never assume a mode for an old bare-path entry. */
	*line++ = 0;
	while (isSpace(*line))
		++line;
	if (*line >= '0' && *line <= '3')
		*modes = *line++ - '0';
	else {
		u32 mask = 0;
		int special = 0;
		for (;;) {
			char *word = line, stop;
			u32 bit;
			while (*line && !isSpace(*line) && *line != ',' && *line != '/')
				++line;
			stop = *line;
			*line = 0;
			if (sameText(word, "campaign"))
				bit = UYA_CONTEXT_CAMPAIGN;
			else if (sameText(word, "local"))
				bit = UYA_CONTEXT_LOCAL;
			else if (sameText(word, "online"))
				bit = UYA_CONTEXT_ONLINE;
			else if (sameText(word, "all")) {
				bit = UYA_CONTEXT_ALL;
				special = 1;
			} else if (sameText(word, "disabled")) {
				bit = 0;
				special = 1;
			} else
				return -1;
			*line = stop;
			if ((mask & bit) || (special && mask))
				return -1;
			mask |= bit;
			while (isSpace(*line))
				++line;
			if (*line != ',')
				break;
			if (special)
				return -1;
			++line;
			while (isSpace(*line))
				++line;
		}
		*modes = mask ? (NAMED_CONTEXTS | mask) : 0;
	}
	while (isSpace(*line))
		++line;
	if (*line && *line != '#' && !(line[0] == '/' && line[1] == '/'))
		return -1;
	return validPath(*name) && strlen(*name) <= 96 ? 1 : -1;
}

/* Redirect only UYA files. Keep the source pinned during a reload. */
static int storageOpen(const char* path, int flags, u16 mode)
{
	char local[256];
	const char* prefix = STATE->usb ? "host0:uya/" : "mass:/uya/";
	int i = 0;
	while (prefix[i] && path[i] == prefix[i])
		++i;
	if (prefix[i])
		return STATE->rawOpen(path, flags, mode);
	if (strlen(path) >= sizeof(local))
		return -1;
	strcpy(local, STATE->usb ? "mass:/uya/" : "host0:uya/");
	strcpy(local + i, path + i);
	return STATE->rawOpen(local, flags, mode);
}

static const loaderInfo_t* getLoaderInfo(void)
{
	loaderInfo_t* info = &STATE->info;
	u32 next = nextModuleAddress(1);
	info->table = MODULE_TABLE;
	info->root = STATE->usb ? "mass:/uya" : "host0:uya";
#ifdef _EE
	info->write = moduleFileWrite;
#endif
	info->platform = STATE->expanded ? "PCSX2 expanded" :
	                 STATE->opl < 0 ? "OPL signature" : STATE->opl ? "PS2 OPL" : STATE->usb ? "PS2 USB" : "PCSX2 32 MB";
	info->capacity = STATE->poolEnd - STATE->poolStart;
	info->available = next < STATE->poolEnd ? STATE->poolEnd - next : 0;
	info->contexts = UYA_MODULE_REGION == 3 ? UYA_CONTEXT_CAMPAIGN : UYA_CONTEXT_ALL;
#ifdef UYA_PS2
	info->contexts &= ~UYA_CONTEXT_ONLINE;
#endif
	info->parse = parseModuleLine;
	info->resolve = resolveModuleName;
	return info;
}

/* Accept LF/CRLF, blank lines and // comments. */
static int readModuleList(char* list, u32 capacity)
{
	u32 size = 0;
	const char* paths[] = {
		"host0:uya/config/modules.txt", "host0:uya/modules.txt",
		"mass:/uya/config/modules.txt", "mass:/uya/modules.txt"
	};
	int fd = -1, count = 0, valid = 1;
	int first = STATE->listLoaded && STATE->usb ? 2 : 0;
	int end = STATE->listLoaded ? first + 2 : 4;
	const char* path = 0;
	for (int i = first; i < end; ++i) {
		path = paths[i];
		fd = STATE->rawOpen(path, 1, 0);
		if (fd >= 0) {
			STATE->usb = i >= 2;
			break;
		}
	}
	if (fd < 0) {
		printf("loader: modules.txt unavailable (%d)\n", fd);
		return 0;
	}
	while (size < capacity - 1) {
		count = fileRead(fd, list + size, capacity - 1 - size);
		if (count < 0 || (u32)count > capacity - 1 - size) {
			valid = 0;
			break;
		}
		if (!count)
			break;
		size += count;
	}
	if (size == capacity - 1 && !atEnd(fd))
		valid = 0;
	if (fileClose(fd) < 0)
		valid = 0;
	if (!valid || memchr(list, 0, size)) {
		printf("loader: modules.txt read failed or exceeds 2047 bytes\n");
		return 0;
	}
	list[size] = 0;
	STATE->info.listPath = path;
	return 1;
}

static int loadModuleList(void)
{
	char* list = STATE->list;
	char *line, *next, *name;
	u32 modes, lineNumber = 0;
	int parsed;
	if (!readModuleList(list, sizeof(STATE->list)))
		return 0;
#ifndef UYA_PS2
	if (!STATE->opl)
		installExceptionHandler();
#endif
	line = list;
	while (*line) {
		next = strchr(line, '\n');
		if (next)
			*next++ = 0;
		++lineNumber;
		parsed = parseModuleLine(line, &name, &modes);
		if (parsed < 0)
			printf("loader: invalid modules.txt line %u (expected path and contexts or 0..3)\n", lineNumber);
		else if (parsed && modes)
			loadModule(name, modes, 0);
		if (!next)
			break;
		line = next;
	}
	return 1;
}

/* Validate the new list before dropping any hooks. The list stays in the
 * resident loader while the module pool is reused one image at a time. */
static int prepareReload(void)
{
	char* line = STATE->list;
	char filename[112];
	u32 available = STATE->poolEnd - STATE->poolStart;
	STATE->total = 0;
	if (!readModuleList(line, sizeof(STATE->list)))
		return 0;
	while (*line) {
		char *next = strchr(line, '\n'), *name;
		u32 modes;
		if (next)
			*next++ = 0;
		int parsed = parseModuleLine(line, &name, &modes);
		if (parsed < 0)
			return 0;
		if (parsed && modes) {
			int valid = resolveModuleName(name, filename);
			if (valid < 0)
				return 0;
			if (valid) {
				u32 i = STATE->total;
				char path[128];
				moduleHeader_t header;
				strcpy(path, "host0:uya/mods/");
				strcat(path, filename);
				int fd = fileOpen(path, 1, 0);
				if (fd < 0)
					return 0;
				int read = readExact(fd, &header, sizeof(header));
				if (fileClose(fd) < 0 || !read || !validHeader(&header))
					return 0;
				if ((header.modes & UYA_REQUIRE_EXTRA_RAM) && STATE->poolStart != EXTRA_RAM_START) {
					if (!next)
						break;
					line = next;
					continue;
				}
				u32 required = (modes & NAMED_CONTEXTS) ? ((modes & 1) | (modes & 6 ? 2 : 0)) : modes;
				if (i >= MODULE_LIMIT || (required & ~header.modes) || header.memorySize > available)
					return 0;
				available = (available - header.memorySize) & ~63;
				STATE->offsets[i] = name - STATE->list;
				STATE->modes[i] = modes;
				++STATE->total;
			}
		}
		if (!next)
			break;
		line = next;
	}
	return 1;
}

static void clearModules(void)
{
	moduleRequirementsShutdown();
	for (u32 i = STATE->count; i; --i) {
		loadedModule_t* m = &STATE->modules[i - 1];
		STATE->currentModule = i;
		if (m->active && m->deactivate)
			m->deactivate();
	}
	STATE->currentModule = 0;
	for (u32 i = 0; i < STATE->count; ++i) {
		loadedModule_t* m = &STATE->modules[i];
		memset((void*)m->address, 0, m->size);
	}
	memset(STATE->modules, 0, sizeof(STATE->modules));
	memset(STATE->services, 0, sizeof(STATE->services));
	memset(STATE->guards, 0, sizeof(STATE->guards));
	STATE->reloadable = STATE->count = MODULE_TABLE->count = 0;
	memset(MODULE_TABLE->entries, 0, sizeof(MODULE_TABLE->entries));
	moduleRequirementsReset(STATE->poolStart == EXTRA_RAM_START);
	syncCode();
}

static int reloadTick(void)
{
	if (!STATE->progress) {
		if (!STATE->requested)
			return 0;
		STATE->requested = 0;
		if (!requestReload(0))
			return 0;
		STATE->failed = !prepareReload();
		if (!STATE->failed)
			clearModules();
		else
			STATE->total = 0;
		STATE->progress = 1;
		STATE->delay = 0;
	} else if (STATE->progress <= STATE->total) {
		u32 i = STATE->progress++ - 1;
		u32 before = STATE->count;
		loadModule(STATE->list + STATE->offsets[i], STATE->modes[i], 0);
		if (STATE->count == before)
			STATE->failed = 1;
	} else if (++STATE->delay >= (STATE->failed ? 120 : 35) || !platformReloadMenu(&loaderApi)) {
		moduleRequirementsShutdown();
		STATE->progress = 0;
		return 0;
	}
	moduleReloadDraw(STATE->progress, STATE->total + 1, STATE->failed);
	return 1;
}

/* Called after the original sync function returns through entry.S.
 * entry.S preserves its return registers. The busy flag prevents recursive
 * entry while file I/O or a module itself waits for the game/IOP.
 */
void loaderTick(u32 layout)
{
	u32 i, mode;
	if (STATE->magic == LOADER_MAGIC && STATE->busy)
		return;
	if (STATE->magic != LOADER_MAGIC) {
		memset(STATE, 0, sizeof(*STATE));
		memset(MODULE_TABLE, 0, sizeof(*MODULE_TABLE));
		MODULE_TABLE->version = 1;
		MODULE_TABLE->entrySize = sizeof(moduleInfo_t);
		MODULE_TABLE->magic = UYA_MODULE_TABLE_MAGIC;
		u32 memorySize = platformMemorySize();
		STATE->expanded = memorySize == EXTRA_RAM_END;
		selectModulePool(memorySize);
		moduleRequirementsReset(STATE->poolStart == EXTRA_RAM_START);
#ifdef _EE
		for (volatile u32* p = (volatile u32*)0x00084000; p < (volatile u32*)0x00096c88; ++p)
			if (p[0] == 0x4d614730 && p[1] == 0x4d616731) {
				const char* disc = UYA_MODULE_REGION == 1 ? "SCUS_973.53" :
				                   UYA_MODULE_REGION == 2 ? "SCES_524.56" : "SCPS_150.84";
				const volatile char* id = (const volatile char*)p + 0x16c;
				u32 start = p[0x164 / 4], end = p[0x168 / 4];
				int j = 0;
				while (j < 11 && id[j] == disc[j])
					++j;
				STATE->opl = j == 11 && start >= 0x00097000 && start < end && !((start | end) & 63) ? 1 : -1;
				break;
			}
#endif
		STATE->magic = LOADER_MAGIC;
	}
	if (!platformReady(layout))
		return;
#ifdef UYA_DISC_BOOT
	discPrepareSwitch(layout == UYA_MODE_MULTIPLAYER);
#endif
	/* Check the level against the resident SDK layout. The campaign main menu
     * (-1) is supported; unrecognized/pre-load states still defer callbacks.
     * The multiplayer lobby (0x27) is a valid multiplayer mode. */
	mode = platformMode(layout);
	if (!mode)
		return;
	STATE->busy = 1;
	STATE->mode = mode;
	platformApi(&loaderApi, mode);
	STATE->rawOpen = loaderApi.open;
	loaderApi.open = storageOpen;
	loaderApi.size = sizeof(loaderApi);
	loaderApi.context = platformContext(mode);
	loaderApi.setLifecycle = setLifecycle;
	loaderApi.restrictContexts = restrictContexts;
	loaderApi.publishService = publishService;
	loaderApi.findService = findService;
	loaderApi.loadConfig = moduleConfigLoad;
	loaderApi.saveConfig = moduleConfigSave;
#ifdef UYA_PS2
	/* The game may restart the IOP when changing cores. */
	if (STATE->usbAttempt != mode && (!STATE->listLoaded || STATE->usb)) {
		extern int startUsbDriver(u32 mode);
		int fd = fileOpen("host0:uya/config/modules.txt", 1, 0);
		if (fd < 0)
			fd = fileOpen("host0:uya/modules.txt", 1, 0);
		if (fd < 0)
			fd = STATE->rawOpen("mass:/uya/config/modules.txt", 1, 0);
		if (fd < 0)
			fd = STATE->rawOpen("mass:/uya/modules.txt", 1, 0);
		if (fd >= 0)
			fileClose(fd);
		else if (loaderApi.context != UYA_CONTEXT_ONLINE) {
			startUsbDriver(mode);
			STATE->retryTicks = 60;
		}
		STATE->usbAttempt = mode;
	}
#endif
	if (reloadTick()) {
		STATE->busy = 0;
		return;
	}
	if (!STATE->listLoaded && !STATE->retryTicks) {
		printf("loader: starting region %u, mode %u\n", loaderApi.region, mode);
		printf("loader: module pool %08x-%08x\n", STATE->poolStart, STATE->poolEnd - 1);
		if (loaderApi.warnings & UYA_WARNING_EXTRA_RAM_BIOS)
			printf("loader: incompatible BIOS for expanded RAM. Disable 128 MiB RAM or select a newer BIOS and "
			       "restart; ELF switching can still crash with modules in normal RAM.\n");
		STATE->listLoaded = loadModuleList();
		STATE->retryTicks = 300;
	}
	if (STATE->retryTicks)
		--STATE->retryTicks;
	/* Clean up all departing modules before any newly active module runs. */
	for (i = STATE->count; i > 0; --i) {
		loadedModule_t* m = &STATE->modules[i - 1];
		if (m->active && !moduleAllowed(m)) {
			STATE->currentModule = i;
			if (m->deactivate)
				m->deactivate();
			m->active = 0;
		}
	}
	for (i = 0; i < STATE->count; ++i) {
		loadedModule_t* module = &STATE->modules[i];
		if (!(module->modes & STATE->mode) || !(module->contexts & module->policy & loaderApi.context))
			continue;
		module->missing = moduleRequirementsMissing(module->requirements);
		if (module->missing) {
			moduleRequirementsNotice(MODULE_TABLE->entries[i].name, module->requirements);
			if (module->active) {
				STATE->currentModule = i + 1;
				if (module->deactivate)
					module->deactivate();
				module->active = 0;
			}
		}
		if (!moduleAllowed(module))
			continue;
		STATE->currentModule = i + 1;
		if (!module->initialized) {
			int result = module->init ? module->init(&loaderApi) : 0;
			module->initialized = 1;
			if (result < 0) {
				printf("loader: init failed (%d) at %08x\n", result, module->address);
				u32 j;
				for (j = 0; j < 8; ++j)
					if (STATE->services[j].owner == i + 1)
						memset(&STATE->services[j], 0, sizeof(moduleService_t));
				if (module->deactivate)
					module->deactivate();
				module->policy = 0;
				module->update = 0; /* Keep its memory reserved after failure. */
			}
			syncCode();
			if (result >= 0 && !moduleAllowed(module) && module->deactivate)
				module->deactivate();
		}
		if (!moduleAllowed(module))
			continue;
		if (!module->active) {
			module->active = 1;
			if (module->activate)
				module->activate();
		}
		if (moduleAllowed(module) && module->update)
			module->update();
		if (module->active && !moduleAllowed(module)) {
			if (module->deactivate)
				module->deactivate();
			module->active = 0;
		}
	}
	STATE->currentModule = 0;
	moduleRequirementsTick();
	STATE->busy = 0;
}
