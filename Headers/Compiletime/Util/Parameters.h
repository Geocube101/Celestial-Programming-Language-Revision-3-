#pragma once

#include <map>
#include <variant>

#include "../TypeDef.h"
#include "../Objects/GeneralObject.h"
#include "Arguments.h"
#include "../../Linktime/BytecodeInstruction.h"
#include "../Util/MetaData.h"
#include "../Util/GenericType.h"

class MyCallableParameters
{
public:
	class MyParameter
	{
	private:
		std::set<std::wstring> ParameterNames;
		MyTypeDef ParameterType;
		MyGeneralObject DefaultValue;
	public:
		MyParameter(const std::set<std::wstring>& names, const MyTypeDef& parameter_type, const MyGeneralObject& default_value = MyGeneralObject());

		bool operator== (const MyParameter& other) const;

		bool IsName(const std::wstring& name) const;

		bool HasDefaultValue() const;

		const MyTypeDef& GetType() const;

		const MyGeneralObject& GetDefaultValue() const;

		const std::set<std::wstring>& GetParameterNames() const;

		friend MyCallableParameters;
	};
private:
	std::vector<MyParameter> ParameterMap;
public:
	static BooleanResult<MyCallableParameters> CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage, const std::vector<MyGenericType>& template_types);

	MyCallableParameters();

	bool operator== (const MyCallableParameters& other) const;

	const MyParameter& operator[] (size_t index) const;

	void AddParameter(const std::set<std::wstring>& names, const MyTypeDef& type, const MyGeneralObject& default_value = MyGeneralObject());

	bool HasParameter(const std::wstring& name) const;

	size_t GetLength() const;

	const MyParameter* GetParameter(const std::wstring& name) const;

	std::wstring ToString() const;

	std::vector<MyParameter>::const_iterator begin() const;
	std::vector<MyParameter>::const_iterator end() const;

	bool CanBeCalledWithArguments(const MyCallableArguments& arguments, const MyMetaData& meta, MyObjectStorage* storage, bool* is_strict_out = nullptr, size_t* successful_strict = nullptr) const;
	BooleanResult<MyCallableArguments> ToConvertedCallableArguments(celestial_instruction_stack& instructions, ConditionFlags cond, const std::wstring& callable_name, const MyCallableArguments& arguments, const MyMetaData& meta, MyObjectStorage* storage, bool* is_strict_out = nullptr) const;
};