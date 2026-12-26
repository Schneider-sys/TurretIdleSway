#pragma once

#include <cctype>
#include <cstring>

namespace TextUtil
{
	inline bool EqualsIgnoreCase(const char* left, const char* right)
	{
		if (!left || !right)
			return false;
		return _stricmp(left, right) == 0;
	}

	inline bool ContainsIgnoreCase(const char* haystack, const char* needle)
	{
		if (!haystack || !needle || !*needle)
			return false;

		const size_t needleLength = std::strlen(needle);
		for (const char* p = haystack; *p; ++p)
		{
			size_t i = 0;
			while (i < needleLength && p[i] &&
				std::tolower(static_cast<unsigned char>(p[i])) ==
				std::tolower(static_cast<unsigned char>(needle[i])))
			{
				++i;
			}
			if (i == needleLength)
				return true;
		}
		return false;
	}
}
