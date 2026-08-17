#include "../../Headers/Utility/Qualifiers.h"

#include "../../Headers/Compiletime/Result.h"
#include "../../Headers/Compiletime/Storage/ObjectStorage.h"

/* MyTypeQualifiers */

MyTypeQualifiers::Qualifiers MyTypeQualifiers::Parse(const std::string& string)
{
	std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
	const std::wstring& wstring = converter.from_bytes(string);
	return MyTypeQualifiers::Parse(wstring);
}

MyTypeQualifiers::Qualifiers MyTypeQualifiers::Parse(const std::wstring& wstring)
{
	const std::wstring* begin = std::begin(MyTypeQualifiers::StringQualifiers);
	const std::wstring* end = std::end(MyTypeQualifiers::StringQualifiers);
	const std::wstring* iter = std::find(begin, end, STRING::toUpper(wstring));
	if (iter == end) return Qualifiers::NONE;
	size_t index = std::distance(begin, iter);
	return static_cast<MyTypeQualifiers::Qualifiers>(1 << index);
}
std::wstring MyTypeQualifiers::ToString(Qualifiers qualifier)
{
	if (qualifier == Qualifiers::NONE) return L"";
	size_t index = 0;
	uint16_t value = static_cast<uint16_t>(qualifier);
	for (const std::wstring& string_qualifier : MyTypeQualifiers::StringQualifiers) if (1U << index++ == value) return string_qualifier;
	return L"";
}

BooleanResult<MyTypeQualifiers> MyTypeQualifiers::CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage)
{
	MyTypeQualifiers type_qualifiers;
	if (node->Master->GetName() != "?TYPE_QUALIFIERS") throw std::runtime_error("Invalid grammar tree node for task");
	else if (!node->FullyMatched) return type_qualifiers;

	for (const MyGrammarParseTree::MyTreeNode* type_qualifier : node->FindAll(MyGrammarParser::GetNode("TYPE_QUALIFIER")))
	{
		if (!type_qualifier->FullyMatched) continue;
		else if (meta.HasVariable("alias")) return MyCompileError::SyntaxError(L"Cannot apply type qualifiers to type alias", storage->GetCurrentTraceback());
		const std::wstring& lexeme = type_qualifier->Tokens.front().Lexeme;
		type_qualifiers.Qualify(MyTypeQualifiers::Parse(lexeme));
	}

	return type_qualifiers;
}

MyTypeQualifiers::MyTypeQualifiers() {}
MyTypeQualifiers::MyTypeQualifiers(Qualifiers* begin, Qualifiers* end)
{
	Qualifiers* iter = begin;
	while (begin != end) this->qualifiers.insert(*(begin++));
}
MyTypeQualifiers::MyTypeQualifiers(uint16_t qualifiers)
{
	for (uint16_t i = 1; i < 8192; i <<= 1)
	{
		if ((i & qualifiers) != 0) this->qualifiers.insert(static_cast<Qualifiers>(i));
	}
}
MyTypeQualifiers::MyTypeQualifiers(Qualifiers qualifier)
{
	this->qualifiers.insert(qualifier);
}

bool MyTypeQualifiers::operator== (const MyTypeQualifiers& other) const
{
	return this->qualifiers == other.qualifiers;
}

void MyTypeQualifiers::Qualify(Qualifiers qualifier)
{
	this->qualifiers.insert(qualifier);
}

void MyTypeQualifiers::Clear()
{
	this->qualifiers.clear();
}

bool MyTypeQualifiers::HasQualifier(Qualifiers qualifier) const
{
	return this->qualifiers.contains(qualifier);
}

bool MyTypeQualifiers::Dequalify(Qualifiers qualifier)
{
	return this->qualifiers.erase(qualifier) > 0;
}

uint16_t MyTypeQualifiers::Pack() const
{
	return static_cast<uint16_t>(*this);
}

MyTypeQualifiers::operator uint16_t () const
{
	uint16_t flags = 0;
	for (Qualifiers qualifier : this->qualifiers) flags |= static_cast<uint16_t>(qualifier);
	return flags;
}

std::set<MyTypeQualifiers::Qualifiers>::iterator MyTypeQualifiers::begin()
{
	return this->qualifiers.begin();
}

std::set<MyTypeQualifiers::Qualifiers>::iterator MyTypeQualifiers::end()
{
	return this->qualifiers.end();
}

std::set<MyTypeQualifiers::Qualifiers>::const_iterator MyTypeQualifiers::begin() const
{
	return this->qualifiers.begin();
}

std::set<MyTypeQualifiers::Qualifiers>::const_iterator MyTypeQualifiers::end() const
{
	return this->qualifiers.end();
}

/* MyAccessQualifiers */

MyAccessQualifiers::Qualifiers MyAccessQualifiers::Parse(const std::string& string)
{
	std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
	const std::wstring& wstring = converter.from_bytes(string);
	return MyAccessQualifiers::Parse(wstring);
}

MyAccessQualifiers::Qualifiers MyAccessQualifiers::Parse(const std::wstring& wstring)
{
	const std::wstring* begin = std::begin(MyAccessQualifiers::StringQualifiers);
	const std::wstring* end = std::end(MyAccessQualifiers::StringQualifiers);
	const std::wstring* iter = std::find(begin, end, STRING::toUpper(wstring));
	if (iter == end) return Qualifiers::NONE;
	size_t index = std::distance(begin, iter);
	return static_cast<Qualifiers>(index);
}
std::wstring MyAccessQualifiers::ToString(Qualifiers qualifier)
{
	if (qualifier == Qualifiers::NONE) return L"";
	return MyAccessQualifiers::StringQualifiers[static_cast<uint8_t>(qualifier)];
}

BooleanResult<MyAccessQualifiers> MyAccessQualifiers::CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage)
{
	MyAccessQualifiers access_qualifiers;
	if (node->Master->GetName() != "?ACCESS_QUALIFIERS") throw std::runtime_error("Invalid grammar tree node for task");
	else if (!node->FullyMatched) return access_qualifiers;
	else if (meta.HasVariable("typedef")) return MyCompileError::SyntaxError(L"Cannot apply access qualifiers to typedef alias", storage->GetCurrentTraceback());
	else if (node->Children.back()->FullyMatched)
	{
		const std::wstring& getter_lexeme = node->Children.back()->Tokens.front().Lexeme;
		const std::wstring& setter_lexeme = node->Children.back()->Tokens.back().Lexeme;
		access_qualifiers.Getter = MyAccessQualifiers::Parse(getter_lexeme);
		access_qualifiers.Setter = MyAccessQualifiers::Parse(setter_lexeme);
	}
	else if (node->Children.front()->FullyMatched)
	{
		const std::wstring& lexeme = node->Tokens.front().Lexeme;
		MyAccessQualifiers::Qualifiers qualifier = MyAccessQualifiers::Parse(lexeme);
		access_qualifiers.Getter = qualifier;
		access_qualifiers.Setter = qualifier;
	}

	return access_qualifiers;
}

MyAccessQualifiers::MyAccessQualifiers() : Getter(Qualifiers::PUBLIC), Setter(Qualifiers::PUBLIC) {}
MyAccessQualifiers::MyAccessQualifiers(Qualifiers getter, Qualifiers setter) : Getter(getter), Setter(setter) {}

bool MyAccessQualifiers::operator== (MyAccessQualifiers other) const
{
	return this->Getter == other.Getter && this->Setter == other.Setter;
}

void MyAccessQualifiers::Qualify(Qualifiers qualifier)
{
	this->Getter = qualifier;
	this->Setter = qualifier;
}
void MyAccessQualifiers::Qualify(Qualifiers getter, Qualifiers setter)
{
	this->Getter = getter;
	this->Setter = setter;
}

MyAccessQualifiers::Qualifiers MyAccessQualifiers::GetGetterAccess() const
{
	return this->Getter;
}
MyAccessQualifiers::Qualifiers MyAccessQualifiers::GetSetterAccess() const
{
	return  this->Setter;
}

/* MyClassQualifiers */

MyClassQualifiers::Qualifiers MyClassQualifiers::Parse(const std::string& string)
{
	std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
	const std::wstring& wstring = converter.from_bytes(string);
	return MyClassQualifiers::Parse(wstring);
}

MyClassQualifiers::Qualifiers MyClassQualifiers::Parse(const std::wstring& wstring)
{
	const std::wstring* begin = std::begin(MyClassQualifiers::StringQualifiers);
	const std::wstring* end = std::end(MyClassQualifiers::StringQualifiers);
	const std::wstring* iter = std::find(begin, end, STRING::toUpper(wstring));
	if (iter == end) return Qualifiers::NONE;
	size_t index = std::distance(begin, iter);
	return static_cast<Qualifiers>(1 << index);
}
std::wstring MyClassQualifiers::ToString(Qualifiers qualifier)
{
	if (qualifier == Qualifiers::NONE) return L"";
	size_t index = 0;
	uint8_t value = static_cast<uint8_t>(qualifier);
	for (const std::wstring& string_qualifier : MyClassQualifiers::StringQualifiers) if (1U << index++ == value) return string_qualifier;
	return L"";
}

BooleanResult<MyClassQualifiers> MyClassQualifiers::CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage)
{
	return { {} };
}

MyClassQualifiers::MyClassQualifiers() {}
MyClassQualifiers::MyClassQualifiers(Qualifiers* begin, Qualifiers* end)
{
	Qualifiers* iter = begin;
	while (begin != end) this->qualifiers.insert(*(begin++));
}
MyClassQualifiers::MyClassQualifiers(uint8_t qualifiers)
{
	for (uint8_t i = 1; i < 32; i <<= 1)
	{
		if ((i & qualifiers) != 0) this->qualifiers.insert(static_cast<Qualifiers>(i));
	}
}
MyClassQualifiers::MyClassQualifiers(Qualifiers qualifier)
{
	this->qualifiers.insert(qualifier);
}

bool MyClassQualifiers::operator== (const MyClassQualifiers& other) const
{
	return this->qualifiers == other.qualifiers;
}

void MyClassQualifiers::Qualify(Qualifiers qualifier)
{
	this->qualifiers.insert(qualifier);
}

void MyClassQualifiers::Clear()
{
	this->qualifiers.clear();
}

bool MyClassQualifiers::HasQualifier(Qualifiers qualifier) const
{
	return this->qualifiers.contains(qualifier);
}

bool MyClassQualifiers::Dequalify(Qualifiers qualifier)
{
	return this->qualifiers.erase(qualifier) > 0;
}

std::set<MyClassQualifiers::Qualifiers>::iterator MyClassQualifiers::begin()
{
	return this->qualifiers.begin();
}

std::set<MyClassQualifiers::Qualifiers>::iterator MyClassQualifiers::end()
{
	return this->qualifiers.end();
}

std::set<MyClassQualifiers::Qualifiers>::const_iterator MyClassQualifiers::begin() const
{
	return this->qualifiers.begin();
}

std::set<MyClassQualifiers::Qualifiers>::const_iterator MyClassQualifiers::end() const
{
	return this->qualifiers.end();
}