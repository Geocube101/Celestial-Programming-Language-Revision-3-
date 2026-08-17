#include "../../../Headers/Compiletime/Objects/EnumDef.h"

#include "../../../Headers/Compiletime/Result.h"
#include "../../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../../Headers/Utility/Stream.h"

MyEnumDef::MyEnumDef(const std::wstring& enum_name, const MyTypeDef& enum_type, const std::map<std::wstring, MyPrimitiveConstant>& enum_values, MyAccessQualifiers access, MyObjectStorage* storage) : EnumName(enum_name), EnumType(enum_type), AccessQualifiers(access)
{
	for (const auto& [name, value] : enum_values)
	{
		if (value.GetType() != this->EnumType) throw std::runtime_error("Invalid enum for type");
		this->EnumValues[name] = MyEnumConstant(value, this);
	}
}
MyEnumDef::MyEnumDef(const MyEnumDef&& other) noexcept : EnumName(other.EnumName), EnumType(other.EnumType), AccessQualifiers(other.AccessQualifiers)
{
	for (const auto& [name, value] : other.EnumValues) this->EnumValues[name] = MyEnumConstant(value, this);
}
MyEnumDef::MyEnumDef(const MyEnumDef& other) : EnumName(other.EnumName), EnumType(other.EnumType), AccessQualifiers(other.AccessQualifiers)
{
	for (const auto& [name, value] : other.EnumValues) this->EnumValues[name] = MyEnumConstant(value, this);
}

bool MyEnumDef::operator== (const MyEnumDef& other) const
{
	return this->EnumName == other.EnumName && this->EnumType == other.EnumType && this->AccessQualifiers == other.AccessQualifiers && this->EnumValues == other.EnumValues;
}

MyAccessQualifiers MyEnumDef::GetAccessQualifiers() const
{
	return this->AccessQualifiers;
}

const MyTypeDef& MyEnumDef::GetBaseEnumType() const
{
	return this->EnumType;
}

const MyEnumConstant* MyEnumDef::GetEnumValue(const std::wstring& name) const
{
	if (this->EnumValues.contains(name)) return &this->EnumValues.at(name);
	return nullptr;
}

const std::wstring& MyEnumDef::GetName() const
{
	return this->EnumName;
}