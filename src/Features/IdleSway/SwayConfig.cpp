#include "Features/IdleSway/SwayConfig.h"

#include <CCINIClass.h>

#include <cstdlib>
#include <map>
#include <string>

#include "Core/DiagnosticLog.h"
#include "Core/IniReader.h"
#include "Core/TextUtil.h"

namespace
{
	std::map<std::string, SwayConfig> g_swayConfigs;

	// Kratos TurretSpin wins: a unit with a non-zero TurretSpin.Speed, or TurretSpin referenced
	// from AttachEffectTypes, is left to Kratos and never touched by this plugin.
	bool IsKratosTurretSpinEnabled(CCINIClass* pINI, const char* typeId)
	{
		char buffer[512] = {};
		if (IniReader::ReadString(pINI, typeId, "TurretSpin.Speed", buffer, sizeof(buffer)) &&
			std::atof(buffer) != 0.0)
		{
			return true;
		}

		buffer[0] = 0;
		if (IniReader::ReadString(pINI, typeId, "AttachEffectTypes", buffer, sizeof(buffer)) &&
			TextUtil::ContainsIgnoreCase(buffer, "TurretSpin"))
		{
			return true;
		}

		return false;
	}

	SwayConfig LoadSwayConfig(CCINIClass* pINI, const char* typeId)
	{
		SwayConfig config;
		if (!pINI)
			return config;

		// Enable switch: type section overrides [General]; absent in both = disabled.
		char switchValue[16] = {};
		IniReader::ReadWithGeneralFallback(pINI, typeId, "IdleTurretSway", "", switchValue, sizeof(switchValue));
		config.enabled = IniReader::ParseBool(switchValue);

		char buffer[1024] = {};
		IniReader::ReadWithGeneralFallback(pINI, typeId, "TurretTurnRate", "360", buffer, sizeof(buffer));
		config.turnRateDegPerSec = std::atof(buffer);
		IniReader::ReadWithGeneralFallback(pINI, typeId, "MinIdleScanTime", "1.0", buffer, sizeof(buffer));
		config.minWaitSec = IniReader::ParseSeconds(buffer);
		IniReader::ReadWithGeneralFallback(pINI, typeId, "MaxIdleScanTime", "5.0", buffer, sizeof(buffer));
		config.maxWaitSec = IniReader::ParseSeconds(buffer);
		IniReader::ReadWithGeneralFallback(pINI, typeId, "MinIdleScanAngle", "-90.0", buffer, sizeof(buffer));
		config.minAngleDeg = std::atof(buffer);
		IniReader::ReadWithGeneralFallback(pINI, typeId, "MaxIdleScanAngle", "90.0", buffer, sizeof(buffer));
		config.maxAngleDeg = std::atof(buffer);
		IniReader::ReadWithGeneralFallback(pINI, typeId, "IdleScanDelay", "0", buffer, sizeof(buffer));
		config.idleDelaySec = IniReader::ParseSeconds(buffer);

		char reference[32] = {};
		IniReader::ReadWithGeneralFallback(pINI, typeId, "IdleScanAngleReference", "Unit", reference, sizeof(reference));
		config.referenceUnit =
			TextUtil::EqualsIgnoreCase(reference, "Unit") ||
			TextUtil::EqualsIgnoreCase(reference, "UnitDir") ||
			TextUtil::EqualsIgnoreCase(reference, "Body");

		if (config.minWaitSec > config.maxWaitSec)
			std::swap(config.minWaitSec, config.maxWaitSec);
		if (config.minAngleDeg > config.maxAngleDeg)
			std::swap(config.minAngleDeg, config.maxAngleDeg);
		if (config.turnRateDegPerSec <= 0.0)
			config.enabled = false;
		if (config.enabled && config.maxAngleDeg <= config.minAngleDeg && config.maxAngleDeg <= 0.0)
			config.enabled = false;

		char buildingSwitch[16] = {};
		IniReader::ReadWithGeneralFallback(pINI, typeId, "BuildingIdleTurretSway", "no", buildingSwitch, sizeof(buildingSwitch));
		config.buildingSway = IniReader::ParseBool(buildingSwitch);

		config.kratosTurretSpin = IsKratosTurretSpinEnabled(pINI, typeId);
		return config;
	}
}

void RegisterSwayConfigFromINI(CCINIClass* pINI, const char* typeId, char typeKind)
{
	if (!pINI || !typeId || !*typeId)
		return;

	const SwayConfig config = LoadSwayConfig(pINI, typeId);
	g_swayConfigs[std::string(typeId)] = config;

	DiagnosticLog::Line(
		"[ini] %c id=%s sway=%d bld=%d turn=%.1f wait=%.2f..%.2f angle=%.0f..%.0f delay=%.2f kratos=%d",
		typeKind, typeId, config.enabled ? 1 : 0, config.buildingSway ? 1 : 0,
		config.turnRateDegPerSec, config.minWaitSec, config.maxWaitSec,
		config.minAngleDeg, config.maxAngleDeg, config.idleDelaySec,
		config.kratosTurretSpin ? 1 : 0);
}

const SwayConfig* FindSwayConfig(const char* typeId)
{
	if (!typeId)
		return nullptr;
	const auto it = g_swayConfigs.find(std::string(typeId));
	if (it == g_swayConfigs.end())
		return nullptr;
	return &it->second;
}
