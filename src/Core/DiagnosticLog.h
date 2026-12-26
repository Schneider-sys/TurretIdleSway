#pragma once

#include <Windows.h>

namespace DiagnosticLog
{
	// Stores the module instance used to locate TurretIdleSway.log next to the DLL.
	void Initialize(HINSTANCE instance);

	// Appends one line to the log. Safe to call before Initialize: the call is ignored.
	void Line(const char* format, ...);
}
