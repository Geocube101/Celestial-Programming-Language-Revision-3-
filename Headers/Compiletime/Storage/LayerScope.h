#pragma once

#include <string>
#include <filesystem>
#include <variant>
#include <vector>

#include "../../Utility/StandardUtil.h"
#include "../../Utility/Identifier.h"
#include "../Objects/Functions.h"
#include "../CompileError.h"

class MyStoredObject;

struct MyLayerScope
{
	struct MyVariableInfo
	{
		bool IsConstant;
		bool IsStatic;
		bool IsAutoRef;
		celestial_identifier_t UniqueID;
		celestial_size_t Size;
		celestial_stack_id StackFrameIndex;

		MyVariableInfo();
		MyVariableInfo(const MyStoredObject* variable);

		bool operator== (const MyVariableInfo& other) const;
	};

	MyLayerScope* ParentScope;
	celestial_stack_id StackFrameIndex;
	size_t LineNumber;
	size_t CharacterOffset;
	std::wstring ProgramLine;
	std::wstring ModuleName;
	std::filesystem::path FileName;
	std::variant<MyFunctionSignature, const MyClassDef*, const MyNamespaceDef*, const MyModuleObject*, const MyEnumDef*> LayerSource;
	std::map<celestial_identifier_t, MyVariableInfo> ConstStaticLayerVariables;
	std::map<celestial_identifier_t, MyVariableInfo> StaticLayerVariables;
	std::map<celestial_identifier_t, MyVariableInfo> ConstLayerVariables;
	std::map<celestial_identifier_t, MyVariableInfo> AutoRefLayerVariables;
	std::map<celestial_identifier_t, MyVariableInfo> LayerVariables;

	bool operator== (const MyLayerScope& other) const;

	void AddVariable(const MyStoredObject* variable);

	bool HasVariable(celestial_identifier_t variable_id) const;

	bool IsChildOf(const MyLayerScope& other) const;

	const MyVariableInfo* GetVariable(celestial_identifier_t variable_id) const;

	MyLayerScope* TopmostParent();
	const MyLayerScope* TopmostParent() const;

	celestial_size_t GetFrameVariableSize() const;

	CelestialIdentifier GetLocalVariableAddress(celestial_identifier_t variable_id) const;

	const std::map<celestial_identifier_t, MyVariableInfo>& GetConstStaticVariables() const;
	const std::map<celestial_identifier_t, MyVariableInfo>& GetStaticVariables() const;
	const std::map<celestial_identifier_t, MyVariableInfo>& GetConstVariables() const;
	const std::map<celestial_identifier_t, MyVariableInfo>& GetAutoRefVariables() const;
	const std::map<celestial_identifier_t, MyVariableInfo>& GetVariables() const;
};

template <>
struct std::hash<MyLayerScope>
{
	size_t operator()(const MyLayerScope& layer) const
    {
		return static_cast<size_t>(layer.StackFrameIndex);
    }
};