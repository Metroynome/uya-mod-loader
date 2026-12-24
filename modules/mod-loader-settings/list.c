#include "list.h"

settingsEntry_t entries[SETTINGS_ROWS];
int entryCount, locked;
const char* labels[8] = {"Off", "Campaign", "Local Play", "Camp + Local", "Online", "Camp + Online",
                         "Local + Online", "All"};
static const char* values[8] = {"disabled", "campaign", "local", "campaign,local", "online",
                                "campaign,online", "local,online", "all"};
static char original[UYA_LIST_BYTES], work[UYA_LIST_BYTES], output[UYA_LIST_BYTES];
static u16 names[SETTINGS_ROWS];

static int same(const char* a, const char* b)
{
	while (*a && *a == *b) {
		++a;
		++b;
	}
	return *a == *b;
}

static char* append(char* dest, const char* src)
{
	while (*src)
		*dest++ = *src++;
	*dest = 0;
	return dest;
}

static int space(char c)
{
	return c == ' ' || c == '\r' || c == '\t';
}

static int readText(const char* path, char* dest)
{
	int fd = loader->open(path, 1, 0), pos = 0;
	if (fd < 0)
		return 0;
	while (pos < UYA_LIST_BYTES) {
		int n = loader->read(fd, dest + pos, UYA_LIST_BYTES - pos);
		if (n < 0 || n > UYA_LIST_BYTES - pos) {
			loader->close(fd);
			return 0;
		}
		if (!n)
			break;
		pos += n;
	}
	if (loader->close(fd) < 0 || !pos || pos >= UYA_LIST_BYTES)
		return 0;
	for (int i = 0; i < pos; ++i)
		if (!dest[i])
			return 0;
	dest[pos] = 0;
	return 1;
}

#ifndef SETTINGS_WRITE
#define SETTINGS_WRITE info->write
#endif

static int writeText(const char* path, const char* data)
{
	int len = 0, pos = 0;
	while (data[len])
		++len;
	int fd = loader->open(path, 0x602, 0666);
	if (fd < 0)
		return 0;
	while (pos < len) {
		int n = SETTINGS_WRITE(fd, data + pos, len - pos);
		if (n <= 0 || n > len - pos)
			break;
		pos += n;
	}
	return loader->close(fd) == 0 && pos == len && readText(path, work) && same(work, data);
}

/* Use the loader's own grammar and region resolution. Keep the original bytes
 * so changes replace just the mode token, including legacy numeric modes. */
const char* loadList(void)
{
	entryCount = 0;
	locked = -1;
	if (!info || !info->listPath)
		return "Update the loader first.";
	if (!readText(info->listPath, original))
		return "Cannot read modules.txt.";
	append(work, original);
	char* line = work;
	while (*line) {
		char filename[112], *name, *next = line;
		u32 modes;
		while (*next && *next != '\n')
			++next;
		if (*next)
			*next++ = 0;
		int parsed = info->parse(line, &name, &modes);
		line = next;
		if (!parsed)
			continue;
		if (parsed < 0)
			return "Invalid modules.txt line.";
		int region = info->resolve(name, filename);
		if (!region)
			continue;
		if (region < 0 || entryCount == SETTINGS_ROWS)
			return "Check names or list length.";
		int n = 0;
		while (filename[n] != '.')
			++n;
		filename[n] = 0;
		if (same(filename, "mod-loader-settings")) {
			if (locked >= 0 || !modes)
				return "Check Settings entry.";
			locked = entryCount;
		}
		settingsEntry_t* e = &entries[entryCount];
		names[entryCount++] = name - work;
		if (n >= (int)sizeof(e->name))
			n = sizeof(e->name) - 1;
		for (int i = 0; i < n; ++i)
			e->name[i] = filename[i];
		e->name[n] = 0;
		char* start = name;
		while (*start)
			++start;
		++start;
		while (space(*start))
			++start;
		char* end = start;
		while (*end && *end != '#' && *end != '/')
			++end;
		while (end > start && space(end[-1]))
			--end;
		e->start = start - work;
		e->end = end - work;
		e->selected = e->original = modes <= 3 ? ((modes & 1) | ((modes & 2) ? 6 : 0)) : modes & 7;
		e->previous = e->selected;
		e->supported = 0;
		e->memory = 0;
	}
	return locked < 0 ? "Settings entry is missing." : 0;
}

/* Read one header per update, even for disabled mods. */
void inspectEntry(int index)
{
	settingsEntry_t* e = &entries[index];
	char path[144], filename[112];
	moduleHeader_t h;
	if (info->resolve(work + names[index], filename) != 1)
		return;
	append(append(append(path, info->root), "/mods/"), filename);
	int fd = loader->open(path, 1, 0);
	if (fd < 0)
		return;
	int pos = 0;
	while (pos < (int)sizeof(h)) {
		int n = loader->read(fd, (u8*)&h + pos, sizeof(h) - pos);
		if (n <= 0 || n > (int)sizeof(h) - pos)
			break;
		pos += n;
	}
	if (loader->close(fd) < 0 || pos != sizeof(h) || h.magic != UYA_MODULE_MAGIC ||
	    h.version != UYA_MODULE_VERSION || (h.region && h.region != loader->region) ||
	    !h.memorySize || h.memorySize > 0x08000000 || h.imageSize > h.memorySize)
		return;
	if ((h.modes & UYA_REQUIRE_EXTRA_RAM) && info->capacity <= 0x00100000)
		return;
	e->memory = (h.memorySize + 63) & ~(u32)63;
	e->supported = ((h.modes & 1) | ((h.modes & 2) ? 6 : 0)) & info->contexts;
	if (same(e->name, "maploader") || same(e->name, "custom-gadgets"))
		e->supported &= UYA_CONTEXT_LOCAL;
	if (same(e->name, "forge") || same(e->name, "bios-warning"))
		e->supported &= ~UYA_CONTEXT_ONLINE;
}

const char* changeEntry(int index, int direction)
{
	settingsEntry_t* e = &entries[index];
	if (index == locked)
		return "Settings stays enabled.";
	if (!e->supported && !e->selected)
		return "Missing or incompatible mod.";
	if (direction) {
		int mask = e->selected;
		do {
			mask = (mask + direction + 8) % 8;
		} while (mask & ~e->supported);
		e->selected = mask;
	} else if (e->selected) {
		e->previous = e->selected;
		e->selected = 0;
	} else {
		e->selected = e->previous & e->supported;
		if (!e->selected)
			e->selected = (e->supported & 3) ? (e->supported & 3) : e->supported;
	}
	return 0;
}

int listChanged(void)
{
	for (int i = 0; i < entryCount; ++i)
		if (entries[i].selected != entries[i].original)
			return 1;
	return 0;
}

const char* saveList(void)
{
	char backup[64];
	int pos = 0, src = 0, count = 0;
	u32 used = 0;
	if (locked < 0 || entries[locked].selected != entries[locked].original)
		return "Settings must stay enabled.";
	for (int i = 0; i < entryCount; ++i) {
		settingsEntry_t* e = &entries[i];
		if (e->memory && (e->selected & info->contexts)) {
			if (++count > UYA_MODULE_LIMIT)
				return "Only eight mods can load.";
			if (e->memory > info->capacity - used)
				return "Not enough module memory.";
			used += e->memory;
		}
		if (e->selected == e->original)
			continue;
		while (src < e->start && pos < UYA_LIST_BYTES - 1)
			output[pos++] = original[src++];
		const char* v = values[e->selected];
		while (*v && pos < UYA_LIST_BYTES - 1)
			output[pos++] = *v++;
		if (*v)
			return "Module list too long.";
		src = e->end;
	}
	while (original[src] && pos < UYA_LIST_BYTES - 1)
		output[pos++] = original[src++];
	if (original[src])
		return "Module list too long.";
	output[pos] = 0;
	if (!readText(info->listPath, work) || !same(work, original))
		return "File changed. Reopen Settings.";
	append(append(backup, info->listPath), ".bak");
	if (!writeText(backup, original))
		return "Cannot verify list backup.";
	if (!writeText(info->listPath, output))
		return writeText(info->listPath, original) ? "Save failed. Restored list." : "Restore modules.txt.bak.";
	return 0;
}
