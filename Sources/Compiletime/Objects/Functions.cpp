#include "../../../Headers/Compiletime/Objects/Functions.h"

#include "../../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../../Headers/Compiletime/Result.h"

/* MyFunctionSignature */

MyFunctionSignature::MyFunctionSignature(const std::wstring& name, const MyCallableParameters& parameters, const MyTypeDef& return_type, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority) : Priority(priority), CallerName(name), Parameters(parameters), ReturnType(return_type), CallerConstraints(constraints) {}
MyFunctionSignature::MyFunctionSignature(const MyFunctionDef& function) : CallerName(function.GetFunctionName()), Parameters(function.GetParameters()), ReturnType(function.GetReturnType()), CallerConstraints(function.GetFunctionConstraints()) {}

bool MyFunctionSignature::operator== (const MyFunctionSignature& other) const
{
	return this->CallerName == other.CallerName && this->ReturnType == other.ReturnType && this->Parameters == other.Parameters;
}

celestial_function_priority_t MyFunctionSignature::GetPriority() const
{
	return this->Priority;
}
const std::wstring& MyFunctionSignature::GetCallerName() const
{
	return this->CallerName;
}
const MyCallableParameters& MyFunctionSignature::GetParameters() const
{
	return this->Parameters;
}
const MyTypeDef& MyFunctionSignature::GetReturnType() const
{
	return this->ReturnType;
}

/* MyFunctionDef::MyFunctionStorage */

MyFunctionDef& MyFunctionDef::MyFunctionStorage::AppendFunction(const MyFunctionDef& function, const std::vector<byte> function_linker_bytes)
{
	if (function.FunctionType == MyFunctionDef::MyFunctionType::FUNCTION)
		return std::get<0>(this->RuntimeFunctions[std::get<celestial_function_index_t>(function.Callable)] = { function, function_linker_bytes });
	else
		return this->PreloadCompiletimeFunctions.emplace_back(function);
}

const MyFunctionDef& MyFunctionDef::MyFunctionStorage::GetRuntimeFunction(celestial_function_index_t index) const
{
	return std::get<0>(this->RuntimeFunctions.at(index));
}

std::vector<const MyFunctionDef*> MyFunctionDef::MyFunctionStorage::GetCompiletimeFunction(const std::wstring& name) const
{
	std::vector<const MyFunctionDef*> functions;
	for (const MyFunctionDef& function : this->PreloadCompiletimeFunctions) if (function.FunctionName == name) functions.push_back(&function);
	return functions;
}

std::vector<const MyFunctionDef*> MyFunctionDef::MyFunctionStorage::GetFunctionsByName(const std::wstring& name) const
{
	std::vector<const MyFunctionDef*> functions;
	const MyFunctionDef* function_def;
	for (const auto& [_, function] : this->RuntimeFunctions) if ((function_def = &std::get<0>(function))->FunctionName == name) functions.push_back(function_def);
	for (const MyFunctionDef& function : this->PreloadCompiletimeFunctions) if (function.FunctionName == name) functions.push_back(&function);
	return functions;
}

std::vector<const MyFunctionDef*> MyFunctionDef::MyFunctionStorage::GetFunctionsBySignature(const MyFunctionSignature& signature) const
{
	std::vector<const MyFunctionDef*> functions;
	const MyFunctionDef* function_def;
	for (const auto& [_, function] : this->RuntimeFunctions) if ((function_def = &std::get<0>(function))->GetSignature() == signature) functions.push_back(function_def);
	for (const MyFunctionDef& function : this->PreloadCompiletimeFunctions) if (function.GetSignature() == signature) functions.push_back(&function);
	return functions;
}

/* MyFunctionDef */
MyFunctionDef MyFunctionDef::NewFunctionDef(const std::wstring& function_name, celestial_compiler_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return { function_name, parameters, MyFunctionType::FUNCTION, function, function_access, return_type, function_qualifiers, template_types, constraints, priority };
}
MyFunctionDef MyFunctionDef::NewFunctionDef(const std::wstring& function_name, celestial_runtime_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return {};
}
MyFunctionDef MyFunctionDef::NewFunctionDef(const std::wstring& function_name, celestial_function_index_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return { function_name, parameters, MyFunctionType::FUNCTION, function, function_access, return_type, function_qualifiers, template_types, constraints, priority };
}

MyFunctionDef MyFunctionDef::NewConstructorDef(const std::wstring& function_name, celestial_compiler_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return { function_name, parameters, MyFunctionType::CONSTRUCTOR, function, function_access, return_type, function_qualifiers, template_types, constraints, priority };
}
MyFunctionDef MyFunctionDef::NewConstructorDef(const std::wstring& function_name, celestial_runtime_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return {};
}
MyFunctionDef MyFunctionDef::NewConstructorDef(const std::wstring& function_name, celestial_function_index_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return { function_name, parameters, MyFunctionType::CONSTRUCTOR, function, function_access, return_type, function_qualifiers, template_types, constraints, priority };
}

MyFunctionDef MyFunctionDef::NewDestructorDef(const std::wstring& function_name, celestial_compiler_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return { function_name, parameters, MyFunctionType::DESTRUCTOR, function, function_access, return_type, function_qualifiers, template_types, constraints, priority };
}
MyFunctionDef MyFunctionDef::NewDestructorDef(const std::wstring& function_name, celestial_runtime_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return {};
}
MyFunctionDef MyFunctionDef::NewDestructorDef(const std::wstring& function_name, celestial_function_index_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return { function_name, parameters, MyFunctionType::DESTRUCTOR, function, function_access, return_type, function_qualifiers, template_types, constraints, priority };
}

MyFunctionDef MyFunctionDef::NewOperatorDef(const std::wstring& function_name, celestial_compiler_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return { function_name, parameters, MyFunctionType::OPERATOR, function, function_access, return_type, function_qualifiers, template_types, constraints, priority };
}
MyFunctionDef MyFunctionDef::NewOperatorDef(const std::wstring& function_name, celestial_runtime_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return {};
}
MyFunctionDef MyFunctionDef::NewOperatorDef(const std::wstring& function_name, celestial_function_index_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return { function_name, parameters, MyFunctionType::OPERATOR, function, function_access, return_type, function_qualifiers, template_types, constraints, priority };
}

MyFunctionDef MyFunctionDef::NewCastorDef(const std::wstring& function_name, celestial_compiler_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return { function_name, parameters, MyFunctionType::CASTOR, function, function_access, return_type, function_qualifiers, template_types, constraints, priority };
}
MyFunctionDef MyFunctionDef::NewCastorDef(const std::wstring& function_name, celestial_runtime_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return {};
}
MyFunctionDef MyFunctionDef::NewCastorDef(const std::wstring& function_name, celestial_function_index_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority)
{
	return { function_name, parameters, MyFunctionType::CASTOR, function, function_access, return_type, function_qualifiers, template_types, constraints, priority };
}

MyFunctionDef::MyFunctionDef() : ReturnType(MyTypeDef::VOID()) {}
MyFunctionDef::MyFunctionDef(const std::wstring& function_name, const MyCallableParameters& parameters, MyFunctionType function_type, celestial_compiler_function_t function, MyAccessQualifiers access_qualifiers, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority) : Priority(priority), FunctionName(function_name), Callable(function), AccessQualifiers(access_qualifiers), FunctionQualifiers(function_qualifiers), TemplateTypes(template_types), FunctionConstraints(constraints), ReturnType(return_type), FunctionType(function_type), Parameters(parameters) {}
MyFunctionDef::MyFunctionDef(const std::wstring& function_name, const MyCallableParameters& parameters, MyFunctionType function_type, celestial_function_index_t function, MyAccessQualifiers access_qualifiers, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority) : Priority(priority), FunctionName(function_name), Callable(function), AccessQualifiers(access_qualifiers), FunctionQualifiers(function_qualifiers), TemplateTypes(template_types), FunctionConstraints(constraints), ReturnType(return_type), FunctionType(function_type), Parameters(parameters) {}

bool MyFunctionDef::operator== (const MyFunctionDef& other) const
{
	return this->GetSignature() == other.GetSignature();
}

void MyFunctionDef::FinalizeIndex(celestial_function_index_t index)
{
	if (this->Callable.index() != 1) throw std::runtime_error("Not a compiled function");
	else if (std::get<celestial_function_index_t>(this->Callable) != -1) throw std::runtime_error("Already finalized");
	else this->Callable = index;
}

void MyFunctionDef::BindRuntimeFunction(const std::string& runtime_name, celestial_runtime_function_t runtime_function)
{
	if (!this->RuntimeFunctionName.empty() || this->RuntimeFunction != nullptr) throw std::runtime_error("Runtime function already bound");
	else if (runtime_name.empty() || runtime_function == nullptr) throw std::runtime_error("Invalid function name or pointer");
	this->RuntimeFunctionName = runtime_name;
	this->RuntimeFunction = runtime_function;
}

MyFunctionDef::MyFunctionType MyFunctionDef::GetFunctionType() const
{
	return this->FunctionType;
}

celestial_function_priority_t MyFunctionDef::GetPriority() const
{
	return this->Priority;
}

const std::wstring& MyFunctionDef::GetFunctionName() const
{
	return this->FunctionName;
}

const MyAccessQualifiers& MyFunctionDef::GetAccessQualifiers() const
{
	return this->AccessQualifiers;
}

const MyTypeQualifiers& MyFunctionDef::GetFunctionQualifiers() const
{
	return this->FunctionQualifiers;
}

const MyGenericType& MyFunctionDef::GetTemplateType(const std::wstring& name) const
{
	for (const MyGenericType& generic : this->TemplateTypes) if (generic.GetGenericName() == name) return generic;
	throw std::runtime_error("Generic does not exist");
}

const MyTypeDef& MyFunctionDef::GetReturnType() const
{
	return this->ReturnType;
}

const MyCallableParameters& MyFunctionDef::GetParameters() const
{
	return this->Parameters;
}

const std::vector<MyGenericConstraint>& MyFunctionDef::GetFunctionConstraints() const
{
	return this->FunctionConstraints;
}

const std::vector<MyGenericType>& MyFunctionDef::GetFunctionTemplateTypes() const
{
	return this->TemplateTypes;
}

BooleanResult<MyGeneralObject> MyFunctionDef::Call(celestial_instruction_stack& instructions, const MyCallableArguments& arguments, MyObjectStorage* storage) const
{
	return MyCompileError::NotImplementedException(L"Function calls not implemented", storage->GetCurrentTraceback());
}

MyFunctionSignature MyFunctionDef::GetSignature() const
{
	return MyFunctionSignature(*this);
}