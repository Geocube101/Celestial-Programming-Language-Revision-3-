#pragma once

#include <codecvt>
#include <set>

#include "StandardUtil.h"
#include "../../Headers/Compiletime/Grammar.h"
#include "../../Headers/Compiletime/Util/MetaData.h"

template <typename T>
class BooleanResult;

class MyTypeQualifiers
{
public:
	enum class Qualifiers : uint16_t { NONE = 0, ATOMIC = 1, AUTOREF = 2, POSITIVE = 4, NEGATIVE = 8, READONLY = 16, SIGNED = 32, UNSIGNED = 64, CONST = 128, CONSTEXPR = 256, EXPLICIT = 512, IMMUTE = 1024, PREFIX = 2048, POSTFIX = 4096, STATIC = 8192, VIRTUAL = 16384 };
	const static inline std::wstring StringQualifiers[] = { L"ATOMIC", L"AUTOREF", L"POSITIVE", L"NEGATIVE", L"READONLY", L"SIGNED", L"UNSIGNED", L"CONST", L"CONSTEXPR", L"EXPLICIT", L"IMMUTE", L"PREFIX", L"POSTFIX", L"STATIC", L"VIRTUAL" };

	static Qualifiers Parse(const std::string& string);
	static Qualifiers Parse(const std::wstring& wstring);
	static std::wstring ToString(Qualifiers qualifier);
private:
	std::set<Qualifiers> qualifiers;
public:
	static BooleanResult<MyTypeQualifiers> CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage);

	MyTypeQualifiers();
	MyTypeQualifiers(Qualifiers* begin, Qualifiers* end);
	MyTypeQualifiers(uint16_t qualifiers);
	MyTypeQualifiers(Qualifiers qualifier);
	
	bool operator== (const MyTypeQualifiers& other) const;

	void Qualify(Qualifiers qualifier);

	void Clear();

	bool HasQualifier(Qualifiers qualifier) const;

	bool Dequalify(Qualifiers qualifier);

	uint16_t Pack() const;

	std::set<MyTypeQualifiers::Qualifiers>::iterator begin();

	std::set<MyTypeQualifiers::Qualifiers>::iterator end();

	std::set<MyTypeQualifiers::Qualifiers>::const_iterator begin() const;

	std::set<MyTypeQualifiers::Qualifiers>::const_iterator end() const;

	explicit operator uint16_t () const;
};

class MyAccessQualifiers
{
public:
	enum class Qualifiers : uint8_t { NONE, PUBLIC, PROTECTED, PRIVATE, FILED, PACKAGED };
	const static inline std::wstring StringQualifiers[] = { L"NONE", L"PUBLIC", L"PROTECTED", L"PRIVATE", L"FILED", L"PACKAGED"};

	static Qualifiers Parse(const std::string& string);
	static Qualifiers Parse(const std::wstring& wstring);
	static std::wstring ToString(Qualifiers qualifier);
private:
	Qualifiers Getter;
	Qualifiers Setter;
public:
	static BooleanResult<MyAccessQualifiers> CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage);

	MyAccessQualifiers();
	MyAccessQualifiers(Qualifiers getter, Qualifiers setter);

	void Qualify(Qualifiers qualifier);
	void Qualify(Qualifiers getter, Qualifiers setter);

	bool operator== (MyAccessQualifiers other) const;

	Qualifiers GetGetterAccess() const;
	Qualifiers GetSetterAccess() const;
};

class MyClassQualifiers
{
public:
	enum class Qualifiers : uint8_t { NONE = 0, CONTAINER = 1, DYNAMIC = 2, ITERATOR = 4, PARTIAL = 8, STATIC = 16, TEMPLATE = 32 };
	const static inline std::wstring StringQualifiers[] = { L"NONE", L"CONTAINER", L"DYNAMIC", L"ITERATOR", L"PARTIAL", L"STATIC", L"TEMPLATE"};

	static Qualifiers Parse(const std::string& string);
	static Qualifiers Parse(const std::wstring& wstring);
	static std::wstring ToString(Qualifiers qualifier);
private:
	std::set<Qualifiers> qualifiers;
public:
	static BooleanResult<MyClassQualifiers> CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage);

	MyClassQualifiers();
	MyClassQualifiers(Qualifiers* begin, Qualifiers* end);
	MyClassQualifiers(uint8_t qualifiers);
	MyClassQualifiers(Qualifiers qualifier);

	bool operator== (const MyClassQualifiers& other) const;

	void Qualify(Qualifiers qualifier);

	void Clear();

	bool HasQualifier(Qualifiers qualifier) const;

	bool Dequalify(Qualifiers qualifier);

	std::set<MyClassQualifiers::Qualifiers>::iterator begin();

	std::set<MyClassQualifiers::Qualifiers>::iterator end();

	std::set<MyClassQualifiers::Qualifiers>::const_iterator begin() const;

	std::set<MyClassQualifiers::Qualifiers>::const_iterator end() const;
};