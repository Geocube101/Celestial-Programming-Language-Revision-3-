#pragma once

#include <list>

#include "../Objects/ClassDef.h"
#include "../Objects/Functions.h"
#include "../Objects/ModuleObject.h"
#include "../Objects/NamespaceDef.h"
#include "../Objects/EnumDef.h"
#include "LayerScope.h"

class MyFunctionalObject
{
private:
	std::variant<MyClassDef, std::list<MyFunctionDef>, MyModuleObject*, MyNamespaceDef, MyEnumDef> Data;
	const MyLayerScope* SourceLayer;
public:
	MyFunctionalObject(const MyClassDef& class_, const MyLayerScope& source_layer);
	MyFunctionalObject(const MyFunctionDef& function, const MyLayerScope& source_layer);
	MyFunctionalObject(MyModuleObject* module_, const MyLayerScope& source_layer);
	MyFunctionalObject(const MyNamespaceDef& namespace_, const MyLayerScope& source_layer);
	MyFunctionalObject(const MyEnumDef& enum_, const MyLayerScope& source_layer);

	bool IsClass() const;
	bool IsFunction() const;
	bool IsModule() const;
	bool IsNamespace() const;
	bool IsEnum() const;

	bool IsName(const std::wstring& name) const;

	const std::wstring& GetName() const;
	std::set<std::wstring> GetNames() const;

	MyClassDef& GetClass();
	const MyClassDef& GetClass() const;

	MyFunctionDef* AppendFunction(const MyFunctionDef& function);

	std::vector<MyFunctionDef> GetFunctions() const;
	std::vector<MyFunctionDef*> GetFunctionsPtr();
	std::vector<const MyFunctionDef*> GetFunctionsPtr() const;

	MyModuleObject* GetModule() const;

	MyNamespaceDef& GetNamespace();
	const MyNamespaceDef& GetNamespace() const;

	MyEnumDef& GetEnum();
	const MyEnumDef& GetEnum() const;
};