#include "../../../Headers/Compiletime/Util/MetaData.h"

#include "../../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../../Headers/Compiletime/Objects/ClassDef.h"
#include "../../../Headers/Compiletime/Objects/Functions.h"

MyMetaData::MyMetaData() {}

bool MyMetaData::IsLoop() const
{
	return this->GeneralMetaData.contains("loop");
}
bool MyMetaData::IsFunction() const
{
	return this->GeneralMetaData.contains("function");
}
bool MyMetaData::IsClass() const
{
	return this->GeneralMetaData.contains("class");
}

bool MyMetaData::HasVariable(const std::string& variable) const
{
	return this->GeneralMetaData.contains(variable);
}

const std::wstring& MyMetaData::GetLoop() const
{
	return this->GeneralMetaData.at("loop");
}
const std::wstring& MyMetaData::GetFunction() const
{
	return this->GeneralMetaData.at("function");
}
std::vector<MyFunctionDef*> MyMetaData::GetFunctions(MyObjectStorage* storage) const
{
	if (!this->IsFunction()) return {};
	const std::vector<MyFunctionDef*>& functions = storage->GetFunctionsByName(this->GetFunction());
	if (!this->GeneralMetaData.contains("function-stack-index")) return functions;
	celestial_stack_id stack_index = std::stoul(this->GeneralMetaData.at("function-stack-index"));
	return Stream(functions).Filter([&](const MyFunctionDef* function) { return storage->GetLayerScopeFromObject(*function)->StackFrameIndex == stack_index; }).Collect();
}
std::vector<const MyFunctionDef*> MyMetaData::GetFunctions(const MyObjectStorage* storage) const
{
	if (!this->IsFunction()) return {};
	const std::vector<const MyFunctionDef*>& functions = storage->GetFunctionsByName(this->GetFunction());
	if (!this->GeneralMetaData.contains("function-stack-index")) return functions;
	celestial_stack_id stack_index = std::stoul(this->GeneralMetaData.at("function-stack-index"));
	return Stream(functions).Filter([&](const MyFunctionDef* function) { return storage->GetLayerScopeFromObject(*function)->StackFrameIndex == stack_index; }).Collect();
}
const std::wstring& MyMetaData::GetClass() const
{
	return this->GeneralMetaData.at("class");
}
MyClassDef* MyMetaData::GetClass(MyObjectStorage* storage) const
{
	return (this->IsClass()) ? storage->GetClassByName(this->GetClass()) : nullptr;
}
const MyClassDef* MyMetaData::GetClass(const MyObjectStorage* storage) const
{
	return (this->IsClass()) ? storage->GetClassByName(this->GetClass()) : nullptr;
}

MyMetaData MyMetaData::SetFunction(const std::wstring& function_name, celestial_stack_id stack_index) const
{
	MyMetaData meta(*this);
	meta.GeneralMetaData["function"] = function_name;
	meta.GeneralMetaData["function-stack-index"] = std::to_wstring(stack_index);
	return meta;
}
MyMetaData MyMetaData::ClearFunction() const
{
	MyMetaData meta(*this);
	meta.GeneralMetaData.erase("function");
	meta.GeneralMetaData.erase("function-stack-index");
	return meta;
}
MyMetaData MyMetaData::SetClass(const std::wstring& class_name) const
{
	MyMetaData meta(*this);
	meta.GeneralMetaData["class"] = class_name;
	return meta;
}
MyMetaData MyMetaData::ClearClass() const
{
	MyMetaData meta(*this);
	meta.GeneralMetaData.erase("class");
	return meta;
}
MyMetaData MyMetaData::SetLoop(const std::wstring& loop) const
{
	MyMetaData meta(*this);
	meta.GeneralMetaData["loop"] = loop;
	return meta;
}
MyMetaData MyMetaData::ClearLoop() const
{
	MyMetaData meta(*this);
	meta.GeneralMetaData.erase("loop");
	return meta;
}
MyMetaData MyMetaData::SetVariable(const std::string& key, const std::wstring& value) const
{
	MyMetaData meta(*this);
	meta.GeneralMetaData[key] = value;
	return meta;
}
MyMetaData MyMetaData::DeleteVariable(const std::string& key) const
{
	MyMetaData meta(*this);
	meta.GeneralMetaData.erase(key);
	return meta;
}

std::wostream& operator<< (std::wostream& wos, const MyMetaData& meta)
{
	for (const auto& [key, value] : meta.GeneralMetaData) wos << '[' << key.c_str() << "]: " << value;
	return wos;
}