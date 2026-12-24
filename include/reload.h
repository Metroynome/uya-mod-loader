#ifndef UYA_RELOAD_H
#define UYA_RELOAD_H

#include "module.h"

#define UYA_RELOAD_SERVICE (0x524c4f44)
/* All four shoulders launch the Sly 2 demo at the UYA boot menu. */
#define UYA_RELOAD_COMBO (0x2c80) /* L1 + R1 + Left + Circle */

static inline int moduleReloadPressed(u32 buttons, u32 previous)
{
	return !(buttons & 0x0300) && (buttons & UYA_RELOAD_COMBO) == UYA_RELOAD_COMBO &&
	       (previous & UYA_RELOAD_COMBO) != UYA_RELOAD_COMBO;
}
#define UYA_PROGRESS_COLOR (0x803880af)

typedef int (*moduleReloadGuard_t)(void);

/* EE offsets. Register during init only after providing safe deactivation.
 * A null guard opts in without an additional busy check. */
typedef struct moduleReload {
	/* 0x00 */ void (*allow)(moduleReloadGuard_t guard);
	/* 0x04 */ int (*request)(int submit);
} moduleReload_t;

static inline const moduleReload_t* moduleReloadFind(const moduleApi_t* api)
{
	return api->findService ? api->findService(UYA_RELOAD_SERVICE, 1) : 0;
}
#endif
