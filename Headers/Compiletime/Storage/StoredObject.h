#pragma once

#include <string>
#include <set>
#include <cstdint>
#include <optional>

#include "LayerScope.h"
#include "../TypeDef.h"
#include "../../Linktime/BytecodeEncoder.h"
#include "../../Utility/LinkerBytes.h"
#include "../../Utility/StandardUtil.h"
#include "../../Utility/Identifier.h"
#include "../Util/MetaData.h"

class MyStoredObject
{
private:
	static inline celestial_identifier_t NextUniqueID = 0;
	std::set<std::wstring> Names;
	MyAccessQualifiers AccessQualifiers;
	MyTypeDef TypeInfo;
	const MyLayerScope* SourceLayer;
	celestial_identifier_t UniqueID = 0;
	std::optional<MyPrimitiveConstant> CompileConstant;

	MyStoredObject(const std::wstring& name, const MyTypeDef& type, MyAccessQualifiers access, const MyLayerScope* source_layer);
	MyStoredObject(const std::set<std::wstring>& names, const MyTypeDef& type, MyAccessQualifiers access, const MyLayerScope* source_layer);
public:
	MyStoredObject(const std::wstring& name, const MyTypeDef& type, MyAccessQualifiers access, const MyLayerScope& source_layer);
	MyStoredObject(const std::set<std::wstring>& names, const MyTypeDef& type, MyAccessQualifiers access, const MyLayerScope& source_layer);
	~MyStoredObject();

	void Destroy();

	bool IsName(const std::wstring& name) const;
	bool IsCompiletimeConstant() const;
	bool IsCached() const;

	celestial_identifier_t GetUniqueVariableID() const;

	const std::set<std::wstring>& GetNames() const;

	const MyTypeDef& GetType() const;
	MyAccessQualifiers GetAccessQualifiers() const;

	const MyLayerScope& GetLayerScope() const;

	const std::optional<MyPrimitiveConstant>& GetCompiletimeConstant() const;

	BooleanResult<MyGeneralObject> ExplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, MyStoredObject* object, const MyMetaData& meta, MyObjectStorage* storage);
	BooleanResult<MyGeneralObject> ImplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, MyStoredObject* object, const MyMetaData& meta, MyObjectStorage* storage);
	BooleanResult<MyGeneralObject> ExplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyPrimitiveConstant& object, const MyMetaData& meta, MyObjectStorage* storage);
	BooleanResult<MyGeneralObject> ImplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyPrimitiveConstant& object, const MyMetaData& meta, MyObjectStorage* storage);
	BooleanResult<MyGeneralObject> ExplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyEnumConstant& object, const MyMetaData& meta, MyObjectStorage* storage);
	BooleanResult<MyGeneralObject> ImplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyEnumConstant& object, const MyMetaData& meta, MyObjectStorage* storage);
	BooleanResult<MyGeneralObject> ExplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyGeneralObject& object, const MyMetaData& meta, MyObjectStorage* storage);
	BooleanResult<MyGeneralObject> ImplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyGeneralObject& object, const MyMetaData& meta, MyObjectStorage* storage);
	BooleanResult<MyGeneralObject> ApplyOperator(celestial_instruction_stack& instructions, ConditionFlags cond, const std::wstring& op, const MyCallableArguments& arguments, const MyMetaData& meta, MyObjectStorage* storage);
};