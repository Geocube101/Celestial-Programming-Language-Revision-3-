#include "../../../Headers/Compiletime/Util/Arguments.h"

#include "../../../Headers/Compiletime/Result.h"
#include "../../../Headers/Utility/Stream.h"
#include "../../../Headers/Compiletime/Compiler.h"
#include "../../../Headers/Compiletime/Util/Parameters.h"

MyCallableArguments::MyCallableArguments(const std::vector<MyGeneralObject>& positional_arguments, const std::map<std::wstring, MyGeneralObject>& keyword_arguments) : PositionalArguments(positional_arguments), KeywordArguments(keyword_arguments) {}

MyGeneralObject& MyCallableArguments::MyCallableArguments::operator[] (size_t index)
{
	return this->PositionalArguments[index];
}
const MyGeneralObject& MyCallableArguments::operator[] (size_t index) const
{
	return this->PositionalArguments.at(index);
}

MyGeneralObject& MyCallableArguments::operator[] (const std::wstring& name)
{
	return this->KeywordArguments[name];
}
const MyGeneralObject& MyCallableArguments::operator[] (const std::wstring& name) const
{
	return this->KeywordArguments.at(name);
}

size_t MyCallableArguments::size() const
{
	return this->PositionalArguments.size() + this->KeywordArguments.size();
}

std::wstring MyCallableArguments::ToString() const
{
	std::wostringstream wsstream;
	wsstream << L"(";
	size_t size = this->size();
	size_t i;

	for (i = 0; i < this->PositionalArguments.size(); ++i)
	{
		const MyGeneralObject& argument = this->PositionalArguments[i];
		wsstream << argument.GetCalculatedType().ToString();
		if (i + 1 < size) wsstream << L", ";
	}

	for (const auto& [name, argument] : this->KeywordArguments)
	{
		wsstream << argument.GetCalculatedType().ToString();
		if (++i < size) wsstream << L", ";
	}

	wsstream << L")";
	return wsstream.str();
}

const std::vector<MyGeneralObject>& MyCallableArguments::GetPositionalArguments() const
{
	return this->PositionalArguments;
}
const std::map<std::wstring, MyGeneralObject>& MyCallableArguments::GetKeywordArguments() const
{
	return this->KeywordArguments;
}