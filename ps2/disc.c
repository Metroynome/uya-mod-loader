/* Disc-only launcher. The regional payload and unpacker must match. */
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <string.h>

#include "unpack.h"
extern u32 payload[];
extern u8 deadlocked[], deadlockedEnd[];

#define RESIDENT ((void*)0x000c8000)
#define WORD(a) (*(volatile u32*)(a))

/* Keep the UYA order in sync with pack.c. Both Japanese DL editions
 * use the direct-load layout shared with the Korean edition. */
static char* discs[] = {
	"cdrom0:\\SCUS_973.53;1", "cdrom0:\\SCES_524.56;1", "cdrom0:\\SCPS_150.84;1",
	"cdrom0:\\SCUS_974.65;1", "cdrom0:\\SCES_532.85;1", "cdrom0:\\SCPS_151.00;1",
	"cdrom0:\\SCPS_150.99;1", "cdrom0:\\SCKA_200.60;1", 0
};

int main(void)
{
	t_ExecData game;
	char* args[] = {0, 0};
	int index;
	SifInitRpc(0);
	for (index = 0; discs[index]; ++index) {
		args[0] = discs[index];
		game.epc = 0;
		if (SifLoadElf(args[0], &game) >= 0 && game.epc)
			break;
	}
	SifLoadFileExit();
	SifExitRpc();
	if (!discs[index])
		return 1;

	int dl = index >= 3;
	int direct = index >= 5;
	volatile u32* tail = (volatile u32*)0x00800134;
	if (direct) {
		if (game.epc != 0x00157488 || WORD(0x00157830) != 0x8ce78578 ||
		    WORD(0x001399e0) != 0x27bdffc0 || WORD(0x001399e4) != 0xffb10010 ||
		    WORD(0x001399e8) != 0xffb00000 || WORD(0x001399ec) != 0x3c110100)
			return 1;
	} else if (game.epc != 0x00800008 || tail[-3] != 0x0c200122 || tail[0] != 0x00400008 || tail[1])
		return 1;

	memset(RESIDENT, 0, 0x00018000);
	if (dl)
		memcpy(RESIDENT, deadlocked, deadlockedEnd - deadlocked);
	else
		unpackLoader(RESIDENT, payload, index);
	FlushCache(0);
	FlushCache(2);
	if (direct)
		((void (*)(void))DL_CAMPAIGN)();
	else
		tail[0] = 0x08000000 | ((dl ? DL_HANDOFF : DISC_ENTRY) >> 2);
	FlushCache(0);
	FlushCache(2);
	return ExecPS2((void*)game.epc, (void*)game.gp, 1, args);
}
