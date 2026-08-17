#include "../../../Headers/Compiletime/Storage/FunctionalObject.h"

#include "../../../Headers/Utility/Stream.h"

MyFunctionalObject::MyFunctionalObject(const MyClassDef& class_, const MyLayerScope& source_layer) : Data(class_), SourceLayer(&source_layer) {}
MyFunctionalObject::MyFunctionalObject(const MyFunctionDef& function, const MyLayerScope& source_layer) : Data(std::list({ function })), SourceLayer(&source_layer) {}
MyFunctionalObject::MyFunctionalObject(MyModuleObject* module_, const MyLayerScope& source_layer) : Data(module_), SourceLayer(&source_layer) {}
MyFunctionalObject::MyFunctionalObject(const MyNamespaceDef& namespace_, const MyLayerScope& source_layer) : Data(namespace_), SourceLayer(&source_layer) {}
MyFunctionalObject::MyFunctionalObject(const MyEnumDef& enum_, const MyLayerScope& source_layer) : Data(enum_), SourceLayer(&source_layer) {}

bool MyFunctionalObject::IsClass() const
{
	return this->Data.index() == 0;
}
bool MyFunctionalObject::IsFunction() const
{
	return this->Data.index() == 1;
}
bool MyFunctionalObject::IsModule() const
{
	return this->Data.index() == 2;
}
bool MyFunctionalObject::IsNamespace() const
{
	return this->Data.index() == 3;
}
bool MyFunctionalObject::IsEnum() const
{
	return this->Data.index() == 4;
}

bool MyFunctionalObject::IsName(const std::wstring& name) const
{
	switch (this->Data.index())
	{
		case 0:
			return std::get<MyClassDef>(this->Data).IsName(name);
		case 1:
			return Stream(std::get<std::list<MyFunctionDef>>(this->Data)).Filter([&](const MyFunctionDef& function) { return function.GetFunctionName() == name; }).Any();
		case 2:
			return std::get<MyModuleObject*>(this->Data)->GetName() == name;
		case 3:
			return std::get<MyNamespaceDef>(this->Data).GetName() == name;
		case 4:
			return std::get<MyEnumDef>(this->Data).GetName() == name;
		default:
			throw std::runtime_error("You shouldn't be here");
	}
}

MyFunctionDef* MyFunctionalObject::AppendFunction(const MyFunctionDef& function)
{
	if (!this->IsFunction()) throw std::runtime_error("Not a function");
	std::list<MyFunctionDef>& functions = std::get<std::list<MyFunctionDef>>(this->Data);
	for (MyFunctionDef& func : functions) if (func == function) return &func;
	functions.push_back(function);
	return &functions.back();
}

const std::wstring& MyFunctionalObject::GetName() const
{
	switch (this->Data.index())
	{
		case 0:
			return *std::get<MyClassDef>(this->Data).GetClassNames().begin();
		case 1:
			return std::get<std::list<MyFunctionDef>>(this->Data).front().GetFunctionName();
		case 2:
			return std::get<MyModuleObject*>(this->Data)->GetName();
		case 3:
			return std::get<MyNamespaceDef>(this->Data).GetName();
		case 4:
			return std::get<MyEnumDef>(this->Data).GetName();
		default:
			throw std::runtime_error("You shouldn't be here");
	}
}
std::set<std::wstring> MyFunctionalObject::GetNames() const
{
	switch (this->Data.index())
	{
		case 0:
			return std::get<MyClassDef>(this->Data).GetClassNames();
		case 1:
			return Stream(std::get<std::list<MyFunctionDef>>(this->Data)).Transform([](const MyFunctionDef& function) { return function.GetFunctionName(); }).Collect<std::set<std::wstring>>();
		case 2:
			return { std::get<MyModuleObject*>(this->Data)->GetName() };
		case 3:
			return { std::get<MyNamespaceDef>(this->Data).GetName() };
		case 4:
			return { std::get<MyEnumDef>(this->Data).GetName() };
		default:
			throw std::runtime_error("You shouldn't be here");
	}
}

MyClassDef& MyFunctionalObject::GetClass()
{
	return std::get<MyClassDef>(this->Data);
}
const MyClassDef& MyFunctionalObject::GetClass() const
{
	return std::get<MyClassDef>(this->Data);
}

std::vector<MyFunctionDef> MyFunctionalObject::GetFunctions() const
{
	return Stream(std::get<std::list<MyFunctionDef>>(this->Data)).Collect<std::vector<MyFunctionDef>>();
}
std::vector<MyFunctionDef*> MyFunctionalObject::GetFunctionsPtr()
{
	std::vector<MyFunctionDef*> functions;
	for (MyFunctionDef& func : std::get<std::list<MyFunctionDef>>(this->Data)) functions.push_back(&func);
	return functions;
}
std::vector<const MyFunctionDef*> MyFunctionalObject::GetFunctionsPtr() const
{
	std::vector<const MyFunctionDef*> functions;
	for (const MyFunctionDef& func : std::get<std::list<MyFunctionDef>>(this->Data)) functions.push_back(&func);
	return functions;
}

MyModuleObject* MyFunctionalObject::GetModule() const
{
	return std::get<MyModuleObject*>(this->Data);
}

MyNamespaceDef& MyFunctionalObject::GetNamespace()
{
	return std::get<MyNamespaceDef>(this->Data);
}
const MyNamespaceDef& MyFunctionalObject::GetNamespace() const
{
	return std::get<MyNamespaceDef>(this->Data);
}

MyEnumDef& MyFunctionalObject::GetEnum()
{
	return std::get<MyEnumDef>(this->Data);
}
const MyEnumDef& MyFunctionalObject::GetEnum() const
{
	return std::get<MyEnumDef>(this->Data);
}