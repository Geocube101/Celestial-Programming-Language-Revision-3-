#pragma once

#include <map>
#include <string>
#include <vector>

#include "ConstantObject.h"
#include "../TypeDef.h"
#include "../Util/Common.h"
#include "../../Utility/Qualifiers.h"

class MyObjectStorage;
template <typename T>
class BooleanResult;

class MyEnumDef : public MyTypeable
{
private:
	std::wstring EnumName;
	MyAccessQualifiers AccessQualifiers;
	MyTypeDef EnumType;
	std::map<std::wstring, MyEnumConstant> EnumValues;
public:
	MyEnumDef(const std::wstring& enum_name, const MyTypeDef& enum_type, const std::map<std::wstring, MyPrimitiveConstant>& enum_values, MyAccessQualifiers access, MyObjectStorage* storage);
	MyEnumDef(const MyEnumDef&& other) noexcept;
	MyEnumDef(const MyEnumDef& other);

	bool operator== (const MyEnumDef& other) const;

	MyAccessQualifiers GetAccessQualifiers() const;

	const MyTypeDef& GetBaseEnumType() const;

	const MyEnumConstant* GetEnumValue(const std::wstring& name) const;

	const std::wstring& GetName() const;
};