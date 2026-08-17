#pragma once

#include <map>
#include <vector>

#include "../TypeDef.h"
#include "../Objects/GeneralObject.h"

class MyCompiler;
class MyCallableParameters;

class MyCallableArguments
{
private:
	std::vector<MyGeneralObject> PositionalArguments;
	std::map<std::wstring, MyGeneralObject> KeywordArguments;
public:
	MyCallableArguments(const std::vector<MyGeneralObject>& positional_arguments = {}, const std::map<std::wstring, MyGeneralObject>& keyword_arguments = {});

	MyGeneralObject& operator[] (size_t index);
	const MyGeneralObject& operator[] (size_t index) const;

	MyGeneralObject& operator[] (const std::wstring& name);
	const MyGeneralObject& operator[] (const std::wstring& name) const;

	size_t size() const;

	std::wstring ToString() const;

	const std::vector<MyGeneralObject>& GetPositionalArguments() const;
	const std::map<std::wstring, MyGeneralObject>& GetKeywordArguments() const;
};