/* UYA disc transitions use the same LoadExecPS2 tail as the DL card path. */
#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <iopcontrol.h>

#define WORD(a) (*(volatile u32*)(a))
#define JUMP(a) (0x08000000 | ((u32)(a) >> 2))
#define CAMPAIGN_SYNC (0x0012c908)
#define MULTIPLAYER_SYNC (0x00139e08)
#define CAMPAIGN_EXEC (0x00124f18)
#define MULTIPLAYER_EXEC (0x0012d358)
#if UYA_MODULE_REGION == 2
#define DISC_PATH "cdrom0:\\SCES_524.56;1"
#elif UYA_MODULE_REGION == 3
#define DISC_PATH "cdrom0:\\SCPS_150.84;1"
#else
#define DISC_PATH "cdrom0:\\SCUS_973.53;1"
#endif

extern void campaignEntry(void);
extern void multiplayerEntry(void);
extern void discEntry(void);
extern u32 discResidentEnd(void);
extern u8 discRestore[], discRestoreEnd[];

static int matchesPath(const char* path, const char* expected)
{
	while (*expected) {
		if (*path++ != *expected++)
			return 0;
	}
	return !*path || (*path == ' ' && !path[1]);
}

static void discSwitch(const char* path, int argc, char** argv)
{
	t_ExecData elf;
	const char* target = 0;
	if (path && matchesPath(path, DISC_PATH))
		target = DISC_PATH;
#if UYA_MODULE_REGION != 3
	else if (path && matchesPath(path, "cdrom0:\\I5BOOTN.ELF;1"))
		target = "cdrom0:\\I5BOOTN.ELF;1";
#endif
	if (!target)
		goto retail;

	SifInitRpc(0);
	if (!SifIopReset("", 0))
		goto retail;
	int retries = 10000000;
	while (!SifIopSync()) {
		if (!--retries)
			goto retail;
	}
	SifExitRpc();
	SifInitRpc(0);
	int result = SifLoadElf(target, &elf);
	SifLoadFileExit();
	SifExitRpc();
	if (result < 0 || elf.epc != 0x00800008 || WORD(0x00800128) != 0x0c200122 ||
	    WORD(0x00800134) != 0x00400008 || WORD(0x00800138))
		goto retail;

	WORD(0x00800134) = JUMP(discEntry);
	FlushCache(0);
	FlushCache(2);
	_ExecPS2((void*)elf.epc, (void*)elf.gp, argc, argv);
retail:
	_LoadExecPS2(path, argc, argv);
}

void discAttach(void)
{
	int mp = WORD(MULTIPLAYER_SYNC + 12) == 0x0c04e55e;
	u32 sync = mp ? MULTIPLAYER_SYNC : CAMPAIGN_SYNC;
	if (WORD(sync) != 0x27bdffe0 || WORD(sync + 4) != 0xffb00000 ||
	    WORD(sync + 8) != 0xffbf0010 || WORD(sync + 12) != (mp ? 0x0c04e55e : 0x0c04b01e))
		return;

	/* The first sync follows SDK initialization, which can clear low RAM. */
	u32 end = discResidentEnd();
	if (end <= 0x000c8000 || end > 0x000ff800 || (end & 15))
		return;
	for (int i = 0; i < discRestoreEnd - discRestore; ++i)
		((u8*)0x00808000)[i] = discRestore[i];
	for (u32 i = 0; i < end - 0x000c8000; i += 4)
		WORD(0x00810000 + i) = WORD(0x000c8000 + i);
	WORD(0x00807ff0) = sync;
	WORD(0x00807ff4) = end;
	WORD(0x00807ff8) = JUMP(mp ? multiplayerEntry : campaignEntry);
	WORD(sync) = JUMP(0x00808000);
	WORD(sync + 4) = 0;
	FlushCache(0);
	FlushCache(2);
}

/* Only install the second hook once the resident copy is known to run. */
void discPrepareSwitch(int mp)
{
	u32 exec = mp ? MULTIPLAYER_EXEC : CAMPAIGN_EXEC;
	if (WORD(exec) == (mp ? 0x080497a8 : 0x08047a98) && WORD(exec + 4) == 0x27bd0030) {
		WORD(exec) = JUMP(discSwitch);
		FlushCache(0);
		FlushCache(2);
	}
}
