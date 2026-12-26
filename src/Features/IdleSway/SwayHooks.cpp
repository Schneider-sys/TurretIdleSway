// TurretIdleSway — Syringe hooks.
//
// Unit turret idle scan (UnitClass::Rotation / TechnoClass::Rotation logic):
//   0x736BBB  "no target and moving"  (shared with Kratos): clear state, clear branch marker, return 0
//   0x736BCA  "no target and standing" (shared with Kratos): mark branch, return 0
//   0x736BDA  merged point, original = SecondaryFacing.SetDesired(PrimaryFacing.Current())
//             (shared with nobody): on the standing branch, replace recentering with our sway
// Building idle scan:
//   0x43FE69  BuildingClass::AI (shared with Ares + Phobos): return 0
// TypeClass::LoadFromINI configuration capture:
//   0x52473F / 0x747E90 / 0x41CD82 / 0x464A49: read pINI, return 0

#include <Windows.h>

#include <Syringe.h>
#include <Helpers/Macro.h>

#include <AircraftTypeClass.h>
#include <BuildingClass.h>
#include <BuildingTypeClass.h>
#include <CCINIClass.h>
#include <InfantryTypeClass.h>
#include <TechnoClass.h>
#include <FootClass.h>
#include <UnitClass.h>
#include <TechnoTypeClass.h>
#include <UnitTypeClass.h>
#include <ScenarioClass.h>
#include <Dir.h>

#include "Core/DiagnosticLog.h"
#include "Features/IdleSway/SwayConfig.h"
#include "Features/IdleSway/SwayMotion.h"

// Moving branch: the engine aims the turret at its target. Drop the sway state so that no
// stale target angle survives the move, and clear the branch marker for the next 0x736BDA.
// Always return 0: Kratos shares this address and must still see the hook.
DEFINE_HOOK(0x736BBB, UnitClass_Rotation_IdleSway_ClearOnMoving, 0x5)
{
	GET(TechnoClass*, pThis, ESI);
	ClearStandingBranch();
	ClearSwayState(pThis);
	return 0;
}

// Standing branch. This handler never changes execution flow: Kratos (same address) may skip
// the branch by returning 0x736BE2 from its handler, in which case 0x736BDA is never reached.
DEFINE_HOOK(0x736BCA, UnitClass_Rotation_IdleSway_MarkStandingBranch, 0x5)
{
	MarkStandingBranch();

	static int hookTick = 0;
	if (++hookTick % 300 == 0)
	{
		GET(TechnoClass*, pThis, ESI);
		TechnoTypeClass* type = pThis ? pThis->GetTechnoType() : nullptr;
		DiagnosticLog::Line("[hook] id=%s turret=%d spins=%d limbo=%d alive=%d",
			type ? type->ID : "?", type ? type->Turret : 0, type ? type->TurretSpins : 0,
			pThis ? pThis->InLimbo : 0, pThis ? pThis->IsAlive : 0);
	}
	return 0;
}

// 0x736BDA is reached only from the two branches above. The original instruction sequence
// (8 bytes) writes PrimaryFacing.Current() into SecondaryFacing.DesiredFacing. On the standing
// branch our sway must advance instead and keep its own target, so skip those 8 bytes.
// No other plugin hooks this address, therefore returning 0x736BE2 here is chain-safe.
DEFINE_HOOK(0x736BDA, UnitClass_Rotation_IdleSway_ApplyOnStanding, 0x8)
{
	const bool standing = ConsumeStandingBranch();
	if (!standing)
		return 0;

	GET(TechnoClass*, pThis, ESI);
	if (!pThis)
		return 0;

	const char* typeId = pThis->GetTechnoType()->ID;
	const SwayConfig* config = FindSwayConfig(typeId);
	if (!config || !config->enabled || config->kratosTurretSpin)
		return 0;

	const DirStruct current = pThis->SecondaryFacing.Current();
	if (!AdvanceSway(pThis, current.Raw, *config, typeId, false))
		return 0;

	return 0x736BE2;
}

// Turreted buildings: BuildingIdleTurretSway=yes opts in (default no). The building turret is
// driven by PrimaryFacing. A building with a target is handed back to the engine immediately.
// Always return 0: Ares and Phobos share this address.
DEFINE_HOOK(0x43FE69, BuildingClass_AI_IdleTurretSway, 0xA)
{
	GET(BuildingClass*, pThis, ESI);
	if (!pThis)
		return 0;

	const char* typeId = pThis->GetTechnoType()->ID;
	const SwayConfig* config = FindSwayConfig(typeId);
	if (!config || !config->buildingSway)
		return 0;

	if (pThis->Target != nullptr)
	{
		SuspendSwayState(pThis);
		return 0;
	}

	const DirStruct current = pThis->PrimaryFacing.Current();
	AdvanceSway(pThis, current.Raw, *config, typeId, true);
	return 0;
}

// Configuration source: the CCINIClass the engine passes to TypeClass::LoadFromINI. Ares
// [#include] and Phobos [$Include] are merged into that object by those extensions, so any
// included key is visible here. We never open rules files ourselves.
DEFINE_HOOK(0x52473F, InfantryTypeClass_LoadFromINI_IdleTurretSway, 0x5)
{
	GET(InfantryTypeClass*, pItem, ESI);
	GET_STACK(CCINIClass*, pINI, 0xD0);
	if (pItem)
		RegisterSwayConfigFromINI(pINI, pItem->ID, 'I');
	return 0;
}

DEFINE_HOOK(0x747E90, UnitTypeClass_LoadFromINI_IdleTurretSway, 0x5)
{
	GET(UnitTypeClass*, pItem, ESI);
	GET_STACK(CCINIClass*, pINI, 0x154);
	if (pItem)
		RegisterSwayConfigFromINI(pINI, pItem->ID, 'U');
	return 0;
}

DEFINE_HOOK(0x41CD82, AircraftTypeClass_LoadFromINI_IdleTurretSway, 0x7)
{
	GET(AircraftTypeClass*, pItem, ESI);
	GET_STACK(CCINIClass*, pINI, 0x98);
	if (pItem)
		RegisterSwayConfigFromINI(pINI, pItem->ID, 'A');
	return 0;
}

DEFINE_HOOK(0x464A49, BuildingTypeClass_LoadFromINI_IdleTurretSway, 0xA)
{
	GET(BuildingTypeClass*, pItem, EBP);
	GET_STACK(CCINIClass*, pINI, 0x364);
	if (pItem)
		RegisterSwayConfigFromINI(pINI, pItem->ID, 'B');
	return 0;
}
