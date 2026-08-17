#pragma once

#include <list>
#include <map>
#include <filesystem>
#include <vector>

#include "../../Utility/StandardUtil.h"
#include "StoredObject.h"
#include "FunctionalObject.h"
#include "../Objects/EnumDef.h"

class MyObjectStorage
{
public:
	class MyAttributeInfo
	{
	public:
		MyGeneralObject Base;
		MyTypeDef BaseType;
		MyAccessQualifiers BaseAccess;
		const MyLayerScope* BaseLayer;
	};

	struct MyTypeAliasInfo
	{
		bool IsExplicit;
		MyTypeDef TypeDef;

		MyTypeAliasInfo(const MyTypeDef& type_def, bool is_explicit);
	};

	static inline celestial_stack_id GlobalStackFrameIndex = 1;
private:
	class MyLayerAllocation
	{
	public:
		std::list<MyStoredObject> StorableAllocation;
		std::list<MyFunctionalObject> FunctionalAllocation;
		std::map<std::wstring, MyTypeAliasInfo> TypeAliases;
	};

	void AddVariableToLayer(const MyStoredObject* variable, const MyLayerScope* layer);

	static inline celestial_stack_id NextStackFrameIndex = GlobalStackFrameIndex;

	std::unordered_map<const MyLayerScope*, MyLayerAllocation> Allocations;
	std::vector<const MyLayerScope*> ScopeFrames;
	std::list<MyLayerScope> AllScopeFrames;
public:
	void DequeueLayerScope(celestial_instruction_stack& instructions);

	void Destroy(const std::wstring& name);

	bool ObjectExistsWithName(const std::wstring& name) const;

	bool CanLayerAccess(const MyLayerScope& this_layer, const MyLayerScope& target_layer, MyAccessQualifiers::Qualifiers access) const;

	celestial_size_t GetStackFrameAllocatedSize(const MyLayerScope& scope) const;

	const MyLayerScope& GetTopLayerScope() const;

	MyTypeAliasInfo& CreateTypeAlias(const std::wstring& name, const MyTypeDef& type, bool is_explicit);

	MyStoredObject* CreateTemporary(const MyTypeDef& type, MyAccessQualifiers access, ConditionFlags cond, celestial_instruction_stack& instructions);

	MyStoredObject* Store(const std::wstring& name, const MyTypeDef& type, MyAccessQualifiers access, ConditionFlags cond, celestial_instruction_stack& instructions);
	MyStoredObject* Store(const std::set<std::wstring>& names, const MyTypeDef& type, MyAccessQualifiers access, ConditionFlags cond, celestial_instruction_stack& instructions);
	MyClassDef* Store(const MyClassDef& class_);
	MyFunctionDef* Store(const MyFunctionDef& function);
	MyModuleObject* Store(MyModuleObject* module_);
	MyNamespaceDef* Store(const MyNamespaceDef& namespace_);
	MyEnumDef* Store(const MyEnumDef& enum_);

	MyStoredObject* HeapStore(const std::wstring& name, const MyTypeDef& type, MyAccessQualifiers access, ConditionFlags cond, celestial_instruction_stack& instructions);
	MyStoredObject* HeapStore(const std::set<std::wstring>& names, const MyTypeDef& type, MyAccessQualifiers access, ConditionFlags cond, celestial_instruction_stack& instructions);

	MyStoredObject* GetVariableByName(const std::wstring& name);
	const MyStoredObject* GetVariableByName(const std::wstring& name) const;

	MyClassDef* GetClassByName(const std::wstring& name);
	const MyClassDef* GetClassByName(const std::wstring& name) const;

	MyEnumDef* GetEnumByName(const std::wstring& name);
	const MyEnumDef* GetEnumByName(const std::wstring& name) const;

	std::vector<MyFunctionDef*> GetFunctionsByName(const std::wstring& name);
	std::vector<const MyFunctionDef*> GetFunctionsByName(const std::wstring& name) const;

	MyFunctionalObject* GetFunctionalByName(const std::wstring& name);
	const MyFunctionalObject* GetFunctionalByName(const std::wstring& name) const;

	MyGeneralObject GetObjectByName(const std::wstring& name);

	const MyTypeAliasInfo* GetTypeAliasByName(const std::wstring& name) const;

	MyStoredObject* GetVariableByNameAndLayer(const std::wstring& name, const MyLayerScope& layer);
	const MyStoredObject* GetVariableByNameAndLayer(const std::wstring& name, const MyLayerScope& layer) const;

	const MyLayerScope* EnqueueLayerScope(size_t line_number, const std::wstring& program_line, const std::wstring& module_name, const std::filesystem::path& file_path, const MyFunctionSignature& function_signature);
	const MyLayerScope* EnqueueLayerScope(size_t line_number, const std::wstring& program_line, const std::wstring& module_name, const std::filesystem::path& file_path, const MyClassDef& class_def);
	const MyLayerScope* EnqueueLayerScope(size_t line_number, const std::wstring& program_line, const std::wstring& module_name, const std::filesystem::path& file_path, const MyNamespaceDef& namespace_def);
	const MyLayerScope* EnqueueLayerScope(size_t line_number, const std::wstring& program_line, const std::wstring& module_name, const std::filesystem::path& file_path, const MyModuleObject& module_obj);
	const MyLayerScope* EnqueueLayerScope(size_t line_number, const std::wstring& program_line, const std::wstring& module_name, const std::filesystem::path& file_path, const MyEnumDef& enum_def);

	const MyLayerScope* GetLayerScopeFromObject(const MyFunctionDef& def) const;
	const MyLayerScope* GetLayerScopeFromObject(const MyClassDef& def) const;
	const MyLayerScope* GetLayerScopeFromObject(const MyNamespaceDef& def) const;
	const MyLayerScope* GetLayerScopeFromObject(const MyModuleObject& def) const;
	const MyLayerScope* GetLayerScopeFromObject(const MyEnumDef& def) const;

	const MyLayerScope* GetLayerScopeOfObject(const MyFunctionDef& def) const;
	const MyLayerScope* GetLayerScopeOfObject(const MyClassDef& def) const;
	const MyLayerScope* GetLayerScopeOfObject(const MyNamespaceDef& def) const;
	const MyLayerScope* GetLayerScopeOfObject(const MyModuleObject& def) const;
	const MyLayerScope* GetLayerScopeOfObject(const MyEnumDef& def) const;

	std::vector<MyGeneralObject> GetAllObjectsAccessableByLayer(const MyLayerScope& layer);
	std::vector<MyGeneralObject> GetAllObjectsInLayer(const MyLayerScope& layer);

	MyErrorTraceback GetCurrentTraceback() const;

	BooleanResult<MyAttributeInfo> GetAttributeFromObject(const MyGeneralObject& object, const std::vector<std::wstring>& attribute_name, std::vector<MyFunctionDef*>* bound_functions = nullptr, std::vector<std::vector<MyGenericConstraint>>* constraints = nullptr);
	BooleanResult<MyAttributeInfo> GetStaticAttributeFromObject(const MyGeneralObject& object, const std::vector<std::wstring>& attribute_name, std::vector<MyFunctionDef*>* bound_functions = nullptr, std::vector<std::vector<MyGenericConstraint>>* constraints = nullptr);

	const std::list<MyLayerScope>& GetAllScopeFrames() const;
};