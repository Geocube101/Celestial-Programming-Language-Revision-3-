#pragma once

#include <basetsd.h>
#include <cstdint>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>
#include <xhash>

#ifndef MAXUINT64
#define MAXUINT64 0xFFFFFFFFFFFFFFFF
#endif

#ifndef MAXUINT32
#define MAXUINT32 0xFFFFFFFF
#endif

#ifndef MAXUINT16
#define MAXUINT16 0xFFFF
#endif

#ifndef MAXUINT8
#define MAXUINT8 0xFF
#endif

#ifndef MAXINT64
#define MAXINT64 0x7FFFFFFFFFFFFFFF
#endif

#ifndef MAXINT32
#define MAXINT32 0x7FFFFFFF
#endif

#ifndef MAXINT16
#define MAXINT16 0x7FFF
#endif

#ifndef MAXINT8
#define MAXINT8 0x7F
#endif

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

#undef max
template <typename Iter>
requires std::is_integral_v<Iter>
Iter numeric_limit_max()
{
	return std::numeric_limits<Iter>::max();
}

#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

#define CELESTIAL_CACHE_SIZE 64
#define CELESTIAL_MAX_INTEGRAL_SIZE 16
#define CELESTIAL_MAX_STACK_FRAME_COUNT 1000

typedef uint8_t byte;
typedef uint16_t wbyte;
typedef uint_fast8_t fast_byte;
typedef uint_fast16_t fast_wbyte;
typedef uint64_t celestial_identifier_t;
typedef uint_fast64_t celestial_memory_address_t;

typedef uint8_t celestial_pointer_level_t;
typedef uint8_t celestial_condition_flag_t;

typedef uint16_t celestial_function_priority_t;

typedef uint32_t celestial_label_t;
typedef uint32_t celestial_fileno_t;
typedef uint32_t celestial_function_index_t;
typedef uint32_t celestial_thread_id_t;

typedef uint64_t celestial_size_t;
typedef uint32_t celestial_stack_id;
typedef uint32_t celestial_variable_id;
typedef uint64_t celestial_instruction_ptr_t;

template <typename DST, typename SRC>
DST* pointer_cast(SRC* pointer)
{
	return static_cast<DST*>(static_cast<void*>(pointer));
}

template <typename DST, typename SRC>
const DST* pointer_cast(const SRC* pointer)
{
	return static_cast<const DST*>(static_cast<const void*>(pointer));
}

template <typename Iter>
std::ostream& operator<< (std::ostream& os, const std::vector<Iter>& vector)
{
	os << '[';

	for (size_t i = 0; i < vector.size(); i++)
	{
		os << vector[i];
		if (i + 1 < vector.size()) os << ", ";
	}

	os << ']';
	return os;
}

template <typename Iter>
std::wostream& operator<< (std::wostream& os, const std::vector<Iter>& vector)
{
	os << '[';

	for (size_t i = 0; i < vector.size(); i++)
	{
		os << vector[i];
		if (i + 1 < vector.size()) os << ", ";
	}

	os << ']';
	return os;
}

template <typename Iter, typename Comparer = std::less<Iter>, typename Allocator = std::allocator<Iter>>
std::wostream& operator<< (std::wostream& os, const std::set<Iter, Comparer, Allocator>& set)
{
	os << '{';

	for (auto iter = set.begin(); iter != set.end(); ++iter)
	{
		os << *iter;
		if (std::next(iter, 1) != set.end()) os << ", ";
	}

	os << '}';
	return os;
}

template <typename Iter, typename Hasher = std::hash<Iter>, typename Equator = std::equal_to<Iter>, typename Allocator = std::allocator<Iter>>
std::wostream& operator<< (std::wostream& os, const std::unordered_set<Iter, Hasher, Equator, Allocator>& set)
{
	os << '{';
	size_t offset = 0;
	
	for (auto iter = set.begin(); iter != set.end(); ++iter)
	{
		os << *iter;
		if (offset + 1 < set.size()) os << ", ";
		++offset;
	}

	os << '}';
	return os;
}

template <typename K, typename V>
std::ostream& operator<< (std::ostream& os, const std::map<K, V>& map)
{
	os << '{';

	for (auto iter = map.begin(); iter != map.end(); iter = std::next(iter, 1))
	{
		auto& [key, value] = *iter;
		os << key << ": " << value;
		if (std::next(iter) != map.end()) os << ", ";
	}

	os << '}';
	return os;
}

template <typename K, typename V>
std::wostream& operator<< (std::wostream& os, const std::map<K, V>& map)
{
	os << '{';

	for (auto iter = map.begin(); iter != map.end(); iter = std::next(iter, 1))
	{
		auto& [key, value] = *iter;
		os << key << ": " << value;
		if (std::next(iter) != map.end()) os << ", ";
	}

	os << '}';
	return os;
}

namespace STRING
{
	size_t findNth(const std::wstring& string, wchar_t chr, size_t n);

	std::wstring toLower(const std::wstring& str);
	std::wstring toUpper(const std::wstring& str);

	template <typename Iter>
	std::wstring join(const std::wstring& delimiter, const Iter& begin, const Iter& end)
	{
		std::wstringstream output;

		for (Iter iter = begin; iter != end; std::advance(iter, 1))
		{
			output << *iter;
			if (std::next(iter) != end) output << delimiter;
		}

		return output.str();
	}

	std::vector<std::wstring> split(const std::wstring& str, const std::wstring& delimiter, bool keep_delimiter = false, int32_t max_split = -1);
	std::vector<std::wstring> splitchars(const std::wstring& str, const std::wstring& delimiter, bool keep_delimiter = false, int32_t max_split = -1);

	std::wstring trim(const std::wstring& str);
	std::wstring trim(const std::wstring& str, const std::wstring& chars);

	std::wstring ltrim(const std::wstring& str);
	std::wstring ltrim(const std::wstring& str, const std::wstring& chars);

	std::wstring rtrim(const std::wstring& str);
	std::wstring rtrim(const std::wstring& str, const std::wstring& chars);
}

namespace BYTES
{
	byte PackBooleans(bool b1 = false, bool b2 = false, bool b3 = false, bool b4 = false, bool b5 = false, bool b6 = false, bool b7 = false, bool b8 = false);
}