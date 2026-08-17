#pragma once

#include <filesystem>
#include <unordered_map>
#include <string>

#include "../../Utility/Qualifiers.h"

class MyObjectStorage;
class MyGeneralObject;

class MyNamespaceDef
{
private:
	MyAccessQualifiers AccessQualifiers;
	std::wstring NamespaceName;
public:
	MyNamespaceDef();
	MyNamespaceDef(const std::wstring& namespace_name, const MyAccessQualifiers& access_qualifiers);

	bool operator== (const MyNamespaceDef& other) const;

	const MyAccessQualifiers& GetAccessQualifiers() const;

	const std::wstring& GetName() const;

	std::vector<MyGeneralObject> GetChildObjects(const std::wstring& name, MyObjectStorage* storage) const;
};