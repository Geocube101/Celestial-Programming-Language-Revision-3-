#include "../../../Headers/Compiletime/Objects/ModuleObject.h"

MyModuleObject::MyModuleObject() {}
MyModuleObject::MyModuleObject(const std::filesystem::path& module_path, const std::wstring& module_name, MyAccessQualifiers access) : ModulePath(module_path), ModuleName(module_name), IsPackage(false), AccessQualifiers(access) {}
MyModuleObject::MyModuleObject(const std::filesystem::path& module_path, const std::wstring& module_name, const std::unordered_map<std::wstring, MyModuleObject*>& children, MyAccessQualifiers access) : ModulePath(module_path), ModuleName(module_name), IsPackage(!module_path.has_filename()), Children(children), AccessQualifiers(access) {}

bool MyModuleObject::operator== (const MyModuleObject& other) const
{
	return this->IsPackage == other.IsPackage && this->ModuleName == other.ModuleName && this->ModulePath == other.ModulePath && this->Children == other.Children;
}

MyAccessQualifiers MyModuleObject::GetAccessQualifiers() const
{
	return this->AccessQualifiers;
}

const std::wstring& MyModuleObject::GetName() const
{
	return this->ModuleName;
}