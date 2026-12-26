#pragma once

#include <Windows.h>

class CCINIClass;

// Effective settings of one type, resolved when its TypeClass::LoadFromINI runs.
struct SwayConfig
{
	bool   enabled = false;
	double turnRateDegPerSec = 360.0;
	double minWaitSec = 1.0;
	double maxWaitSec = 5.0;
	double minAngleDeg = -90.0;
	double maxAngleDeg = 90.0;
	double idleDelaySec = 0.0;       // Frames to wait after becoming idle before the first scan.
	bool   referenceUnit = false;    // false = relative to turret facing (default), true = hull facing.
	bool   kratosTurretSpin = false; // Kratos TurretSpin takes priority; this plugin steps aside.
	bool   buildingSway = false;     // BuildingIdleTurretSway (default no).
};

// Engine hook entry point: reads the configuration for typeId from the CCINIClass that the
// engine already assembled (including Ares [#include] / Phobos [$Include]) and caches it.
void RegisterSwayConfigFromINI(CCINIClass* pINI, const char* typeId, char typeKind);

// Returns nullptr for types whose LoadFromINI has not been seen yet.
const SwayConfig* FindSwayConfig(const char* typeId);
