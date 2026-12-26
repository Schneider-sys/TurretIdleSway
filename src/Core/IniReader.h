#pragma once

#include <Windows.h>

class CCINIClass;

// Thin helpers over the CCINIClass instance passed to TypeClass::LoadFromINI.
// Nothing in this module opens or scans INI files on disk.
namespace IniReader
{
	// True when the key exists with a non-empty value.
	bool ReadString(CCINIClass* ini, const char* section, const char* key, char* out, DWORD size);

	// Resolution order: [section] -> [General] -> defaultValue.
	void ReadWithGeneralFallback(CCINIClass* ini, const char* section, const char* key,
		const char* defaultValue, char* out, DWORD size);

	bool ParseBool(const char* value);

	// Seconds as a plain number (for example 1.5, not 1.5s).
	double ParseSeconds(const char* value);
}
