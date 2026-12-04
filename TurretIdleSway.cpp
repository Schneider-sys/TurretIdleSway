// TurretIdleSway.cpp
// Syringe 扩展：有炮塔单位空闲时炮塔随机扫视（RA3 TurretAIUpdate 风格）。
//
// 键名与 RA3 TurretAIUpdate 的 XML 字段对齐：
//   TurretTurnRate     炮塔转速，度/秒（RA3 Hammer Tank = 360，Future Tank = 170）
//   MinIdleScanTime    两次扫视间隔下限，秒（RA3 = 1.0）
//   MaxIdleScanTime    两次扫视间隔上限，秒（RA3 = 5.0）
//   MinIdleScanAngle   相对炮塔默认朝向的偏角下限，度（RA3 = 0.0）
//   MaxIdleScanAngle   相对炮塔默认朝向的偏角上限，度（RA3 = 90.0）
//
// 全局默认值写在规则文件 [General] 段，单位微观定义写在单位 ID 段；
// 微观定义：只认单位段 IdleTurretSway=yes；[General] 的该键不再启停。

#include <Windows.h>

#include <Syringe.h>
#include <Helpers/Macro.h>
#include <BuildingClass.h>

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <cstdarg>
#include <map>
#include <string>

#include <TechnoClass.h>
#include <FootClass.h>
#include <UnitClass.h>
#include <TechnoTypeClass.h>
#include <ScenarioClass.h>
#include <Dir.h>
#include <Randomizer.h>

namespace
{
	// 度数 -> DirStruct 原始单位（65536 = 360 度）
	constexpr double RawPerDeg = 65536.0 / 360.0;
	// 游戏逻辑帧率
	constexpr double FramesPerSec = 15.0;

	HINSTANCE g_hInstance = nullptr;
	// 规则文件列表：主规则文件 + 被 [$Include]/[#include] 引入的文件
	char      g_iniFiles[16][MAX_PATH] = {};
	int       g_iniCount = 0;

	// 与 RA3 TurretAIUpdate 默认值一致
	struct Cfg
	{
		bool   enabled = false;
		double turnRateDegPerSec = 360.0;
		double minWaitSec = 1.0;
		double maxWaitSec = 5.0;
		double minAngleDeg = -90.0;
		double maxAngleDeg = 90.0;
		double idleDelaySec = 0.0;      // 进入空闲后延迟多久开始扫视
		bool   referenceUnit = false;   // false=相对炮塔朝向(默认)，true=相对单位朝向
		bool   kratosTurretSpin = false; // 该单位启用了 Kratos TurretSpin（它优先）
		bool   buildingSway = false;     // 建筑：BuildingIdleTurretSway（默认 no）
	};

	struct State
	{
		bool  active = false;
		short targetRaw = 0;   // 当前扫视目标角（绝对朝向）
		short baseRaw = 0;     // 相对炮塔模式下的固定基准角
		int   wait = 0;        // 剩余停顿帧
		int   delayLeft = 0;   // 进入空闲后的延迟剩余帧（IdleScanDelay）
		short lastRaw = 0;     // 上一帧写入的朝向，用于检测引擎改写
	};

	std::map<std::string, Cfg>  g_cfgCache;

	int ReadValue(const char* section, const char* key, char* out, DWORD size)
	{
		for (int i = 0; i < g_iniCount; ++i)
			if (GetPrivateProfileStringA(section, key, "", out, size, g_iniFiles[i]) > 0)
				return 1;
		return 0;
	}

	void ReadParam(const char* unitId, const char* key, const char* def, char* out, DWORD size)
	{
		lstrcpynA(out, def, size);
		if (unitId && ReadValue(unitId, key, out, size))
			return;
		ReadValue("General", key, out, size);
	}

	void AddIniFile(const char* dir, const char* name)
	{
		if (!name || !*name)
			return;
		char full[MAX_PATH];
		lstrcpynA(full, dir, MAX_PATH);
		lstrcatA(full, name);
		if (GetFileAttributesA(full) == INVALID_FILE_ATTRIBUTES)
			return;
		for (int i = 0; i < g_iniCount; ++i)
			if (lstrcmpiA(g_iniFiles[i], full) == 0)
				return;
		if (g_iniCount < 16)
			lstrcpynA(g_iniFiles[g_iniCount++], full, MAX_PATH);
	}

	void AddIncludedRules(const char* mainFile, const char* dir)
	{
		// Ares 的 [$Include] 与 [#include] 段：每行是 key=文件名
		const char* secs[] = { "$Include", "#include" };
		char buf[16384];
		for (const char* sec : secs)
		{
			DWORD n = GetPrivateProfileSectionA(sec, buf, sizeof(buf), mainFile);
			if (n == 0)
				continue;
			for (const char* q = buf; *q; q += std::strlen(q) + 1)
			{
				const char* eq = std::strchr(q, '=');
				const char* val = eq ? eq + 1 : q;
				AddIniFile(dir, val);
			}
		}
	}

	// ---------------- 调试日志 ----------------
	static FILE* g_log = nullptr;
	static int g_logTick = 0;

	static FILE* OpenLog()
	{
		if (g_log) return g_log;
		char path[MAX_PATH];
		DWORD n = GetModuleFileNameA(g_hInstance, path, MAX_PATH);
		if (n == 0) return nullptr;
		char* slash = strrchr(path, 0x5C);
		if (!slash) return nullptr;
		strcpy_s(slash + 1, MAX_PATH - static_cast<size_t>(slash + 1 - path), "TurretIdleSway.log");
		g_log = std::fopen(path, "a");
		return g_log;
	}

	static void LogLine(const char* fmt, ...)
	{
		if (!OpenLog()) return;
		va_list ap;
		va_start(ap, fmt);
		std::vfprintf(g_log, fmt, ap);
		va_end(ap);
		std::fputc(10, g_log);
		std::fflush(g_log);
	}

	static void LogState(const char* id, const State& st, short curRaw)
	{
		if (++g_logTick % 30 != 0) return;
		// diff 归一化到 ±180°（±32768 raw），方便确认走的是最短方向
		int td = (static_cast<int>(st.targetRaw) & 0xFFFF) - (static_cast<int>(curRaw) & 0xFFFF);
		if (td > 32767) td -= 65536;
		else if (td < -32768) td += 65536;
		LogLine("[%s] cur=%d target=%d diff=%d delay=%d wait=%d active=%d",
			id, curRaw, st.targetRaw, td, st.delayLeft, st.wait, st.active ? 1 : 0);
	}
	std::map<void*, State>      g_state;

	bool ContainsNoCase(const char* hay, const char* needle)
	{
		if (!hay || !needle || !*needle)
			return false;
		const size_t n = std::strlen(needle);
		for (const char* p = hay; *p; ++p)
		{
			size_t i = 0;
			while (i < n && p[i] &&
				std::tolower(static_cast<unsigned char>(p[i])) ==
				std::tolower(static_cast<unsigned char>(needle[i])))
			{
				++i;
			}
			if (i == n)
				return true;
		}
		return false;
	}

	// Kratos TurretSpin 优先：单位启用了 TurretSpin 时本插件主动让位。
	// 检测方式：
	//   1) 单位段直接写 TurretSpin.Speed 且非 0（Kratos 状态器直接启用）
	//   2) AttachEffectTypes 里引用 TurretSpin（AE 挂载启用）
	bool KratosTurretSpinEnabled(const char* unitId)
	{
		char buf[512] = { 0 };
		if (ReadValue(unitId, "TurretSpin.Speed", buf, sizeof(buf)) && std::atof(buf) != 0.0)
			return true;

		buf[0] = 0;
		if (ReadValue(unitId, "AttachEffectTypes", buf, sizeof(buf)) && ContainsNoCase(buf, "TurretSpin"))
			return true;

		return false;
	}

	double ParseSeconds(const char* s)
	{
		// 只接受秒数值，不要写单位（例如 1.5，而非 1.5s）
		return std::atof(s);
	}

	Cfg LoadCfg(const char* unitId)
	{
		Cfg c;
		if (g_iniCount == 0)
			return c;

		// 启用：单位段 IdleTurretSway 覆盖全局 [General]；都没有则不启用
		char sw[16] = { 0 };
		ReadParam(unitId, "IdleTurretSway", "", sw, sizeof(sw));
		c.enabled = (_stricmp(sw, "yes") == 0 || _stricmp(sw, "true") == 0 || std::atoi(sw) != 0);

		char buf[1024] = { 0 };
		ReadParam(unitId, "TurretTurnRate", "360", buf, sizeof(buf));
		c.turnRateDegPerSec = std::atof(buf);
		ReadParam(unitId, "MinIdleScanTime", "1.0", buf, sizeof(buf));
		c.minWaitSec = ParseSeconds(buf);
		ReadParam(unitId, "MaxIdleScanTime", "5.0", buf, sizeof(buf));
		c.maxWaitSec = ParseSeconds(buf);
		ReadParam(unitId, "MinIdleScanAngle", "-90.0", buf, sizeof(buf));
		c.minAngleDeg = std::atof(buf);
		ReadParam(unitId, "MaxIdleScanAngle", "90.0", buf, sizeof(buf));
		c.maxAngleDeg = std::atof(buf);
		ReadParam(unitId, "IdleScanDelay", "0", buf, sizeof(buf));
		c.idleDelaySec = ParseSeconds(buf);

		char ref[32] = { 0 };
		ReadParam(unitId, "IdleScanAngleReference", "Unit", ref, sizeof(ref));
		c.referenceUnit = (_stricmp(ref, "Unit") == 0 || _stricmp(ref, "UnitDir") == 0 || _stricmp(ref, "Body") == 0);

		if (c.minWaitSec > c.maxWaitSec)
			std::swap(c.minWaitSec, c.maxWaitSec);
		if (c.minAngleDeg > c.maxAngleDeg)
			std::swap(c.minAngleDeg, c.maxAngleDeg);
		if (c.turnRateDegPerSec <= 0.0)
			c.enabled = false;
		if (c.enabled && c.maxAngleDeg <= c.minAngleDeg && c.maxAngleDeg <= 0.0)
			c.enabled = false;

		char bsw[16] = { 0 };
		ReadParam(unitId, "BuildingIdleTurretSway", "no", bsw, sizeof(bsw));
		c.buildingSway = (_stricmp(bsw, "yes") == 0 || _stricmp(bsw, "true") == 0 || std::atoi(bsw) != 0);

		c.kratosTurretSpin = KratosTurretSpinEnabled(unitId);
		return c;
	}

	const Cfg* GetCfg(const char* unitId)
	{
		if (g_iniCount == 0)
			return nullptr;
		std::string key(unitId ? unitId : "");
		auto it = g_cfgCache.find(key);
		if (it != g_cfgCache.end())
			return &it->second;
		Cfg c = LoadCfg(unitId);
		return &g_cfgCache.emplace(key, c).first->second;
	}

	int RandInt(int lo, int hi)
	{
		if (hi <= lo)
			return lo;
		return ScenarioClass::Instance->Random.RandomRanged(lo, hi);
	}

	short WrapShort(int v)
	{
		return static_cast<short>((v % 65536 + 65536) % 65536);
	}

	// 判定：有炮塔、非原版 TurretSpins、且没有被 Kratos TurretSpin 接管
	bool CanSway(TechnoClass* pThis)
	{
		if (!pThis || !pThis->IsAlive || pThis->InLimbo)
			return false;
		TechnoTypeClass* pType = pThis->GetTechnoType();
		if (!pType || !pType->Turret)
			return false;
		if (pType->TurretSpins)
			return false;
		return true;
	}

	int FramesToRot(double degPerSec)
	{
		// 度/秒 -> DirStruct 原始单位/帧
		const double rawPerFrame = degPerSec * RawPerDeg / FramesPerSec;
		int rot = static_cast<int>(rawPerFrame + 0.5);
		if (rot < 1 && degPerSec > 0.0)
			rot = 1;
		return rot;
	}

	bool UpdateSway(TechnoClass* pThis, short curRaw, const Cfg& cfg, const char* id, bool usePrimary = false)
{
	FacingClass& facing = usePrimary ? pThis->PrimaryFacing : pThis->SecondaryFacing;
	// 基准：单位按 referenceUnit 选择炮塔/车体朝向；建筑写死用炮塔当前朝向（PrimaryFacing）。
	const short baseNow = (cfg.referenceUnit && !usePrimary)
		? static_cast<short>(pThis->PrimaryFacing.Current().Raw)
		: static_cast<short>(facing.Current().Raw);
	if (!CanSway(pThis))
	{
		g_state.erase(static_cast<void*>(pThis));
		return false;
	}

	auto it = g_state.find(static_cast<void*>(pThis));
	if (it == g_state.end())
	{
		State ns;
		ns.active = true;
		ns.targetRaw = curRaw;
		ns.wait = 0;
		ns.baseRaw = baseNow;
		ns.delayLeft = static_cast<int>(cfg.idleDelaySec * FramesPerSec);
		g_state.emplace(static_cast<void*>(pThis), ns);
		return true;
	}

	State& st = it->second;
		LogState(id, st, curRaw);
	if (!st.active)
	{
		st.active = true;
		st.targetRaw = curRaw;
		st.wait = 0;
		st.baseRaw = baseNow;
		st.delayLeft = static_cast<int>(cfg.idleDelaySec * FramesPerSec);
		return true;
	}

	// 延迟阶段：保持引擎当前朝向，延迟结束后从当时位置开始扫。
	// 只递减计时，不做「外部改写」检测（那会把扫视卡死在初始化/交还循环里）。
	if (st.delayLeft > 0)
	{
		--st.delayLeft;
		st.targetRaw = curRaw;
		return true;
	}

	// 取最短旋转方向：把差值归一化到 [-32768, 32767]（约 ±180°），
	// 否则炮塔可能绕一整圈从屁股后面转过去。
	const int tRaw = static_cast<int>(st.targetRaw) & 0xFFFF;
	const int cRaw = static_cast<int>(curRaw) & 0xFFFF;
	int diff = tRaw - cRaw;
	if (diff > 32767)
		diff -= 65536;
	else if (diff < -32768)
		diff += 65536;

	if (diff == 0)
	{
		--st.wait;
		if (st.wait > 0)
			return true;

		const short baseDir = baseNow;
		const int minRaw = static_cast<int>(cfg.minAngleDeg * RawPerDeg);
		const int maxRaw = static_cast<int>(cfg.maxAngleDeg * RawPerDeg);
		st.targetRaw = WrapShort(static_cast<int>(baseDir) + RandInt(minRaw, maxRaw));
		st.wait = RandInt(static_cast<int>(cfg.minWaitSec * FramesPerSec),
		                  static_cast<int>(cfg.maxWaitSec * FramesPerSec));
		return true;
	}

	const int rotStep = FramesToRot(cfg.turnRateDegPerSec);
	if (rotStep <= 0)
		return true;
	const int step = diff > 0 ? (rotStep < diff ? rotStep : diff)
	                          : (-rotStep > diff ? -rotStep : diff);
	const short next = WrapShort(static_cast<int>(curRaw) + step);
	facing.SetCurrent(DirStruct(static_cast<short>(next)));
	return true;
}


}

// 单位移动时引擎接管炮塔转向。清掉扫视状态，避免停下后沿用移动前的旧目标角
// （表现为「移动之后旋转有残留，超出 IdleScanAngle」）。
DEFINE_HOOK(0x736BBB, UnitClass_Rotation_SetTurretFacing_NoTargetAndMoving, 0x5)
{
	GET(TechnoClass*, pThis, ESI);
	if (pThis)
		g_state.erase(static_cast<void*>(pThis));
	return 0;
}

DEFINE_HOOK(0x736BCA, UnitClass_Rotation_SetTurretFacing_NoTargetAndStanding, 0x5)
{
	GET(TechnoClass*, pThis, ESI);

	static int g_hookTick = 0;
	if (++g_hookTick % 300 == 0)
	{
		TechnoTypeClass* pt = pThis ? pThis->GetTechnoType() : nullptr;
		LogLine("[hook] id=%s turret=%d spins=%d limbo=%d alive=%d",
			pt ? pt->ID : "?", pt ? pt->Turret : 0, pt ? pt->TurretSpins : 0,
			pThis ? pThis->InLimbo : 0, pThis ? pThis->IsAlive : 0);
	}

	if (!CanSway(pThis))
	{
		if (pThis)
			g_state.erase(static_cast<void*>(pThis));
		return 0;
	}

	const Cfg* cfg = GetCfg(pThis->GetTechnoType()->ID);
	if (!cfg || !cfg->enabled || cfg->kratosTurretSpin)
		return 0;

	DirStruct cur = pThis->SecondaryFacing.Current();
	if (!UpdateSway(pThis, cur.Raw, *cfg, pThis->GetTechnoType()->ID))
		return 0;
	return 0x736BE2;
}

	// 建筑：有炮塔的建筑空闲（无目标）时扫视；由 BuildingIdleTurretSway=yes 显式开启，默认 no。
	DEFINE_HOOK(0x43FE69, BuildingClass_AI_IdleTurretSway, 0xA)
	{
		GET(BuildingClass*, pThis, ESI);

		const Cfg* cfg = GetCfg(pThis->GetTechnoType()->ID);
		if (!cfg || !cfg->buildingSway)
			return 0;

		if (pThis->Target != nullptr)
		{
			auto it = g_state.find(static_cast<void*>(pThis));
			if (it != g_state.end())
				it->second.active = false;
			return 0;
		}

		DirStruct cur = pThis->PrimaryFacing.Current();
		if (!UpdateSway(pThis, cur.Raw, *cfg, pThis->GetTechnoType()->ID, true))
			return 0;
		return 0;
	}

bool __stdcall DllMain(HANDLE hInstance, DWORD dwReason, LPVOID)
{
	if (dwReason == DLL_PROCESS_ATTACH)
	{
		g_hInstance = static_cast<HINSTANCE>(hInstance);
		DisableThreadLibraryCalls(g_hInstance);

		char dllPath[MAX_PATH] = { 0 };
		GetModuleFileNameA(g_hInstance, dllPath, MAX_PATH);
		char* slash = std::strrchr(dllPath, 0x5C);
		if (slash)
		{
			slash[1] = 0;

			const char* mains[] = { "rulesmd.ini", "ra2md.ini", "rules.ini" };
			for (const char* name : mains)
			{
				char full[MAX_PATH];
				lstrcpynA(full, dllPath, MAX_PATH);
				lstrcatA(full, name);
				if (GetFileAttributesA(full) == INVALID_FILE_ATTRIBUTES)
					continue;
				AddIniFile(dllPath, name);
				AddIncludedRules(full, dllPath);
				break;
			}
		}
		LogLine("[init] TurretIdleSway loaded, rules files=%d", g_iniCount);
	}
	return true;
}
