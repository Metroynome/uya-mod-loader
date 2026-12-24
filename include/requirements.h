#ifndef LOADER_REQUIREMENTS_H
#define LOADER_REQUIREMENTS_H

#include "module.h"

void moduleRequirementsReset(int extraRam);
u32 moduleRequirementsMissing(u32 required);
void moduleRequirementsNotice(const char* name, u32 required);
void moduleRequirementsTick(void);

void moduleRequirementsShutdown(void);
void moduleReloadDraw(u32 progress, u32 total, int failed);
#endif
