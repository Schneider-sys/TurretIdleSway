// TurretIdleSway — DLL entry point.

#include <Windows.h>

#include "Core/DiagnosticLog.h"

BOOL WINAPI DllMain(HMODULE module, DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH)
	{
		DisableThreadLibraryCalls(module);
		DiagnosticLog::Initialize(module);
		DiagnosticLog::Line("[init] TurretIdleSway loaded (CCINIClass mode)");
	}
	return TRUE;
}
