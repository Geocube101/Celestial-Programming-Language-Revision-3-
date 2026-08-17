#pragma once

#include <filesystem>
#include <unordered_map>
#include <string>

#include "../../Utility/Qualifiers.h"

class MyModuleObject
{
private:
	bool IsPackage;
	MyAccessQualifiers AccessQualifiers;
	std::wstring ModuleName;
	std::filesystem::path ModulePath;
	std::unordered_map<std::wstring, MyModuleObject*> Children;
public:
	MyModuleObject();
	MyModuleObject(const std::filesystem::path& module_path, const std::wstring& module_name, MyAccessQualifiers access);
	MyModuleObject(const std::filesystem::path& module_path, const std::wstring& module_name, const std::unordered_map<std::wstring, MyModuleObject*>& children, MyAccessQualifiers access);

	bool operator== (const MyModuleObject& other) const;

	MyAccessQualifiers GetAccessQualifiers() const;

	const std::wstring& GetName() const;
};