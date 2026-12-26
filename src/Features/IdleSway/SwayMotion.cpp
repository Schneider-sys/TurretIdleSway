#include "Features/IdleSway/SwayMotion.h"

#include <Windows.h>

#include <Syringe.h>
#include <Helpers/Macro.h>

#include <TechnoClass.h>
#include <FootClass.h>
#include <TechnoTypeClass.h>
#include <ScenarioClass.h>
#include <Dir.h>
#include <Randomizer.h>

#include <map>

#include "Core/DiagnosticLog.h"

namespace
{
	// DirStruct raw units: 65536 = 360 degrees.
	constexpr double RawPerDeg = 65536.0 / 360.0;
	// YR logic frames per second.
	constexpr double FramesPerSec = 15.0;

	struct SwayState
	{
		bool  active = false;
		short targetRaw = 0;   // Current target angle (absolute).
		short baseRaw = 0;     // Fixed base angle in turret-relative mode.
		int   wait = 0;        // Remaining pause frames.
		int   delayLeft = 0;   // Remaining frames of IdleScanDelay.
		short lastRaw = 0;     // Facing written on the previous frame.
	};

	std::map<void*, SwayState> g_states;
	bool g_standingBranch = false;

	int RandInt(int lo, int hi)
	{
		if (hi <= lo)
			return lo;
		return ScenarioClass::Instance->Random.RandomRanged(lo, hi);
	}

	short WrapShort(int value)
	{
		return static_cast<short>((value % 65536 + 65536) % 65536);
	}

	// Turreted, alive, not in limbo, and not an original TurretSpins unit.
	bool CanSway(TechnoClass* pThis)
	{
		if (!pThis || !pThis->IsAlive || pThis->InLimbo)
			return false;
		TechnoTypeClass* type = pThis->GetTechnoType();
		if (!type || !type->Turret)
			return false;
		if (type->TurretSpins)
			return false;
		return true;
	}

	int FramesToRot(double degPerSec)
	{
		// degrees/second -> DirStruct raw units per frame
		const double rawPerFrame = degPerSec * RawPerDeg / FramesPerSec;
		int rot = static_cast<int>(rawPerFrame + 0.5);
		if (rot < 1 && degPerSec > 0.0)
			rot = 1;
		return rot;
	}

	void LogState(const char* typeId, const SwayState& state, short currentRaw)
	{
		static int logTick = 0;
		if (++logTick % 30 != 0)
			return;

		// Normalize diff to +-180 degrees (+-32768 raw) to verify the shortest rotation.
		int diff = (static_cast<int>(state.targetRaw) & 0xFFFF) - (static_cast<int>(currentRaw) & 0xFFFF);
		if (diff > 32767)
			diff -= 65536;
		else if (diff < -32768)
			diff += 65536;

		DiagnosticLog::Line("[%s] cur=%d target=%d diff=%d delay=%d wait=%d active=%d",
			typeId, currentRaw, state.targetRaw, diff, state.delayLeft, state.wait, state.active ? 1 : 0);
	}
}

void MarkStandingBranch() noexcept
{
	g_standingBranch = true;
}

bool ConsumeStandingBranch() noexcept
{
	const bool value = g_standingBranch;
	g_standingBranch = false;
	return value;
}

void ClearStandingBranch() noexcept
{
	g_standingBranch = false;
}

void ClearSwayState(TechnoClass* pThis)
{
	if (pThis)
		g_states.erase(static_cast<void*>(pThis));
}

void SuspendSwayState(TechnoClass* pThis)
{
	const auto it = g_states.find(static_cast<void*>(pThis));
	if (it != g_states.end())
		it->second.active = false;
}

bool AdvanceSway(TechnoClass* pThis, short currentRaw, const SwayConfig& config,
	const char* typeId, bool usePrimary)
{
	if (!pThis)
		return false;

	FacingClass& facing = usePrimary ? pThis->PrimaryFacing : pThis->SecondaryFacing;
	// Units choose hull or turret facing via IdleScanAngleReference; buildings always use the
	// current turret facing (their PrimaryFacing, passed in as currentRaw).
	const short baseNow = (config.referenceUnit && !usePrimary)
		? static_cast<short>(pThis->PrimaryFacing.Current().Raw)
		: static_cast<short>(facing.Current().Raw);

	if (!CanSway(pThis))
	{
		g_states.erase(static_cast<void*>(pThis));
		return false;
	}

	auto it = g_states.find(static_cast<void*>(pThis));
	if (it == g_states.end())
	{
		SwayState initial;
		initial.active = true;
		initial.targetRaw = currentRaw;
		initial.wait = 0;
		initial.baseRaw = baseNow;
		initial.delayLeft = static_cast<int>(config.idleDelaySec * FramesPerSec);
		g_states.emplace(static_cast<void*>(pThis), initial);
		return true;
	}

	SwayState& state = it->second;
	LogState(typeId, state, currentRaw);

	if (!state.active)
	{
		state.active = true;
		state.targetRaw = currentRaw;
		state.wait = 0;
		state.baseRaw = baseNow;
		state.delayLeft = static_cast<int>(config.idleDelaySec * FramesPerSec);
		return true;
	}

	// Delay phase: keep the engine facing until the delay ends, then scan from where it is.
	// Only the timer is decremented here; no "external override" check, which used to keep
	// the sway stuck in the initialize/hand-back loop.
	if (state.delayLeft > 0)
	{
		--state.delayLeft;
		state.targetRaw = currentRaw;
		return true;
	}

	// Shortest rotation: normalize the difference to [-32768, 32767] (about +-180 degrees).
	const int targetRaw = static_cast<int>(state.targetRaw) & 0xFFFF;
	const int curRaw = static_cast<int>(currentRaw) & 0xFFFF;
	int diff = targetRaw - curRaw;
	if (diff > 32767)
		diff -= 65536;
	else if (diff < -32768)
		diff += 65536;

	if (diff == 0)
	{
		--state.wait;
		if (state.wait > 0)
			return true;

		const short baseDir = baseNow;
		const int minRaw = static_cast<int>(config.minAngleDeg * RawPerDeg);
		const int maxRaw = static_cast<int>(config.maxAngleDeg * RawPerDeg);
		state.targetRaw = WrapShort(static_cast<int>(baseDir) + RandInt(minRaw, maxRaw));
		state.wait = RandInt(static_cast<int>(config.minWaitSec * FramesPerSec),
			static_cast<int>(config.maxWaitSec * FramesPerSec));
		return true;
	}

	const int rotStep = FramesToRot(config.turnRateDegPerSec);
	if (rotStep <= 0)
		return true;

	const int step = diff > 0
		? (rotStep < diff ? rotStep : diff)
		: (-rotStep > diff ? -rotStep : diff);
	const short next = WrapShort(static_cast<int>(currentRaw) + step);
	facing.SetCurrent(DirStruct(static_cast<short>(next)));
	return true;
}
