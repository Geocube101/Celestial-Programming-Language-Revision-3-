#pragma once

#include <variant>

#include "ConstantObject.h"
#include "../Objects/ModuleObject.h"
#include "../Objects/NamespaceDef.h"

class MyClassDef;
class MyFunctionDef;
class MyStoredObject;
class MyFunctionalObject;
class MyTypeDef;
class MyEnumDef;

class MyGeneralObject
{
private:
	std::variant<void*, MyStoredObject*, MyClassDef*, std::vector<MyFunctionDef*>, MyModuleObject*, MyNamespaceDef*, MyEnumDef*, MyPrimitiveConstant, MyEnumConstant, MyTypeDef, const MyGrammarParseTree::MyTreeNode*> Data;
public:
	MyGeneralObject();
	MyGeneralObject(MyStoredObject* variable);
	MyGeneralObject(MyFunctionalObject* functional);
	MyGeneralObject(MyClassDef* cls);
	MyGeneralObject(MyFunctionDef* function);
	MyGeneralObject(const std::vector<MyFunctionDef*>& functions);
	MyGeneralObject(MyModuleObject* module_);
	MyGeneralObject(MyNamespaceDef* namespace_);
	MyGeneralObject(MyEnumDef* enum_);
	MyGeneralObject(const MyPrimitiveConstant& constant);
	MyGeneralObject(const MyEnumConstant& constant);
	MyGeneralObject(const MyTypeDef& type);
	MyGeneralObject(const MyGrammarParseTree::MyTreeNode* node);

	bool IsEmpty() const;
	bool IsStorable() const;
	bool IsVariable() const;
	bool IsClass() const;
	bool IsFunction() const;
	bool IsModule() const;
	bool IsNamespace() const;
	bool IsEnum() const;
	bool IsPrimitiveConstant() const;
	bool IsEnumConstant() const;
	bool IsType() const;
	bool IsNode() const;

	MyStoredObject* GetVariable() const;
	MyClassDef* GetClass() const;
	MyFunctionDef* GetFunction() const;
	const std::vector<MyFunctionDef*>& GetFunctions() const;
	MyModuleObject* GetModule() const;
	MyNamespaceDef* GetNamespace() const;
	MyEnumDef* GetEnum() const;
	const MyPrimitiveConstant& GetPrimitiveConstant() const;
	const MyEnumConstant& GetEnumConstant() const;
	const MyTypeDef& GetType() const;
	const MyGrammarParseTree::MyTreeNode* GetNode() const;

	MyTypeDef GetCalculatedType() const;
	std::set<std::wstring> GetCalculatedNames() const;
	MyAccessQualifiers GetCalculatedAccess(std::vector<MyAccessQualifiers>* function_access = nullptr) const;

	explicit operator MyStoredObject* () const;
	explicit operator MyClassDef* () const;
	explicit operator const std::vector<MyFunctionDef*>& () const;
	explicit operator MyModuleObject* () const;
	explicit operator MyNamespaceDef* () const;
	explicit operator MyEnumDef* () const;
	explicit operator const MyPrimitiveConstant& () const;
	explicit operator const MyEnumConstant& () const;
	explicit operator const MyTypeDef& () const;
	explicit operator const MyGrammarParseTree::MyTreeNode* () const;
};