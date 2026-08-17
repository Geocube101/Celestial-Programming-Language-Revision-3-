#pragma once

#include <optional>
#include <queue>
#include <string>
#include <set>
#include <vector>

#include "../../Utility/Qualifiers.h"
#include "Functions.h"
#include "../TypeDef.h"
#include "GeneralObject.h"
#include "../Util/Common.h"
#include "../Util/MetaData.h"
#include "../Util/GenericConstraint.h"
#include "../Util/GenericType.h"

class MyObjectStorage;
class MyStoredObject;
class MyNamespaceDef;

/// <summary>
/// A class representing a single class definition
/// </summary>
class MyClassDef : public MyTypeable
{
public:
	class MyBoundProperty
	{
	private:
		MyClassDef* Parent;
		std::set<std::wstring> PropertyNames;
		MyTypeDef TypeDef;
		MyGeneralObject DefaultValue;
	public:
		MyBoundProperty(MyClassDef* parent, const std::set<std::wstring>& names, const MyTypeDef& type, const MyGeneralObject& default_value = MyGeneralObject());

		bool IsName(const std::wstring& name) const;

		const std::wstring& GetName() const;

		const MyGeneralObject& GetDefaultValue() const;

		const MyTypeDef& GetType() const;

		const std::set<std::wstring>& GetNames() const;

		MyStoredObject* GetPropertyWrapper(MyObjectStorage* storage);
		const MyStoredObject* GetPropertyWrapper(MyObjectStorage* storage) const;
	};

	class MyBoundAttribute
	{
	private:
		std::set<std::wstring> AttributeNames;
		std::variant<MyBoundProperty*, std::vector<MyFunctionDef*>, MyClassDef*, MyNamespaceDef*> Attribute;
		std::vector<std::vector<MyGenericConstraint>> AttributeConstraints;
	public:
		MyBoundAttribute();
		MyBoundAttribute(const std::set<std::wstring>& names, MyBoundProperty* attribute, const std::vector<MyGenericConstraint>& constraints = {});
		MyBoundAttribute(const std::set<std::wstring>& names, MyFunctionDef* attribute, const std::vector<MyGenericConstraint>& constraints = {});
		MyBoundAttribute(const std::set<std::wstring>& names, const std::vector<MyFunctionDef*>& attribute, const std::vector<std::vector<MyGenericConstraint>>& constraints = {});
		MyBoundAttribute(const std::set<std::wstring>& names, MyClassDef* attribute);
		MyBoundAttribute(const std::set<std::wstring>& names, MyNamespaceDef* attribute);

		bool IsConstrained() const;

		bool IsProperty() const;
		bool IsFunction() const;
		bool IsClass() const;
		bool IsNamespace() const;

		size_t Size() const;

		MyBoundProperty* GetProperty() const;
		const std::vector<MyFunctionDef*>& GetFunctions() const;
		MyClassDef* GetClass() const;
		MyNamespaceDef* GetNamespace() const;

		const std::vector<std::vector<MyGenericConstraint>>& GetConstraints() const;
		std::vector<MyGenericConstraint> GetConstraints(size_t i) const;

		MyBoundAttribute AppendFunction(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints = {}) const;
	};
private:
	MyAccessQualifiers AccessQualifiers;
	MyClassQualifiers ClassQualifiers;
	std::set<std::wstring> ClassNames;
	std::vector<std::wstring> ClassSupers;
	std::vector<MyBoundProperty> Properties;
	std::vector<MyGenericConstraint> ClassConstraints;
	std::map<std::wstring, MyBoundAttribute> Attributes;
	std::vector<MyGenericType> TemplateTypes;
public:
	MyClassDef(const std::set<std::wstring>& names, const MyClassQualifiers& class_qualifiers, const MyAccessQualifiers& access_qualifiers, const std::vector<MyGenericType>& template_parameters, const std::vector<std::wstring>& superclasses, const std::vector<MyGenericConstraint>& constraints);

	bool operator== (const MyClassDef& other) const;

	void AddMethod(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints = {});
	void AddOperator(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints = {});
	void AddCastor(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints = {});
	void AddConstructor(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints = {});
	void AddDestructor(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints = {});
	void AddProperty(const std::set<std::wstring>& names, const MyTypeDef& type_def, const MyGeneralObject& default_value = MyGeneralObject());
	void AddProperty(const std::set<std::wstring>& names, const MyTypeDef& type_def, const std::vector<MyGenericConstraint>& constraints, const MyGeneralObject& default_value = MyGeneralObject());
	void AddSubClass(MyClassDef* cls);
	void AddSubSpace(MyNamespaceDef* nspace);

	bool IsName(const std::wstring& name) const;
	bool HasAttribute(const std::wstring& name) const;
	bool IsChildClassOf(const MyClassDef* base, const MyMetaData& meta, MyObjectStorage* storage) const;
	bool IsBaseClassOf(const MyClassDef* child, const MyMetaData& meta, MyObjectStorage* storage) const;

	/// <summary>
	/// Gets this class's access qualifiers
	/// </summary>
	/// <returns>Access qualifiers</returns>
	const MyAccessQualifiers& GetAccessQualifiers() const;

	/// <summary>
	/// Gets this class's class qualifiers
	/// </summary>
	/// <returns>Class qualifiers</returns>
	const MyClassQualifiers& GetClassQualifiers() const;

	const MyGenericType& GetTemplateType(const std::wstring& name) const;

	BooleanResult<const MyFunctionDef*> GetConstructorFor(const MyMetaData& meta, MyObjectStorage* storage, const MyCallableArguments& arguments) const;
	BooleanResult<const MyFunctionDef*> GetDestructorFor(const MyMetaData& meta, MyObjectStorage* storage, const MyCallableArguments& arguments) const;
	BooleanResult<const MyFunctionDef*> GetMethodFor(const MyMetaData& meta, MyObjectStorage* storage, const MyCallableArguments& arguments) const;

	std::set<const MyFunctionDef*> GetConstructors() const;
	std::set<const MyFunctionDef*> GetDestructors() const;
	std::set<const MyFunctionDef*> GetOperators() const;

	/// <summary>
	/// Gets this class's super classes
	/// </summary>
	/// <param name="storage">The storage object</param>
	/// <returns>A list of class definitions</returns>
	std::unordered_set<MyTypeDef> GetSuperClasses(const MyMetaData& meta, MyObjectStorage* storage) const;
	
	/// <summary>
	/// Gets a set of types this class can cast to
	/// </summary>
	/// <param name="implicit_only">Whether to only return implicit castors</param>
	/// <param name="storage">The object storage</param>
	/// <returns>A list of cast-to types</returns>
	std::unordered_set<MyTypeDef> GetDefaultCastToTypes(bool implicit_only, const MyMetaData& meta, MyObjectStorage* storage) const;

	/// <summary>
	/// Gets a set of types this class can be constructed from
	/// </summary>
	/// <param name="storage">The object storage</param>
	/// <returns>A list of cast-from types</returns>
	std::unordered_set<MyTypeDef> GetDefaultCastFromTypes(MyObjectStorage* storage) const;

	/// <summary>
	/// Gets this class's aliases
	/// </summary>
	/// <returns>A list of this class's names</returns>
	const std::set<std::wstring>& GetClassNames() const;

	std::wstring GetConstructorNameFor() const;
	std::wstring GetDestructorNameFor() const;
	std::wstring GetCastorNameFor(const MyTypeDef& cast_type) const;
	std::wstring GetOperatorNameFor(const std::wstring& op) const;

	BooleanResult<MyStoredObject*> Instantiate(const std::wstring& name, const MyCallableArguments& arguments, MyObjectStorage* storage) const;

	MyBoundAttribute* GetAttribute(const std::wstring& name);
	const MyBoundAttribute* GetAttribute(const std::wstring& name) const;

	const MyFunctionDef* GetDefaultCastorFor(const MyTypeDef& type, const MyMetaData& meta, MyObjectStorage* storage) const;

	const std::vector<MyGenericType>& GetTemplateParameters() const;
};