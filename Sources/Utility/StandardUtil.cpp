#include "../../Headers/Utility/StandardUtil.h"

#include <algorithm>
#include <string>
#include <cwctype>

namespace STRING
{
	size_t findNth(const std::wstring& string, wchar_t chr, size_t n)
	{
		size_t count = 0;

		for (size_t index = 0; index < string.length(); ++index)
		{
			if (chr == string.at(index) && ++count == n) return index;
		}

		return -1;
	}

	std::wstring toLower(const std::wstring& str)
	{
		std::wstring lowered;
		lowered.reserve(str.capacity());
		for (wchar_t c : str) lowered.push_back(std::towlower(c));
		return lowered;
	}
	std::wstring toUpper(const std::wstring& str)
	{
		std::wstring uppered;
		uppered.reserve(str.capacity());
		for (wchar_t c : str) uppered.push_back(std::towupper(c));
		return uppered;
	}

	std::vector<std::wstring> split(const std::wstring& str, const std::wstring& delimiter, bool keep_delimiter, int32_t max_split)
	{
		std::vector<std::wstring> groups;
		std::wstring group;
		int32_t split_count = 0;

		for (size_t i = 0; i < str.length(); ++i)
		{
			wchar_t c = str.at(i);

			if (i + delimiter.length() <= str.length() && str.substr(i, delimiter.length()) == delimiter && (max_split < 0 || split_count < max_split))
			{
				groups.push_back(group);
				group.clear();
				if (keep_delimiter) groups.push_back(delimiter);
				i += delimiter.length() - 1;
				++split_count;
			}
			else group.push_back(c);
		}

		groups.push_back(group);
		return groups;
	}
	std::vector<std::wstring> splitchars(const std::wstring& str, const std::wstring& delimiter, bool keep_delimiter, int32_t max_split)
	{
		std::vector<std::wstring> groups;
		std::wstring group;
		int32_t split_count = 0;

		for (wchar_t c : str)
		{
			if (delimiter.contains(c) && (max_split < 0 || split_count < max_split))
			{
				groups.push_back(group);
				group.clear();
				if (keep_delimiter) groups.push_back({ 1, c });
				++split_count;
			}
			else group.push_back(c);
		}

		groups.push_back(group);
		return groups;
	}

	std::wstring trim(const std::wstring& str)
	{
		return STRING::trim(str, L"\n\t \r\b");
	}
	std::wstring trim(const std::wstring& str, const std::wstring& chars)
	{
		size_t first = str.find_first_not_of(chars);
		size_t last = str.find_last_not_of(chars);
		return str.substr(first, last + 1);
	}

	std::wstring ltrim(const std::wstring& str)
	{
		return STRING::ltrim(str, L"\n\t \r\b");
	}
	std::wstring ltrim(const std::wstring& str, const std::wstring& chars)
	{
		return str.substr(str.find_first_not_of(chars));
	}

	std::wstring rtrim(const std::wstring& str)
	{
		return STRING::trim(str, L"\n\t \r\b");
	}
	std::wstring rtrim(const std::wstring& str, const std::wstring& chars)
	{
		return str.substr(0, str.find_last_not_of(chars) + 1);
	}
}

namespace BYTE
{
	byte PackBooleans(bool b1, bool b2, bool b3, bool b4, bool b5, bool b6, bool b7, bool b8)
	{
		return (static_cast<byte>(b1)) | (static_cast<byte>(b2) << 1) | (static_cast<byte>(b3) << 2) | (static_cast<byte>(b4) << 3) |
			(static_cast<byte>(b5) << 4) | (static_cast<byte>(b6) << 5) | (static_cast<byte>(b7) << 6) | (static_cast<byte>(b8) << 7);
	}
}