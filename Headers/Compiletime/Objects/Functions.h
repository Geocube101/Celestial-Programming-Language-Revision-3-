#pragma once

#include <string>
#include <variant>
#include <vector>

#include "../Util/Parameters.h"
#include "../../Utility/Qualifiers.h"
//#include "../Result.h"
#include "../../Runtime/MemoryManager.h"
#include "../Util/GenericConstraint.h"
#include "../Util/GenericType.h"

class MyObjectStorage;
class MyStoredObject;
template <typename T>
class BooleanResult;
class MyGeneralObject;
class MyCallableArguments;

typedef BooleanResult<MyGeneralObject>(*celestial_compiler_function_t)(const MyCallableArguments& arguments, MyObjectStorage* storage);
typedef void(*celestial_runtime_function_t)(MyMemoryManager::MyMemoryBlock* return_memory, const MyMemoryManager::MyMemoryBlock* stack_memory);

class MyFunctionSignature
{
private:
	celestial_function_priority_t Priority;
	std::wstring CallerName;
	MyCallableParameters Parameters;
	MyTypeDef ReturnType;
	std::vector<MyGenericConstraint> CallerConstraints;
public:
	MyFunctionSignature(const std::wstring& name, const MyCallableParameters& parameters, const MyTypeDef& return_type, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority);
	MyFunctionSignature(const MyFunctionDef& function);

	bool operator== (const MyFunctionSignature& other) const;

	celestial_function_priority_t GetPriority() const;
	const std::wstring& GetCallerName() const;
	const MyCallableParameters& GetParameters() const;
	const MyTypeDef& GetReturnType() const;
};

class MyFunctionDef
{
public:
	enum class MyFunctionType : uint8_t { NONE, FUNCTION, CONSTRUCTOR, DESTRUCTOR, OPERATOR, CASTOR };
private:
	static class MyFunctionStorage
	{
	private:
		std::map<celestial_function_index_t, std::tuple<MyFunctionDef, std::vector<byte>>> RuntimeFunctions;
		std::vector<MyFunctionDef> PreloadCompiletimeFunctions;
	public:
		MyFunctionDef& AppendFunction(const MyFunctionDef& function, const std::vector<byte> function_linker_bytes = {});
		const MyFunctionDef& GetRuntimeFunction(celestial_function_index_t index) const;
		std::vector<const MyFunctionDef*> GetCompiletimeFunction(const std::wstring& name) const;
		std::vector<const MyFunctionDef*> GetFunctionsByName(const std::wstring& name) const;
		std::vector<const MyFunctionDef*> GetFunctionsBySignature(const MyFunctionSignature& signature) const;
	} InternalFunctionStorage;

	celestial_function_priority_t Priority = 0;
	celestial_runtime_function_t RuntimeFunction = nullptr;
	std::string RuntimeFunctionName;
	std::wstring FunctionName;
	std::variant<celestial_compiler_function_t, celestial_function_index_t> Callable;
	MyAccessQualifiers AccessQualifiers;
	MyTypeQualifiers FunctionQualifiers;
	MyTypeDef ReturnType;
	MyFunctionType FunctionType = MyFunctionType::NONE;
	MyCallableParameters Parameters;
	std::vector<MyGenericConstraint> FunctionConstraints;
	std::vector<MyGenericType> TemplateTypes;

	MyFunctionDef(const std::wstring& function_name, const MyCallableParameters& parameters, MyFunctionType function_type, celestial_compiler_function_t function, MyAccessQualifiers access_qualifiers, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority);
	MyFunctionDef(const std::wstring& function_name, const MyCallableParameters& parameters, MyFunctionType function_type, celestial_function_index_t function, MyAccessQualifiers access_qualifiers, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, const std::vector<MyGenericType>& template_types, const std::vector<MyGenericConstraint>& constraints, celestial_function_priority_t priority);
public:
	const static inline MyFunctionStorage& FunctionStorage = MyFunctionDef::InternalFunctionStorage;

	static MyFunctionDef NewFunctionDef(const std::wstring& function_name, celestial_compiler_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);
	static MyFunctionDef NewFunctionDef(const std::wstring& function_name, celestial_runtime_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);
	static MyFunctionDef NewFunctionDef(const std::wstring& function_name, celestial_function_index_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);

	static MyFunctionDef NewConstructorDef(const std::wstring& function_name, celestial_compiler_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);
	static MyFunctionDef NewConstructorDef(const std::wstring& function_name, celestial_runtime_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);
	static MyFunctionDef NewConstructorDef(const std::wstring& function_name, celestial_function_index_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);

	static MyFunctionDef NewDestructorDef(const std::wstring& function_name, celestial_compiler_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);
	static MyFunctionDef NewDestructorDef(const std::wstring& function_name, celestial_runtime_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);
	static MyFunctionDef NewDestructorDef(const std::wstring& function_name, celestial_function_index_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);

	static MyFunctionDef NewOperatorDef(const std::wstring& function_name, celestial_compiler_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);
	static MyFunctionDef NewOperatorDef(const std::wstring& function_name, celestial_runtime_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);
	static MyFunctionDef NewOperatorDef(const std::wstring& function_name, celestial_function_index_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);

	static MyFunctionDef NewCastorDef(const std::wstring& function_name, celestial_compiler_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);
	static MyFunctionDef NewCastorDef(const std::wstring& function_name, celestial_runtime_function_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);
	static MyFunctionDef NewCastorDef(const std::wstring& function_name, celestial_function_index_t function, const MyCallableParameters& parameters, const MyTypeDef& return_type, const MyTypeQualifiers& function_qualifiers, MyAccessQualifiers function_access, const std::vector<MyGenericType>& template_types = {}, const std::vector<MyGenericConstraint>& constraints = {}, celestial_function_priority_t priority = 0);

	MyFunctionDef();

	bool operator== (const MyFunctionDef& other) const;

	void FinalizeIndex(celestial_function_index_t index);

	void BindRuntimeFunction(const std::string& runtime_name, celestial_runtime_function_t runtime_function);

	MyFunctionType GetFunctionType() const;

	celestial_function_priority_t GetPriority() const;

	const std::wstring& GetFunctionName() const;

	const MyAccessQualifiers& GetAccessQualifiers() const;

	const MyTypeQualifiers& GetFunctionQualifiers() const;

	const MyGenericType& GetTemplateType(const std::wstring& name) const;

	const MyTypeDef& GetReturnType() const;

	const MyCallableParameters& GetParameters() const;

	const std::vector<MyGenericConstraint>& GetFunctionConstraints() const;

	const std::vector<MyGenericType>& GetFunctionTemplateTypes() const;

	BooleanResult<MyGeneralObject> Call(celestial_instruction_stack& instructions, const MyCallableArguments& arguments, MyObjectStorage* storage) const;

	MyFunctionSignature GetSignature() const;
};

template <>
struct std::hash<MyFunctionSignature>
{
	size_t operator()(const MyFunctionSignature& signature) const
	{
		return std::hash<std::wstring>()(signature.GetCallerName());
	}
};