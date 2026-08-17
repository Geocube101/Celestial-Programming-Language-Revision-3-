#pragma once

#include <map>
#include <string>
#include <vector>

#include "../../Utility/StandardUtil.h"
#include "../../Utility/Stream.h"

class MyFunctionDef;
class MyClassDef;
class MyObjectStorage;

class MyMetaData
{
private:
	std::map<std::string, std::wstring> GeneralMetaData;
public:
	MyMetaData();

	bool IsLoop() const;
	bool IsFunction() const;
	bool IsClass() const;

	bool HasVariable(const std::string& variable) const;

	const std::wstring& GetLoop() const;
	const std::wstring& GetFunction() const;
	std::vector<MyFunctionDef*> GetFunctions(MyObjectStorage* storage) const;
	std::vector<const MyFunctionDef*> GetFunctions(const MyObjectStorage* storage) const;
	const std::wstring& GetClass() const;
	MyClassDef* GetClass(MyObjectStorage* storage) const;
	const MyClassDef* GetClass(const MyObjectStorage* storage) const;

	//MyMetaData SetFunction(const std::wstring& function_name) const;
	MyMetaData SetFunction(const std::wstring& function_name, celestial_stack_id stack_index) const;
	MyMetaData ClearFunction() const;
	MyMetaData SetClass(const std::wstring& class_name) const;
	MyMetaData ClearClass() const;
	MyMetaData SetLoop(const std::wstring& loop) const;
	MyMetaData ClearLoop() const;
	MyMetaData SetVariable(const std::string& key, const std::wstring& value) const;
	MyMetaData DeleteVariable(const std::string& key) const;

	friend std::wostream& operator<< (std::wostream& wos, const MyMetaData& meta);
};