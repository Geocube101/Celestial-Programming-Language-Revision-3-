#include "../../../Headers/Compiletime/Storage/ObjectStorage.h"

#include "../../../Headers/Utility/Stream.h"
#include "../../../Headers/Compiletime/Result.h"
//#include "../../../Headers/Compiletime/Storage/FunctionalObject.h"
//#include "../../../Headers/Compiletime/Storage/StoredObject.h"

MyObjectStorage::MyTypeAliasInfo::MyTypeAliasInfo(const MyTypeDef& type_def, bool is_explicit) : TypeDef(type_def), IsExplicit(is_explicit) {}

void MyObjectStorage::Destroy(const std::wstring& name)
{
	for (std::vector<const MyLayerScope*>::reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		const MyLayerScope* scope = *iter;
		MyLayerAllocation& allocation = this->Allocations.at(scope);

		for (std::list<MyStoredObject>::iterator iter = allocation.StorableAllocation.begin(); iter != allocation.StorableAllocation.end(); ++iter)
		{
			MyStoredObject& variable = *iter;
			if (!variable.IsName(name)) continue;
			variable.Destroy();
			allocation.StorableAllocation.erase(iter);
			return;
		}

		for (std::list<MyFunctionalObject>::iterator iter = allocation.FunctionalAllocation.begin(); iter != allocation.FunctionalAllocation.end(); ++iter)
		{
			MyFunctionalObject& functional = *iter;
			if (!functional.IsName(name)) continue;
			allocation.FunctionalAllocation.erase(iter);
			return;
		}
	}
}

void MyObjectStorage::AddVariableToLayer(const MyStoredObject* variable, const MyLayerScope* layer)
{
	if (variable == nullptr || layer == nullptr || &variable->GetLayerScope() != layer) throw std::runtime_error("Invalid variable or layer");
	for (MyLayerScope& target : this->AllScopeFrames) if (target.StackFrameIndex == layer->StackFrameIndex) target.AddVariable(variable);
}

void MyObjectStorage::DequeueLayerScope(celestial_instruction_stack& instructions)
{
	this->ScopeFrames.pop_back();
}

bool MyObjectStorage::ObjectExistsWithName(const std::wstring& name) const
{
	for (std::vector<const MyLayerScope*>::const_reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		const MyLayerAllocation& allocation = this->Allocations.at(*iter);
		for (const MyStoredObject& variable : allocation.StorableAllocation) if (variable.IsName(name)) return true;
		for (const MyFunctionalObject& object : allocation.FunctionalAllocation) if (object.IsName(name)) return true;
	}

	return false;
}

bool MyObjectStorage::CanLayerAccess(const MyLayerScope& this_layer, const MyLayerScope& target_layer, MyAccessQualifiers::Qualifiers access) const
{
	switch (access)
	{
		case MyAccessQualifiers::Qualifiers::PUBLIC:
			return true;
		case MyAccessQualifiers::Qualifiers::PROTECTED:
			return this_layer.IsChildOf(target_layer);
		case MyAccessQualifiers::Qualifiers::PRIVATE:
			return this_layer == target_layer;
		case MyAccessQualifiers::Qualifiers::PACKAGED:
			return this_layer.FileName.parent_path() == target_layer.FileName.parent_path();
		case MyAccessQualifiers::Qualifiers::FILED:
			return this_layer.FileName == target_layer.FileName;
		default:
			return false;
	}
}

celestial_size_t MyObjectStorage::GetStackFrameAllocatedSize(const MyLayerScope& scope) const
{
	if (!this->Allocations.contains(&scope)) return 0;
	celestial_size_t size = 0;
	for (const MyStoredObject& variable : this->Allocations.at(&scope).StorableAllocation) size += variable.GetType().GetSize();
	return size;
}

const MyLayerScope& MyObjectStorage::GetTopLayerScope() const
{
	return *this->ScopeFrames.back();
}

MyObjectStorage::MyTypeAliasInfo& MyObjectStorage::CreateTypeAlias(const std::wstring& name, const MyTypeDef& type, bool is_explicit)
{
	const MyLayerScope* layer = this->ScopeFrames.back();
	MyTypeAliasInfo alias(type, is_explicit);
	return (*this->Allocations.at(layer).TypeAliases.insert_or_assign(name, alias).first).second;
}

MyStoredObject* MyObjectStorage::CreateTemporary(const MyTypeDef& type, MyAccessQualifiers access, ConditionFlags cond, celestial_instruction_stack& instructions)
{
	const MyLayerScope* layer = this->ScopeFrames.back();
	std::list<MyStoredObject>& allocation = this->Allocations.at(layer).StorableAllocation;
	MyStoredObject* variable = &allocation.emplace_back(std::format(L"\xff.Temporary.{}", allocation.size()), type, access, *layer);
	this->AddVariableToLayer(variable, layer);
	return variable;
}

MyStoredObject* MyObjectStorage::Store(const std::wstring& name, const MyTypeDef& type, MyAccessQualifiers access, ConditionFlags cond, celestial_instruction_stack& instructions)
{
	const MyLayerScope* layer = this->ScopeFrames.back();
	std::list<MyStoredObject>& allocation = this->Allocations.at(layer).StorableAllocation;
	MyStoredObject* variable = &allocation.emplace_back(name, type, access, *layer);
	this->AddVariableToLayer(variable, layer);
	return variable;
}
MyStoredObject* MyObjectStorage::Store(const std::set<std::wstring>& names, const MyTypeDef& type, MyAccessQualifiers access, ConditionFlags cond, celestial_instruction_stack& instructions)
{
	const MyLayerScope* layer = this->ScopeFrames.back();
	std::list<MyStoredObject>& allocation = this->Allocations.at(layer).StorableAllocation;
	MyStoredObject* variable = &allocation.emplace_back(names, type, access, *layer);
	this->AddVariableToLayer(variable, layer);
	return variable;
}
MyClassDef* MyObjectStorage::Store(const MyClassDef& class_)
{
	const MyLayerScope* layer = this->ScopeFrames.back();
	std::list<MyFunctionalObject>& allocation = this->Allocations.at(layer).FunctionalAllocation;
	return &allocation.emplace_back(class_, *layer).GetClass();
}
MyFunctionDef* MyObjectStorage::Store(const MyFunctionDef& function)
{
	const MyLayerScope* layer = this->ScopeFrames.back();
	std::list<MyFunctionalObject>& allocation = this->Allocations.at(layer).FunctionalAllocation;
	const std::wstring& name = function.GetFunctionName();
	for (MyFunctionalObject& obj : allocation) if (obj.IsFunction() && obj.IsName(name)) return obj.AppendFunction(function);
	return allocation.emplace_back(function, *layer).GetFunctionsPtr().front();
}
MyModuleObject* MyObjectStorage::Store(MyModuleObject* module_)
{
	if (module_ == nullptr) throw std::runtime_error("You shouldn't be here");
	const MyLayerScope* layer = this->ScopeFrames.back();
	std::list<MyFunctionalObject>& allocation = this->Allocations.at(layer).FunctionalAllocation;
	return allocation.emplace_back(module_, *layer).GetModule();
}
MyNamespaceDef* MyObjectStorage::Store(const MyNamespaceDef& namespace_)
{
	const MyLayerScope* layer = this->ScopeFrames.back();
	std::list<MyFunctionalObject>& allocation = this->Allocations.at(layer).FunctionalAllocation;
	return &allocation.emplace_back(namespace_, *layer).GetNamespace();
}
MyEnumDef* MyObjectStorage::Store(const MyEnumDef& enum_)
{
	const MyLayerScope* layer = this->ScopeFrames.back();
	std::list<MyFunctionalObject>& allocation = this->Allocations.at(layer).FunctionalAllocation;
	return &allocation.emplace_back(enum_, *layer).GetEnum();
}

MyStoredObject* MyObjectStorage::HeapStore(const std::wstring& name, const MyTypeDef& type, MyAccessQualifiers access, ConditionFlags cond, celestial_instruction_stack& instructions)
{
	MyStoredObject* pointer = this->Store(name, type.CreatePointer(), access, cond, instructions);

	const MyLayerScope* layer = this->ScopeFrames.back();
	std::list<MyStoredObject>& allocation = this->Allocations.at(layer).StorableAllocation;
	MyStoredObject* variable = &allocation.emplace_back(name, type, access, *layer);
	this->AddVariableToLayer(variable, layer);
	return variable;
}
MyStoredObject* MyObjectStorage::HeapStore(const std::set<std::wstring>& names, const MyTypeDef& type, MyAccessQualifiers access, ConditionFlags cond, celestial_instruction_stack& instructions)
{
	const MyLayerScope* layer = this->ScopeFrames.back();
	std::list<MyStoredObject>& allocation = this->Allocations.at(layer).StorableAllocation;
	MyStoredObject* variable = &allocation.emplace_back(names, type, access, *layer);
	this->AddVariableToLayer(variable, layer);
	return variable;
}

MyStoredObject* MyObjectStorage::GetVariableByName(const std::wstring& name)
{
	for (std::vector<const MyLayerScope*>::reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		std::list<MyStoredObject>& allocation = this->Allocations.at(*iter).StorableAllocation;
		for (MyStoredObject& variable : allocation) if (variable.IsName(name)) return &variable;
	}

	return nullptr;
}
const MyStoredObject* MyObjectStorage::GetVariableByName(const std::wstring& name) const
{
	for (std::vector<const MyLayerScope*>::const_reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		const std::list<MyStoredObject>& allocation = this->Allocations.at(*iter).StorableAllocation;
		for (const MyStoredObject& variable : allocation) if (variable.IsName(name)) return &variable;
	}

	return nullptr;
}

MyClassDef* MyObjectStorage::GetClassByName(const std::wstring& name)
{
	for (std::vector<const MyLayerScope*>::reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		std::list<MyFunctionalObject>& allocation = this->Allocations.at(*iter).FunctionalAllocation;
		for (MyFunctionalObject& object : allocation) if (object.IsClass() && object.IsName(name)) return &object.GetClass();
	}

	return nullptr;
}
const MyClassDef* MyObjectStorage::GetClassByName(const std::wstring& name) const
{
	for (std::vector<const MyLayerScope*>::const_reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		const std::list<MyFunctionalObject>& allocation = this->Allocations.at(*iter).FunctionalAllocation;
		for (const MyFunctionalObject& object : allocation) if (object.IsClass() && object.IsName(name)) return &object.GetClass();
	}

	return nullptr;
}

MyEnumDef* MyObjectStorage::GetEnumByName(const std::wstring& name)
{
	for (std::vector<const MyLayerScope*>::reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		std::list<MyFunctionalObject>& allocation = this->Allocations.at(*iter).FunctionalAllocation;
		for (MyFunctionalObject& object : allocation) if (object.IsEnum() && object.IsName(name)) return &object.GetEnum();
	}
	return nullptr;
}
const MyEnumDef* MyObjectStorage::GetEnumByName(const std::wstring& name) const
{
	for (std::vector<const MyLayerScope*>::const_reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		const std::list<MyFunctionalObject>& allocation = this->Allocations.at(*iter).FunctionalAllocation;
		for (const MyFunctionalObject& object : allocation) if (object.IsEnum() && object.IsName(name)) return &object.GetEnum();
	}
	return nullptr;
}

std::vector<MyFunctionDef*> MyObjectStorage::GetFunctionsByName(const std::wstring& name)
{
	for (std::vector<const MyLayerScope*>::reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		std::list<MyFunctionalObject>& allocation = this->Allocations.at(*iter).FunctionalAllocation;
		for (MyFunctionalObject& object : allocation) if (object.IsFunction() && object.IsName(name)) return object.GetFunctionsPtr();
	}

	return {};
}
std::vector<const MyFunctionDef*> MyObjectStorage::GetFunctionsByName(const std::wstring& name) const
{
	for (std::vector<const MyLayerScope*>::const_reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		const std::list<MyFunctionalObject>& allocation = this->Allocations.at(*iter).FunctionalAllocation;
		for (const MyFunctionalObject& object : allocation) if (object.IsFunction() && object.IsName(name)) return object.GetFunctionsPtr();
	}

	return {};
}

MyFunctionalObject* MyObjectStorage::GetFunctionalByName(const std::wstring& name)
{
	for (std::vector<const MyLayerScope*>::reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		std::list<MyFunctionalObject>& allocation = this->Allocations.at(*iter).FunctionalAllocation;
		for (MyFunctionalObject& object : allocation) if (object.IsName(name)) return &object;
	}

	return nullptr;
}
const MyFunctionalObject* MyObjectStorage::GetFunctionalByName(const std::wstring& name) const
{
	for (std::vector<const MyLayerScope*>::const_reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		const std::list<MyFunctionalObject>& allocation = this->Allocations.at(*iter).FunctionalAllocation;
		for (const MyFunctionalObject& object : allocation) if (object.IsName(name)) return &object;
	}

	return nullptr;
}

MyGeneralObject MyObjectStorage::GetObjectByName(const std::wstring& name)
{
	MyStoredObject* variable;
	MyFunctionalObject* functional;

	if ((variable = this->GetVariableByName(name)) != nullptr) return { variable };
	else if ((functional = this->GetFunctionalByName(name)) != nullptr) return { functional };
	else return {};
}

const MyObjectStorage::MyTypeAliasInfo* MyObjectStorage::GetTypeAliasByName(const std::wstring& name) const
{
	for (std::vector<const MyLayerScope*>::const_reverse_iterator iter = this->ScopeFrames.rbegin(); iter != this->ScopeFrames.rend(); ++iter)
	{
		const std::map<std::wstring, MyTypeAliasInfo>& allocation = this->Allocations.at(*iter).TypeAliases;
		if (allocation.contains(name)) return &allocation.at(name);
	}

	return nullptr;
}

MyStoredObject* MyObjectStorage::GetVariableByNameAndLayer(const std::wstring& name, const MyLayerScope& layer)
{
	const MyLayerScope* current = &layer;

	do
	{
		MyLayerAllocation& allocation = this->Allocations.at(current);
		for (MyStoredObject& obj : allocation.StorableAllocation) if (obj.IsName(name)) return &obj;
	} while ((current = current->ParentScope) != nullptr);

	return nullptr;
}
const MyStoredObject* MyObjectStorage::GetVariableByNameAndLayer(const std::wstring& name, const MyLayerScope& layer) const
{
	const MyLayerScope* current = &layer;

	do
	{
		const MyLayerAllocation& allocation = this->Allocations.at(current);
		for (const MyStoredObject& obj : allocation.StorableAllocation) if (obj.IsName(name)) return &obj;
	} while ((current = current->ParentScope) != nullptr);

	return nullptr;
}

const MyLayerScope* MyObjectStorage::EnqueueLayerScope(size_t line_number, const std::wstring& program_line, const std::wstring& module_name, const std::filesystem::path& file_path, const MyFunctionSignature& function_signature)
{
	MyLayerScope* parent = nullptr;

	if (!this->ScopeFrames.empty())
	{
		const MyLayerScope* top = this->ScopeFrames.back();

		for (MyLayerScope& scope : this->AllScopeFrames)
		{
			if (scope.StackFrameIndex == top->StackFrameIndex)
			{
				parent = &scope;
				break;
			}
		}
	}
	
	const MyLayerScope& layer = this->AllScopeFrames.emplace_back(parent, MyObjectStorage::NextStackFrameIndex++, line_number, 0, program_line, module_name, file_path, function_signature);
	this->ScopeFrames.push_back(&layer);
	this->Allocations[&layer] = { };
	return &layer;
}
const MyLayerScope* MyObjectStorage::EnqueueLayerScope(size_t line_number, const std::wstring& program_line, const std::wstring& module_name, const std::filesystem::path& file_path, const MyClassDef& class_def)
{
	MyLayerScope* parent = nullptr;

	if (!this->ScopeFrames.empty())
	{
		const MyLayerScope* top = this->ScopeFrames.back();

		for (MyLayerScope& scope : this->AllScopeFrames)
		{
			if (scope.StackFrameIndex == top->StackFrameIndex)
			{
				parent = &scope;
				break;
			}
		}
	}

	const MyLayerScope& layer = this->AllScopeFrames.emplace_back(parent, MyObjectStorage::NextStackFrameIndex++, line_number, 0, program_line, module_name, file_path, &class_def);
	this->ScopeFrames.push_back(&layer);
	this->Allocations[&layer] = { };
	return &layer;
}
const MyLayerScope* MyObjectStorage::EnqueueLayerScope(size_t line_number, const std::wstring& program_line, const std::wstring& module_name, const std::filesystem::path& file_path, const MyNamespaceDef& namespace_def)
{
	MyLayerScope* parent = nullptr;

	if (!this->ScopeFrames.empty())
	{
		const MyLayerScope* top = this->ScopeFrames.back();

		for (MyLayerScope& scope : this->AllScopeFrames)
		{
			if (scope.StackFrameIndex == top->StackFrameIndex)
			{
				parent = &scope;
				break;
			}
		}
	}

	const MyLayerScope& layer = this->AllScopeFrames.emplace_back(parent, MyObjectStorage::NextStackFrameIndex++, line_number, 0, program_line, module_name, file_path, &namespace_def);
	this->ScopeFrames.push_back(&layer);
	this->Allocations[&layer] = { };
	return &layer;
}
const MyLayerScope* MyObjectStorage::EnqueueLayerScope(size_t line_number, const std::wstring& program_line, const std::wstring& module_name, const std::filesystem::path& file_path, const MyModuleObject& module_obj)
{
	MyLayerScope* parent = nullptr;

	if (!this->ScopeFrames.empty())
	{
		const MyLayerScope* top = this->ScopeFrames.back();

		for (MyLayerScope& scope : this->AllScopeFrames)
		{
			if (scope.StackFrameIndex == top->StackFrameIndex)
			{
				parent = &scope;
				break;
			}
		}
	}

	const MyLayerScope& layer = this->AllScopeFrames.emplace_back(parent, MyObjectStorage::NextStackFrameIndex++, line_number, 0, program_line, module_name, file_path, &module_obj);
	this->ScopeFrames.push_back(&layer);
	this->Allocations[&layer] = { };
	return &layer;
}
const MyLayerScope* MyObjectStorage::EnqueueLayerScope(size_t line_number, const std::wstring& program_line, const std::wstring& module_name, const std::filesystem::path& file_path, const MyEnumDef& enum_def)
{
	MyLayerScope* parent = nullptr;

	if (!this->ScopeFrames.empty())
	{
		const MyLayerScope* top = this->ScopeFrames.back();

		for (MyLayerScope& scope : this->AllScopeFrames)
		{
			if (scope.StackFrameIndex == top->StackFrameIndex)
			{
				parent = &scope;
				break;
			}
		}
	}

	const MyLayerScope& layer = this->AllScopeFrames.emplace_back(parent, MyObjectStorage::NextStackFrameIndex++, line_number, 0, program_line, module_name, file_path, &enum_def);
	this->ScopeFrames.push_back(&layer);
	this->Allocations[&layer] = { };
	return &layer;
}

const MyLayerScope* MyObjectStorage::GetLayerScopeFromObject(const MyFunctionDef& def) const
{
	for (const MyLayerScope& layer : this->AllScopeFrames) if (layer.LayerSource.index() == 0 && (std::get<MyFunctionSignature>(layer.LayerSource)) == def.GetSignature()) return &layer;
	return nullptr;
}
const MyLayerScope* MyObjectStorage::GetLayerScopeFromObject(const MyClassDef& def) const
{
	for (const MyLayerScope& layer : this->AllScopeFrames) if (layer.LayerSource.index() == 1 && (std::get<const MyClassDef*>(layer.LayerSource)) == &def) return &layer;
	return nullptr;
}
const MyLayerScope* MyObjectStorage::GetLayerScopeFromObject(const MyNamespaceDef& def) const
{
	for (const MyLayerScope& layer : this->AllScopeFrames) if (layer.LayerSource.index() == 2 && (std::get<const MyNamespaceDef*>(layer.LayerSource)) == &def) return &layer;
	return nullptr;
}
const MyLayerScope* MyObjectStorage::GetLayerScopeFromObject(const MyModuleObject& def) const
{
	for (const MyLayerScope& layer : this->AllScopeFrames) if (layer.LayerSource.index() == 3 && (std::get<const MyModuleObject*>(layer.LayerSource)) == &def) return &layer;
	return nullptr;
}
const MyLayerScope* MyObjectStorage::GetLayerScopeFromObject(const MyEnumDef& def) const
{
	for (const MyLayerScope& layer : this->AllScopeFrames) if (layer.LayerSource.index() == 4 && (std::get<const MyEnumDef*>(layer.LayerSource)) == &def) return &layer;
	return nullptr;
}

const MyLayerScope* MyObjectStorage::GetLayerScopeOfObject(const MyFunctionDef& def) const
{
	for (const auto& [layer, allocation] : this->Allocations)
	{
		for (const MyFunctionalObject& object : allocation.FunctionalAllocation)
		{
			if (!object.IsFunction()) continue;
			const std::vector<const MyFunctionDef*>& functions = object.GetFunctionsPtr();
			if (std::find(functions.begin(), functions.end(), &def) != functions.end()) return layer;
		}
	}

	return nullptr;
}
const MyLayerScope* MyObjectStorage::GetLayerScopeOfObject(const MyClassDef& def) const
{
	for (const auto& [layer, allocation] : this->Allocations)
	{
		for (const MyFunctionalObject& object : allocation.FunctionalAllocation)
		{
			if (object.IsClass() && &object.GetClass() == &def) return layer;
		}
	}

	return nullptr;
}
const MyLayerScope* MyObjectStorage::GetLayerScopeOfObject(const MyNamespaceDef& def) const
{
	for (const auto& [layer, allocation] : this->Allocations)
	{
		for (const MyFunctionalObject& object : allocation.FunctionalAllocation)
		{
			if (object.IsNamespace() && &object.GetNamespace() == &def) return layer;
		}
	}

	return nullptr;
}
const MyLayerScope* MyObjectStorage::GetLayerScopeOfObject(const MyModuleObject& def) const
{
	for (const auto& [layer, allocation] : this->Allocations)
	{
		for (const MyFunctionalObject& object : allocation.FunctionalAllocation)
		{
			if (object.IsModule() && object.GetModule() == &def) return layer;
		}
	}

	return nullptr;
}
const MyLayerScope* MyObjectStorage::GetLayerScopeOfObject(const MyEnumDef& def) const
{
	for (const auto& [layer, allocation] : this->Allocations)
	{
		for (const MyFunctionalObject& object : allocation.FunctionalAllocation)
		{
			if (object.IsEnum() && &object.GetEnum() == &def) return layer;
		}
	}

	return nullptr;
}

MyErrorTraceback MyObjectStorage::GetCurrentTraceback() const
{
	MyErrorTraceback tb;
	for (const MyLayerScope* layer : this->ScopeFrames) tb.Append(layer->FileName, layer->ProgramLine, layer->LineNumber, layer->CharacterOffset);
	return MyErrorTraceback();
}

std::vector<MyGeneralObject> MyObjectStorage::GetAllObjectsAccessableByLayer(const MyLayerScope& layer)
{
	std::vector<MyGeneralObject> objects;
	const MyLayerScope* current = &layer;

	do
	{
		if (!this->Allocations.contains(current)) continue;
		MyLayerAllocation& allocation = this->Allocations.at(current);
		for (MyStoredObject& object : allocation.StorableAllocation) objects.push_back(&object);
		for (MyFunctionalObject& object : allocation.FunctionalAllocation) objects.push_back(&object);
	}
	while ((current = current->ParentScope) != nullptr);

	return objects;
}

std::vector<MyGeneralObject> MyObjectStorage::GetAllObjectsInLayer(const MyLayerScope& layer)
{
	if (!this->Allocations.contains(&layer)) return {};
	MyLayerAllocation& allocation = this->Allocations.at(&layer);
	std::vector<MyGeneralObject> objects;
	for (MyStoredObject& object : allocation.StorableAllocation) objects.push_back(&object);
	for (MyFunctionalObject& object : allocation.FunctionalAllocation) objects.push_back(&object);
	return objects;
}

BooleanResult<MyObjectStorage::MyAttributeInfo> MyObjectStorage::GetAttributeFromObject(const MyGeneralObject& object, const std::vector<std::wstring>& attribute_name, std::vector<MyFunctionDef*>* bound_functions, std::vector<std::vector<MyGenericConstraint>>* constraints)
{
	const MyTypeDef& object_type = object.GetCalculatedType();

	if (object.IsVariable())
	{
		MyClassDef* cls = object_type.GetClassDef();
		if (cls == nullptr) return CompileError::CorruptError::CorruptClassError(object_type.ToString(), this->GetCurrentTraceback());
		else return this->GetStaticAttributeFromObject({ cls }, attribute_name, bound_functions, constraints);
	}
	else return MyCompileError::AttributeException(L"Left hand object of type [ " + object_type.ToString() + L" ] is static", this->GetCurrentTraceback());
}
BooleanResult<MyObjectStorage::MyAttributeInfo> MyObjectStorage::GetStaticAttributeFromObject(const MyGeneralObject& object, const std::vector<std::wstring>& attribute_name, std::vector<MyFunctionDef*>* bound_functions, std::vector<std::vector<MyGenericConstraint>>* constraints)
{
	const MyTypeDef& object_type = object.GetCalculatedType();
	const std::wstring& attribute_base = attribute_name.at(0);
	
	if (object.IsNamespace())
	{
		MyNamespaceDef* attribute = object.GetNamespace();
		const std::vector<MyGeneralObject>& children = attribute->GetChildObjects(attribute_base, this);
		if (children.empty()) return MyCompileError::AttributeException(L"Object of type [ " + object_type.ToString() + L" ] has no attribute with literal ID [ " + attribute_base + L" ]", this->GetCurrentTraceback());
		else if (Stream(children).All([](const MyGeneralObject& child) { return child.IsFunction(); }))
		{
			std::cout << "FUNCTIONS\n";
		}
		else if (children.size() > 1) return MyCompileError::AttributeException(L"Object of type [ " + object_type.ToString() + L" ] has multiple attributes with literal ID [ " + attribute_base + L" ]", this->GetCurrentTraceback());
		const MyGeneralObject& child = children[0];
		const MyTypeDef& child_type = child.GetCalculatedType();
		const MyAccessQualifiers& child_access = child.GetCalculatedAccess();
		const MyLayerScope* child_layer = this->GetLayerScopeFromObject(*attribute);
		return MyAttributeInfo{ .Base = child, .BaseType = child_type, .BaseAccess = child_access, .BaseLayer = child_layer };
	}
	else if (object.IsType() || object.IsClass())
	{
		MyClassDef* attribute = object.GetClass();

		if (attribute_name.at(0) == L"operator")
		{
			const std::wstring& op = attribute_name.at(1);
			const std::wstring& operator_name = attribute->GetOperatorNameFor(op);
			const MyClassDef::MyBoundAttribute* child = attribute->GetAttribute(operator_name);
			if (child == nullptr) return MyCompileError::AttributeException(L"Object of type [ " + object_type.ToString() + L" ] has no attribute with literal ID [ " + attribute_base + L" " + op + L" ]", this->GetCurrentTraceback());
			std::vector<MyFunctionDef*> functions = child->GetFunctions();
			if (bound_functions != nullptr) *bound_functions = functions;
			const MyGeneralObject& true_child = functions.front();
			const MyTypeDef& child_type = true_child.GetCalculatedType();
			const MyAccessQualifiers& child_access = true_child.GetCalculatedAccess();
			const MyLayerScope* child_layer = this->GetLayerScopeFromObject(*attribute);
			if (constraints != nullptr) *constraints = child->GetConstraints();
			return MyAttributeInfo{ .Base = functions, .BaseType = child_type, .BaseAccess = child_access, .BaseLayer = child_layer };
		}

		MyClassDef::MyBoundAttribute* child = attribute->GetAttribute(attribute_base);
		MyGeneralObject true_child;
		if (child == nullptr) return MyCompileError::AttributeException(L"Object of type [ " + object_type.ToString() + L" ] has no attribute with literal ID [ " + attribute_base + L" ]", this->GetCurrentTraceback());
		else if (child->Size() > 1 && !child->IsFunction()) return MyCompileError::AttributeException(L"Object of type [ " + object_type.ToString() + L" ] has multiple attributes with literal ID [ " + attribute_base + L" ]", this->GetCurrentTraceback());
		else if (child->IsClass()) true_child = child->GetClass();
		else if (child->IsNamespace()) true_child = child->GetNamespace();
		else if (child->IsProperty()) true_child = child->GetProperty()->GetPropertyWrapper(this);
		else if (child->IsFunction())
		{
			std::vector<MyFunctionDef*> functions = child->GetFunctions();
			if (bound_functions != nullptr) *bound_functions = functions;
			true_child = functions;
		}
		else return MyCompileError::AttributeException(L"Unattributable attribute [ " + attribute_base + L" ]", this->GetCurrentTraceback());
		const MyTypeDef& child_type = true_child.GetCalculatedType();
		const MyAccessQualifiers& child_access = true_child.GetCalculatedAccess();
		const MyLayerScope* child_layer = this->GetLayerScopeFromObject(*attribute);
		if (constraints != nullptr) *constraints = child->GetConstraints();
		return MyAttributeInfo{ .Base = true_child, .BaseType = child_type, .BaseAccess = child_access, .BaseLayer = child_layer };
	}
	else if (object.IsModule())
	{
		throw std::runtime_error("Not implemented");
	}
	else if (object.IsEnum())
	{
		MyEnumDef* enum_def = object.GetEnum();
		const MyLayerScope* child_layer = this->GetLayerScopeFromObject(*enum_def);
		const MyEnumConstant* enum_value = enum_def->GetEnumValue(attribute_base);
		if (enum_value == nullptr) return MyCompileError::AttributeException(L"Enum with literal ID [ " + enum_def->GetName() + L" ] has no named value [ " + attribute_base + L" ]", this->GetCurrentTraceback());
		return MyAttributeInfo{ .Base = *enum_value, .BaseType = MyTypeDef::CreateFromEnumDef(enum_def), .BaseAccess = {MyAccessQualifiers::Qualifiers::PUBLIC, MyAccessQualifiers::Qualifiers::PRIVATE}, .BaseLayer = child_layer};
	}
	else return MyCompileError::AttributeException(L"Left hand side of static attribute access must be a namespace, type, or module; got object of type [ " + object_type.ToString() + L" ]", this->GetCurrentTraceback());
}

const std::list<MyLayerScope>& MyObjectStorage::GetAllScopeFrames() const
{
	return this->AllScopeFrames;
}