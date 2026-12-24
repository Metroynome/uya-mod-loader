#include <kernel.h>
/* Use the game's initialized RPC runtime. Bind private clients so neither
 * the campaign nor multiplayer file service loses its current request. */
#include "module.h"
#include "strings.h"
#include <sifrpc.h>
#include <sifcmd.h>

/* Same LZ stream as DL card-file.S. The decoded driver matches Horizon
 * misc/usbhdfsd.irx. Stream one history window at a time to IOP RAM. */
#define DRIVER_SIZE (36740)
#define WINDOW_SIZE (4096)
extern u8 usbDriver[], usbDriverEnd[];
static u8 window[WINDOW_SIZE] __attribute__((aligned(64)));
static SifRpcClientData_t heap __attribute__((aligned(64)));
static SifRpcClientData_t loadfile __attribute__((aligned(64)));
static u32 packet[128] __attribute__((aligned(64)));
static u32 result[16] __attribute__((aligned(64)));

typedef int (*bindRpc_t)(SifRpcClientData_t*, int, int);
typedef int (*callRpc_t)(SifRpcClientData_t*, int, int, void*, int, void*, int, void*, void*);

int startUsbDriver(u32 mode)
{
	int sp = mode == UYA_MODE_CAMPAIGN;
	bindRpc_t bind = (bindRpc_t)(sp ? 0x00122630 : 0x00129c38);
	callRpc_t call = (callRpc_t)(sp ? 0x00122810 : 0x00129e18);
	void (*writeback)(void*, int) = (void*)(sp ? 0x00121f38 : 0x001293e0);
	int (*transfer)(SifDmaTransfer_t*, int) = (void*)(sp ? 0x0011f1e0 : 0x00126620);
	int (*status)(int) = (void*)(sp ? 0x0011f1c0 : 0x00126600);
	SifDmaTransfer_t dma;
	int ok = 0;
	if (*(volatile u32*)bind != 0x27bdff90 || *(volatile u32*)call != 0x27bdff40 ||
	    *(volatile u32*)writeback != 0x3c19ffff || *(volatile u32*)transfer != 0x24030077 ||
	    *(volatile u32*)status != 0x24030076)
		return 0;
	memset(&heap, 0, sizeof(heap));
	memset(&loadfile, 0, sizeof(loadfile));
	if (bind(&heap, 0x80000003, 0) < 0 || !heap.server ||
	    bind(&loadfile, 0x80000006, 0) < 0 || !loadfile.server)
		return 0;
	const u8* src = usbDriver;
	u32 pos = 0, distance = 0, remaining = 0, flags = 0, bits = 0;
	packet[0] = (DRIVER_SIZE + 15) & ~15;
	if (call(&heap, 1, 0, packet, 4, result, 4, 0, 0) < 0 || !result[0])
		return 0;
	u32 remote = result[0];
	dma.src = window;
	dma.attr = 0;
	while (pos < DRIVER_SIZE) {
		u32 start = pos;
		while (pos < DRIVER_SIZE && pos - start < WINDOW_SIZE) {
			if (!remaining) {
				if (!bits) {
					if (src >= usbDriverEnd)
						goto done;
					flags = *src++;
					bits = 8;
				}
				if (src >= usbDriverEnd)
					goto done;
				if (flags & 1) {
					if (usbDriverEnd - src < 2)
						goto done;
					u32 word = src[0] | (src[1] << 8);
					src += 2;
					distance = (word & 4095) + 1;
					remaining = (word >> 12) + 3;
					if (distance > pos || remaining > DRIVER_SIZE - pos)
						goto done;
				}
				flags >>= 1;
				--bits;
			}
			if (remaining) {
				window[pos % WINDOW_SIZE] = window[(pos - distance) % WINDOW_SIZE];
				--remaining;
			} else
				window[pos % WINDOW_SIZE] = *src++;
			++pos;
		}
		if (!start && *(u32*)window != 0x464c457f)
			goto done;
		dma.dest = (void*)(remote + start);
		dma.size = (pos - start + 15) & ~15;
		writeback(dma.src, dma.size);
		int id = transfer(&dma, 1);
		if (id <= 0)
			goto done;
		for (int n = 0; status(id) >= 0; ++n)
			if (n == 1000000)
				return 0;
	}
	if (src != usbDriverEnd)
		goto done;
	memset(packet, 0, sizeof(packet));
	packet[0] = remote;
	ok = call(&loadfile, 6, 0, packet, sizeof(packet), result, 8, 0, 0) >= 0 &&
	     (int)result[0] >= 0 && (int)result[1] >= 0;
done:
	packet[0] = remote;
	call(&heap, 2, 0, packet, 4, result, 4, 0, 0);
	return ok;
}
