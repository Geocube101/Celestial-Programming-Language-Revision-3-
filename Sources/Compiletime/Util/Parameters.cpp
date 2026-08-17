#include "../../../Headers/Compiletime/Util/Parameters.h"

#include "../../../Headers/Utility/Stream.h"
#include "../../../Headers/Compiletime/Result.h"
#include "../../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../../Headers/Compiletime/Objects/GeneralObject.h"

/* MyParameter */
MyCallableParameters::MyParameter::MyParameter(const std::set<std::wstring>& names, const MyTypeDef& parameter_type, const MyGeneralObject& default_value) : ParameterNames(names), ParameterType(parameter_type), DefaultValue(default_value) {}

bool MyCallableParameters::MyParameter::operator== (const MyParameter& other) const
{
	return this->ParameterNames == other.ParameterNames && this->ParameterType == other.ParameterType;
}

bool MyCallableParameters::MyParameter::IsName(const std::wstring& name) const
{
	return this->ParameterNames.contains(name);
}

bool MyCallableParameters::MyParameter::HasDefaultValue() const
{
	return !this->DefaultValue.IsEmpty();
}

const MyTypeDef& MyCallableParameters::MyParameter::GetType() const
{
	return this->ParameterType;
}

const MyGeneralObject& MyCallableParameters::MyParameter::GetDefaultValue() const
{
	return this->DefaultValue;
}

const std::set<std::wstring>& MyCallableParameters::MyParameter::GetParameterNames() const
{
	return this->ParameterNames;
}

/* MyCallableParameters */
BooleanResult<MyCallableParameters> MyCallableParameters::CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage, const std::vector<MyGenericType>& template_types)
{
	if (node->Master->GetName() != "?PARAMETER_LIST") throw std::runtime_error("Invalid grammar tree node for task");
	MyCallableParameters parameters;
	
	for (const MyGrammarParseTree::MyTreeNode* child : node->FindAll(MyGrammarParser::GetNode("?__PAREMETER_LIST")))
	{
		if (!child->FullyMatched) continue;
		const MyGrammarParseTree::MyTreeNode* typename_node = child->Children[0];
		const MyGrammarParseTree::MyTreeNode* identifier_node = child->Children[1];
		const BooleanResult<MyTypeDef>& parameter_type_result = MyTypeDef::CreateFromNode(typename_node, meta, storage);
		const std::wstring& parameter_name = identifier_node->Tokens.front().Lexeme;
		MyTypeDef parameter_type = MyTypeDef::NONE();

		if (!parameter_type_result && typename_node->Tokens.size() == 1)
		{
			bool found = false;

			for (const MyGenericType& generic : template_types)
			{
				if (generic.GetGenericName() == typename_node->Tokens.front().Lexeme)
				{
					parameter_type = generic.GetGenericType();
					found = true;
					break;
				}
			}

			if (!found) return parameter_type_result.GetError();
		}
		else if (!parameter_type_result) return parameter_type_result.GetError();
		else parameter_type = parameter_type_result.GetData();

		const MyGrammarParseTree::MyTreeNode* default_node = child->Find(MyGrammarParser::GetNode("?DEFAULT_PARAMETER"));
		if (default_node == nullptr || default_node->Tokens.empty()) parameters.ParameterMap.push_back({ { parameter_name }, parameter_type });
		else parameters.ParameterMap.push_back({ { parameter_name }, parameter_type, { default_node->Find(MyGrammarParser::GetNode("?EXPRESSION")) } });
	}

	return parameters;
}

MyCallableParameters::MyCallableParameters() {}

bool MyCallableParameters::operator== (const MyCallableParameters& other) const
{
	return this->ParameterMap == other.ParameterMap;
}

const MyCallableParameters::MyParameter& MyCallableParameters::operator[] (size_t index) const
{
	return this->ParameterMap.at(index);
}

void MyCallableParameters::AddParameter(const std::set<std::wstring>& names, const MyTypeDef& type, const MyGeneralObject& default_value)
{
	for (const std::wstring& subname : names) if (this->HasParameter(subname)) throw std::runtime_error("Duplicate parameter");
	this->ParameterMap.emplace_back(names, type, default_value);
}

bool MyCallableParameters::HasParameter(const std::wstring& name) const
{
	for (const MyParameter& parameter : this->ParameterMap) if (parameter.IsName(name)) return true;
	return false;
}

size_t MyCallableParameters::GetLength() const
{
	return this->ParameterMap.size();
}

const MyCallableParameters::MyParameter* MyCallableParameters::GetParameter(const std::wstring& name) const
{
	for (const MyParameter& parameter : this->ParameterMap) if (parameter.IsName(name)) return &parameter;
	return nullptr;
}

std::wstring MyCallableParameters::ToString() const
{
	std::wostringstream wsstream;
	wsstream << L"(";

	for (size_t i = 0; i < this->ParameterMap.size(); ++i)
	{
		const MyParameter& parameter = this->ParameterMap[i];
		wsstream << parameter.ParameterType.ToString() << ' ' << *parameter.ParameterNames.begin();
		if (i + 1 < this->ParameterMap.size()) wsstream << L", ";
	}

	wsstream << L")";
	return wsstream.str();
}

std::vector<MyCallableParameters::MyParameter>::const_iterator MyCallableParameters::begin() const
{
	return this->ParameterMap.begin();
}
std::vector<MyCallableParameters::MyParameter>::const_iterator MyCallableParameters::end() const
{
	return this->ParameterMap.end();
}

bool MyCallableParameters::CanBeCalledWithArguments(const MyCallableArguments& arguments, const MyMetaData& meta, MyObjectStorage* storage, bool* is_strict_out, size_t* successful_strict) const
{
	if (arguments.size() > this->ParameterMap.size()) return false;
	const std::vector<MyGeneralObject>& positional_arguments = arguments.GetPositionalArguments();
	std::vector<std::wstring> mapped_arguments;
	size_t remaining_positional = Stream(this->ParameterMap).Filter([](const MyParameter& param) { return !param.HasDefaultValue(); }).Count();
	bool cast_required = false;
	if (successful_strict != nullptr) *successful_strict = 0;

	for (size_t i = 0; i < positional_arguments.size(); ++i)
	{
		const MyParameter& parameter = this->ParameterMap[i];
		const MyGeneralObject& argument = arguments[i];
		const MyTypeDef& parameter_type = parameter.GetType();
		const MyTypeDef& argument_type = argument.GetCalculatedType();
		bool cast_result;
		bool is_parameter_strict = argument_type == parameter_type;
		cast_required = cast_required || !is_parameter_strict;

		if (argument.IsVariable() || argument.IsPrimitiveConstant()) cast_result = argument_type.IsImplicitlyConvertibleTo(parameter_type, meta, storage);
		else if ((argument.IsClass() || argument.IsType()) && parameter_type.IsTypeType()) cast_result = true;
		else if (argument.IsFunction() && parameter_type.IsFunctionType()) cast_result = true;
		else return cast_result = false;

		if (!cast_result) return false;
		const std::wstring& parameter_name = *parameter.ParameterNames.begin();
		mapped_arguments.push_back(parameter_name);
		--remaining_positional;
		if (is_parameter_strict && successful_strict != nullptr) ++(*successful_strict);
	}

	for (const auto& [parameter_name, argument] : arguments.GetKeywordArguments())
	{
		const MyParameter* parameter = this->GetParameter(parameter_name);
		if (std::find(mapped_arguments.begin(), mapped_arguments.end(), parameter_name) != mapped_arguments.end()) return false;
		else if (parameter == nullptr) return false;
		const MyTypeDef& parameter_type = parameter->GetType();
		const MyTypeDef& argument_type = argument.GetCalculatedType();
		bool cast_result;
		bool is_parameter_strict = argument_type == parameter_type;
		cast_required = cast_required || !is_parameter_strict;

		if (argument.IsVariable() || argument.IsPrimitiveConstant()) cast_result = argument_type.IsImplicitlyConvertibleTo(parameter_type, meta, storage);
		else if ((argument.IsClass() || argument.IsType()) && parameter_type.IsTypeType()) cast_result = true;
		else if (argument.IsFunction() && parameter_type.IsFunctionType()) cast_result = true;
		else return cast_result = false;

		if (!cast_result) return false;
		mapped_arguments.push_back(parameter_name);
		if (is_parameter_strict && successful_strict != nullptr) ++(*successful_strict);
	}

	if (is_strict_out != nullptr) *is_strict_out = !cast_required;
	return remaining_positional == 0;
}

BooleanResult<MyCallableArguments> MyCallableParameters::ToConvertedCallableArguments(celestial_instruction_stack& instructions, ConditionFlags cond, const std::wstring& callable_name, const MyCallableArguments& arguments, const MyMetaData& meta, MyObjectStorage* storage, bool* is_strict_out) const
{
	if (arguments.size() > this->ParameterMap.size()) return MyCompileError::ArgumentOverflowError(L"Callable [ " + callable_name + L" ] accepts at most '" + std::to_wstring(this->ParameterMap.size()) + L"' arguments; got " + std::to_wstring(arguments.size()), storage->GetCurrentTraceback());
	const std::vector<MyGeneralObject>& positional_arguments = arguments.GetPositionalArguments();
	std::map<std::wstring, MyGeneralObject> mapped_arguments;
	size_t remaining_positional, positional_count;
	remaining_positional = positional_count = Stream(this->ParameterMap).Filter([](const MyParameter& param) { return !param.HasDefaultValue(); }).Count();;
	bool cast_required = false;

	for (size_t i = 0; i < positional_arguments.size(); ++i)
	{
		const MyParameter& parameter = this->ParameterMap[i];
		const MyGeneralObject& argument = arguments[i];
		const MyTypeDef& parameter_type = parameter.GetType();
		const MyTypeDef& argument_type = argument.GetCalculatedType();
		BooleanResult<MyGeneralObject> result = CompileError::TypeCastError::ImplicitTypeCastError(argument_type.ToString(), parameter_type.ToString(), storage->GetCurrentTraceback());
		MyStoredObject* argument_variable = storage->Store(parameter.ParameterNames, parameter_type, {}, cond, instructions);
		cast_required = cast_required || argument_type != parameter_type;

		if (argument.IsVariable() || argument.IsPrimitiveConstant()) result = argument_variable->ApplyOperator(instructions, cond, L"=", { { argument } }, meta, storage);
		else if ((argument.IsClass() || argument.IsType()) && parameter_type.IsTypeType()) result = argument;
		else if (argument.IsFunction() && parameter_type.IsFunctionType()) result = argument;
		else return result.GetError();
		
		if (!result) return result.GetError();
		const std::wstring& parameter_name = *parameter.ParameterNames.begin();
		mapped_arguments[parameter_name] = result.GetData();
		--remaining_positional;
	}

	for (const auto& [parameter_name, argument] : arguments.GetKeywordArguments())
	{
		const MyParameter* parameter = this->GetParameter(parameter_name);
		if (mapped_arguments.contains(parameter_name)) return MyCompileError::ArgumentError(L"Duplicate argument for paramter with literal ID [ " + parameter_name + L" ]", storage->GetCurrentTraceback());
		else if (parameter == nullptr) return MyCompileError::ArgumentError(L"No such parameter with literal ID [ " + parameter_name + L" ]", storage->GetCurrentTraceback());
		const MyTypeDef& parameter_type = parameter->GetType();
		const MyTypeDef& argument_type = argument.GetCalculatedType();
		BooleanResult<MyGeneralObject> result = CompileError::TypeCastError::ImplicitTypeCastError(argument_type.ToString(), parameter_type.ToString(), storage->GetCurrentTraceback());
		MyStoredObject* argument_variable = storage->Store(parameter->ParameterNames, parameter_type, {}, cond, instructions);
		cast_required = cast_required || argument_type != parameter_type;

		if (argument.IsVariable() || argument.IsPrimitiveConstant()) result = argument_variable->ApplyOperator(instructions, cond, L"=", { { argument } }, meta, storage);
		else if ((argument.IsClass() || argument.IsType()) && parameter_type.IsTypeType()) result = argument;
		else if (argument.IsFunction() && parameter_type.IsFunctionType()) result = argument;
		else return result.GetError();

		if (!result) return result.GetError();
		const std::wstring& parameter_name = *parameter->ParameterNames.begin();
		mapped_arguments[parameter_name] = result.GetData();
	}

	if (is_strict_out != nullptr) *is_strict_out = !cast_required;
	if (remaining_positional > 0) return MyCompileError::ArgumentError(L"Callable [ " + callable_name + L" ] expected " + std::to_wstring(positional_count) + L" positional arguments - got " + std::to_wstring(positional_count - remaining_positional), storage->GetCurrentTraceback());
	return { { {}, mapped_arguments } };
}