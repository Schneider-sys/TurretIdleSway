#pragma once

#include "Features/IdleSway/SwayConfig.h"

class TechnoClass;

// The engine reaches 0x736BDA from two branches: "no target and standing" (0x736BCA) and
// "no target and moving" (0x736BBB, via GetTargetDirection). Both leave EAX pointing at the
// same stack slot, so the branch that just ran is recorded by the two hooks instead.
void MarkStandingBranch() noexcept;
bool ConsumeStandingBranch() noexcept;
void ClearStandingBranch() noexcept;

void ClearSwayState(TechnoClass* pThis);
void SuspendSwayState(TechnoClass* pThis);

// Advances the sway state machine by one logic frame.
// Returns true while the plugin owns the facing (the engine's recentering must be skipped);
// returns false when the unit/building is not eligible and the engine has to run normally.
// When usePrimary is true the building turret (PrimaryFacing) is driven; otherwise the unit
// turret (SecondaryFacing).
bool AdvanceSway(TechnoClass* pThis, short currentRaw, const SwayConfig& config,
	const char* typeId, bool usePrimary = false);
