#include "../../../Headers/Compiletime/Objects/GeneralObject.h"

#include "../../../Headers/Compiletime/Storage/StoredObject.h"
#include "../../../Headers/Compiletime/Storage/FunctionalObject.h"
#include "../../../Headers/Utility/Stream.h"

MyGeneralObject::MyGeneralObject() : Data(static_cast<void*>(nullptr)) {}
MyGeneralObject::MyGeneralObject(MyStoredObject* variable) : Data(variable) {}
MyGeneralObject::MyGeneralObject(MyFunctionalObject* functional)
{
	if (functional->IsClass()) this->Data = &functional->GetClass();
	else if (functional->IsFunction()) this->Data = functional->GetFunctionsPtr();
	else if (functional->IsModule()) this->Data = functional->GetModule();
	else if (functional->IsNamespace()) this->Data = &functional->GetNamespace();
	else if (functional->IsEnum()) this->Data = &functional->GetEnum();
	else this->Data = static_cast<void*>(nullptr);
}
MyGeneralObject::MyGeneralObject(MyClassDef* cls) : Data(cls) {}
MyGeneralObject::MyGeneralObject(MyFunctionDef* function) : Data(std::vector({ function })) {}
MyGeneralObject::MyGeneralObject(const std::vector<MyFunctionDef*>& functions) : Data(functions) {}
MyGeneralObject::MyGeneralObject(MyModuleObject* module_) : Data(module_) {}
MyGeneralObject::MyGeneralObject(MyNamespaceDef* namespace_) : Data(namespace_) {}
MyGeneralObject::MyGeneralObject(MyEnumDef* enum_) : Data(enum_) {}
MyGeneralObject::MyGeneralObject(const MyPrimitiveConstant& constant) : Data(constant) {}
MyGeneralObject::MyGeneralObject(const MyEnumConstant& constant) : Data(constant) {}
MyGeneralObject::MyGeneralObject(const MyTypeDef& type) : Data(type) {}
MyGeneralObject::MyGeneralObject(const MyGrammarParseTree::MyTreeNode* node) : Data(node) {}

bool MyGeneralObject::IsEmpty() const
{
	return this->Data.index() == 0;
}
bool MyGeneralObject::IsStorable() const
{
	return this->IsVariable() || this->IsPrimitiveConstant();
}
bool MyGeneralObject::IsVariable() const
{
	return this->Data.index() == 1;
}
bool MyGeneralObject::IsClass() const
{
	return this->Data.index() == 2;
}
bool MyGeneralObject::IsFunction() const
{
	return this->Data.index() == 3;
}
bool MyGeneralObject::IsModule() const
{
	return this->Data.index() == 4;
}
bool MyGeneralObject::IsNamespace() const
{
	return this->Data.index() == 5;
}
bool MyGeneralObject::IsEnum() const
{
	return this->Data.index() == 6;
}
bool MyGeneralObject::IsPrimitiveConstant() const
{
	return this->Data.index() == 7;
}
bool MyGeneralObject::IsEnumConstant() const
{
	return this->Data.index() == 8;
}
bool MyGeneralObject::IsType() const
{
	return this->Data.index() == 9;
}
bool MyGeneralObject::IsNode() const
{
	return this->Data.index() == 10;
}

MyStoredObject* MyGeneralObject::GetVariable() const
{
	return std::get<MyStoredObject*>(this->Data);
}
MyClassDef* MyGeneralObject::GetClass() const
{
	return std::get<MyClassDef*>(this->Data);
}
MyFunctionDef* MyGeneralObject::GetFunction() const
{
	return std::get<std::vector<MyFunctionDef*>>(this->Data).front();
}
const std::vector<MyFunctionDef*>& MyGeneralObject::GetFunctions() const
{
	return std::get<std::vector<MyFunctionDef*>>(this->Data);
}
MyModuleObject* MyGeneralObject::GetModule() const
{
	return std::get<MyModuleObject*>(this->Data);
}
MyNamespaceDef* MyGeneralObject::GetNamespace() const
{
	return std::get<MyNamespaceDef*>(this->Data);
}
MyEnumDef* MyGeneralObject::GetEnum() const
{
	return std::get<MyEnumDef*>(this->Data);
}
const MyPrimitiveConstant& MyGeneralObject::GetPrimitiveConstant() const
{
	return std::get<MyPrimitiveConstant>(this->Data);
}
const MyEnumConstant& MyGeneralObject::GetEnumConstant() const
{
	return std::get<MyEnumConstant>(this->Data);
}
const MyTypeDef& MyGeneralObject::GetType() const
{
	return std::get<MyTypeDef>(this->Data);
}
const MyGrammarParseTree::MyTreeNode* MyGeneralObject::GetNode() const
{
	return std::get<const MyGrammarParseTree::MyTreeNode*>(this->Data);
}

MyTypeDef MyGeneralObject::GetCalculatedType() const
{
	switch (this->Data.index())
	{
		case 1:
			return std::get<MyStoredObject*>(this->Data)->GetType();
		case 2:
			return MyTypeDef::TYPE();
		case 3:
			return MyTypeDef::FUNCTION();
		case 4:
			return MyTypeDef::MODULE();
		case 5:
			return MyTypeDef::NAMESPACE();
		case 6:
			return MyTypeDef::ENUM();
		case 7:
			return std::get<MyPrimitiveConstant>(this->Data).GetType();
		case 8:
			return std::get<MyEnumConstant>(this->Data).GetType();
		case 9:
			return MyTypeDef::TYPE();
		default:
			return MyTypeDef::NONE();
	}
}
std::set<std::wstring> MyGeneralObject::GetCalculatedNames() const
{
	switch (this->Data.index())
	{
		case 1:
			return std::get<MyStoredObject*>(this->Data)->GetNames();
		case 2:
			return std::get<MyClassDef*>(this->Data)->GetClassNames();
		case 3:
			return Stream(std::get<std::vector<MyFunctionDef*>>(this->Data)).Transform([](const MyFunctionDef* function) { return function->GetFunctionName(); }).Collect<std::set<std::wstring>>();
		case 4:
			return { std::get<MyModuleObject*>(this->Data)->GetName() };
		case 5:
			return { std::get<MyNamespaceDef*>(this->Data)->GetName() };
		case 6:
			return { std::get<MyEnumDef*>(this->Data)->GetName() };
		default:
			throw std::runtime_error("Unnameable object");
	}
}
MyAccessQualifiers MyGeneralObject::GetCalculatedAccess(std::vector<MyAccessQualifiers>* function_access) const
{
	switch (this->Data.index())
	{
		case 1:
			return std::get<MyStoredObject*>(this->Data)->GetAccessQualifiers();
		case 2:
			return std::get<MyClassDef*>(this->Data)->GetAccessQualifiers();
		case 3:
		{
			const std::vector<MyFunctionDef*>& functions = std::get<std::vector<MyFunctionDef*>>(this->Data);
			if (function_access != nullptr) Stream(functions).Transform([](const MyFunctionDef* function) { return function->GetAccessQualifiers(); }).Populate(*function_access);
			return functions.front()->GetAccessQualifiers();
		}
		case 4:
			return std::get<MyModuleObject*>(this->Data)->GetAccessQualifiers();
		case 5:
			return std::get<MyModuleObject*>(this->Data)->GetAccessQualifiers();
		case 6:
			return std::get<MyEnumDef*>(this->Data)->GetAccessQualifiers();
		default:
			return MyAccessQualifiers();
	}
}

MyGeneralObject::operator MyStoredObject* () const
{
	return this->GetVariable();
}
MyGeneralObject::operator MyClassDef* () const
{
	return this->GetClass();
}
MyGeneralObject::operator const std::vector<MyFunctionDef*>& () const
{
	return this->GetFunctions();
}
MyGeneralObject::operator MyModuleObject* () const
{
	return this->GetModule();
}
MyGeneralObject::operator MyNamespaceDef* () const
{
	return this->GetNamespace();
}
MyGeneralObject::operator MyEnumDef* () const
{
	return this->GetEnum();
}
MyGeneralObject::operator const MyPrimitiveConstant& () const
{
	return this->GetPrimitiveConstant();
}
MyGeneralObject::operator const MyEnumConstant& () const
{
	return this->GetEnumConstant();
}
MyGeneralObject::operator const MyTypeDef& () const
{
	return this->GetType();
}
MyGeneralObject::operator const MyGrammarParseTree::MyTreeNode* () const
{
	return this->GetNode();
}