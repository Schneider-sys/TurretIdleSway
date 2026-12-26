#include "Core/DiagnosticLog.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace
{
	HINSTANCE g_instance = nullptr;
	FILE* g_log = nullptr;

	FILE* OpenLog()
	{
		if (g_log)
			return g_log;
		if (!g_instance)
			return nullptr;

		char path[MAX_PATH] = {};
		const DWORD length = GetModuleFileNameA(g_instance, path, MAX_PATH);
		if (length == 0 || length + 20 >= MAX_PATH)
			return nullptr;

		char* slash = std::strrchr(path, '\\');
		if (!slash)
			return nullptr;

		const errno_t error = strcpy_s(slash + 1,
			MAX_PATH - static_cast<size_t>(slash + 1 - path), "TurretIdleSway.log");
		if (error != 0)
			return nullptr;

		g_log = std::fopen(path, "a");
		return g_log;
	}
}

namespace DiagnosticLog
{
	void Initialize(HINSTANCE instance)
	{
		g_instance = instance;
	}

	void Line(const char* format, ...)
	{
		if (!format || !OpenLog())
			return;

		va_list args;
		va_start(args, format);
		std::vfprintf(g_log, format, args);
		va_end(args);
		std::fputc('\n', g_log);
		std::fflush(g_log);
	}
}
