#include "Core/IniReader.h"

#include <CCINIClass.h>

#include <cstdlib>
#include <cstring>

#include "Core/TextUtil.h"

namespace
{
	constexpr const char* GeneralSection = "General";

	void CopyValue(char* out, DWORD size, const char* value)
	{
		lstrcpynA(out, value ? value : "", static_cast<int>(size));
	}
}

namespace IniReader
{
	bool ReadString(CCINIClass* ini, const char* section, const char* key, char* out, DWORD size)
	{
		if (!ini || !section || !key || !out || size == 0)
			return false;
		// ReadString returns the number of characters copied. A missing key yields 0 and
		// leaves the default value ("") in the buffer.
		return ini->ReadString(section, key, "", out, size) > 0;
	}

	void ReadWithGeneralFallback(CCINIClass* ini, const char* section, const char* key,
		const char* defaultValue, char* out, DWORD size)
	{
		if (!out || size == 0)
			return;

		const char* fallback = defaultValue ? defaultValue : "";
		CopyValue(out, size, fallback);
		if (!ini || !key)
			return;

		if (section && *section && ini->ReadString(section, key, "", out, size) > 0)
			return;

		CopyValue(out, size, fallback);
		if (ini->ReadString(GeneralSection, key, fallback, out, size) > 0)
			return;

		// A missing (or empty) [General] value must not erase the built-in default.
		CopyValue(out, size, fallback);
	}

	bool ParseBool(const char* value)
	{
		if (!value)
			return false;
		return TextUtil::EqualsIgnoreCase(value, "yes") ||
			TextUtil::EqualsIgnoreCase(value, "true") ||
			std::atoi(value) != 0;
	}

	double ParseSeconds(const char* value)
	{
		return std::atof(value ? value : "");
	}
}
