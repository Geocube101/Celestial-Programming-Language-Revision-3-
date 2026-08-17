#include "../../../Headers/Compiletime/Objects/ClassDef.h"

#include "../../../Headers/Compiletime/Compiler.h"
#include "../../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../../Headers/Compiletime/Result.h"
#include "../../../Headers/Utility/Stream.h"
#include "../../../Headers/Compiletime/Objects/NamespaceDef.h"

/* MyClassDef::MyBoundProperty */
MyClassDef::MyBoundProperty::MyBoundProperty(MyClassDef* parent, const std::set<std::wstring>& names, const MyTypeDef& type, const MyGeneralObject& default_value) : Parent(parent), PropertyNames(names), TypeDef(type), DefaultValue(default_value) {}

bool MyClassDef::MyBoundProperty::IsName(const std::wstring& name) const
{
	return this->PropertyNames.contains(name);
}

const std::wstring& MyClassDef::MyBoundProperty::GetName() const
{
	return *this->PropertyNames.begin();
}

const MyGeneralObject& MyClassDef::MyBoundProperty::GetDefaultValue() const
{
	return this->DefaultValue;
}

const MyTypeDef& MyClassDef::MyBoundProperty::GetType() const
{
	return this->TypeDef;
}

const std::set<std::wstring>& MyClassDef::MyBoundProperty::GetNames() const
{
	return this->PropertyNames;
}

MyStoredObject* MyClassDef::MyBoundProperty::GetPropertyWrapper(MyObjectStorage* storage)
{
	const MyLayerScope* layer = storage->GetLayerScopeFromObject(*this->Parent);
	
	for (const std::wstring& name : this->PropertyNames)
	{
		MyStoredObject* object = storage->GetVariableByNameAndLayer(name, *layer);
		if (object != nullptr) return object;
	}

	return nullptr;
}
const MyStoredObject* MyClassDef::MyBoundProperty::GetPropertyWrapper(MyObjectStorage* storage) const
{
	const MyLayerScope* layer = storage->GetLayerScopeFromObject(*this->TypeDef.GetClassDef());

	for (const std::wstring& name : this->PropertyNames)
	{
		const MyStoredObject* object = storage->GetVariableByNameAndLayer(name, *layer);
		if (object != nullptr) return object;
	}

	return nullptr;
}

/* MyClassDef::MyBoundAttribute */
MyClassDef::MyBoundAttribute::MyBoundAttribute() {}
MyClassDef::MyBoundAttribute::MyBoundAttribute(const std::set<std::wstring>& names, MyBoundProperty* attribute, const std::vector<MyGenericConstraint>& constraints) : AttributeNames(names), Attribute(attribute), AttributeConstraints({ constraints }) {}
MyClassDef::MyBoundAttribute::MyBoundAttribute(const std::set<std::wstring>& names, MyFunctionDef* attribute, const std::vector<MyGenericConstraint>& constraints) : AttributeNames(names), Attribute(std::vector<MyFunctionDef*>({ attribute })), AttributeConstraints({ constraints }) {}
MyClassDef::MyBoundAttribute::MyBoundAttribute(const std::set<std::wstring>& names, const std::vector<MyFunctionDef*>& attribute, const std::vector<std::vector<MyGenericConstraint>>& constraints) : AttributeNames(names), Attribute({ attribute }), AttributeConstraints(constraints)
{
	if (!constraints.empty() && attribute.size() != constraints.size()) throw std::runtime_error("Constraint mapping failed");
}
MyClassDef::MyBoundAttribute::MyBoundAttribute(const std::set<std::wstring>& names, MyClassDef* attribute) : AttributeNames(names), Attribute(attribute) {}
MyClassDef::MyBoundAttribute::MyBoundAttribute(const std::set<std::wstring>& names, MyNamespaceDef* attribute) : AttributeNames(names), Attribute(attribute) {}

bool MyClassDef::MyBoundAttribute::IsConstrained() const
{
	return !this->AttributeConstraints.empty();
}

bool MyClassDef::MyBoundAttribute::IsProperty() const
{
	return this->Attribute.index() == 0;
}
bool MyClassDef::MyBoundAttribute::IsFunction() const
{
	return this->Attribute.index() == 1;
}
bool MyClassDef::MyBoundAttribute::IsClass() const
{
	return this->Attribute.index() == 2;
}
bool MyClassDef::MyBoundAttribute::IsNamespace() const
{
	return this->Attribute.index() == 3;
}

size_t MyClassDef::MyBoundAttribute::Size() const
{
	return (this->IsFunction()) ? this->GetFunctions().size() : 1;
}

MyClassDef::MyBoundProperty* MyClassDef::MyBoundAttribute::GetProperty() const
{
	return std::get<MyBoundProperty*>(this->Attribute);
}
const std::vector<MyFunctionDef*>& MyClassDef::MyBoundAttribute::GetFunctions() const
{
	return std::get<std::vector<MyFunctionDef*>>(this->Attribute);
}
MyClassDef* MyClassDef::MyBoundAttribute::GetClass() const
{
	return std::get<MyClassDef*>(this->Attribute);
}
MyNamespaceDef* MyClassDef::MyBoundAttribute::GetNamespace() const
{
	return std::get<MyNamespaceDef*>(this->Attribute);
}

const std::vector<std::vector<MyGenericConstraint>>& MyClassDef::MyBoundAttribute::GetConstraints() const
{
	return this->AttributeConstraints;
}
std::vector<MyGenericConstraint> MyClassDef::MyBoundAttribute::GetConstraints(size_t i) const
{
	if (this->AttributeConstraints.empty()) return {};
	return this->AttributeConstraints.at(i);
}

MyClassDef::MyBoundAttribute MyClassDef::MyBoundAttribute::AppendFunction(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints) const
{
	if (!this->IsFunction()) throw std::runtime_error("Not a function");
	std::vector<MyFunctionDef*> functions = std::get<std::vector<MyFunctionDef*>>(this->Attribute);
	std::vector<std::vector<MyGenericConstraint>> this_constraints = this->AttributeConstraints;
	functions.push_back(function);
	this_constraints.push_back(constraints);
	return { this->AttributeNames, functions, this_constraints };
}

/* MyClassDef */
MyClassDef::MyClassDef(const std::set<std::wstring>& names, const MyClassQualifiers& class_qualifiers, const MyAccessQualifiers& access_qualifiers, const std::vector<MyGenericType>& template_parameters, const std::vector<std::wstring>& superclasses, const std::vector<MyGenericConstraint>& constraints) : ClassNames(names), ClassQualifiers(class_qualifiers), AccessQualifiers(access_qualifiers), TemplateTypes(template_parameters), ClassSupers(superclasses), ClassConstraints(constraints) {}

bool MyClassDef::operator== (const MyClassDef& other) const
{
	return this->ClassNames == other.ClassNames;
}

void MyClassDef::AddMethod(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints)
{
	const std::wstring& name = function->GetFunctionName();
	if (this->Attributes.contains(name)) this->Attributes[name] = this->Attributes.at(name).AppendFunction(function, constraints);
	else this->Attributes[name] = MyBoundAttribute({ name }, function, constraints);
}
void MyClassDef::AddOperator(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints)
{
	const std::wstring& name = function->GetFunctionName();
	if (function->GetFunctionType() != MyFunctionDef::MyFunctionType::OPERATOR) throw std::runtime_error("Not an operator");
	else if (this->Attributes.contains(name)) this->Attributes[name] = this->Attributes.at(name).AppendFunction(function, constraints);
	else this->Attributes[name] = MyBoundAttribute({ name }, function, constraints);
}
void MyClassDef::AddCastor(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints)
{
	const std::wstring& name = function->GetFunctionName();
	if (function->GetFunctionType() != MyFunctionDef::MyFunctionType::CASTOR) throw std::runtime_error("Not a castor");
	else if (this->Attributes.contains(name)) this->Attributes[name] = this->Attributes.at(name).AppendFunction(function, constraints);
	else this->Attributes[name] = MyBoundAttribute({ name }, function, constraints);
}
void MyClassDef::AddConstructor(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints)
{
	const std::wstring& name = function->GetFunctionName();
	if (function->GetFunctionType() != MyFunctionDef::MyFunctionType::CONSTRUCTOR) throw std::runtime_error("Not a constructor");
	else if (this->Attributes.contains(name)) this->Attributes[name] = this->Attributes.at(name).AppendFunction(function, constraints);
	else this->Attributes[name] = MyBoundAttribute({ name }, function, constraints);
}
void MyClassDef::AddDestructor(MyFunctionDef* function, const std::vector<MyGenericConstraint>& constraints)
{
	const std::wstring& name = function->GetFunctionName();
	if (function->GetFunctionType() != MyFunctionDef::MyFunctionType::DESTRUCTOR) throw std::runtime_error("Not a destructor");
	else if (this->Attributes.contains(name)) this->Attributes[name] = this->Attributes.at(name).AppendFunction(function, constraints);
	else this->Attributes[name] = MyBoundAttribute({ name }, function, constraints);
}
void MyClassDef::AddProperty(const std::set<std::wstring>& names, const MyTypeDef& type_def, const MyGeneralObject& default_value)
{
	MyBoundProperty& property = this->Properties.emplace_back(this, names, type_def, default_value);

	for (const std::wstring& subname : names)
	{
		if (this->Attributes.contains(subname)) throw std::runtime_error("Duplicate property name");
		else this->Attributes[subname] = MyBoundAttribute(names, &property);
	}
}
void MyClassDef::AddProperty(const std::set<std::wstring>& names, const MyTypeDef& type_def, const std::vector<MyGenericConstraint>& constraints, const MyGeneralObject& default_value)
{
	MyBoundProperty& property = this->Properties.emplace_back(this, names, type_def, default_value);

	for (const std::wstring& subname : names)
	{
		if (this->Attributes.contains(subname)) throw std::runtime_error("Duplicate property name");
		else this->Attributes[subname] = MyBoundAttribute(names, &property, constraints);
	}
}
void MyClassDef::AddSubClass(MyClassDef* cls)
{
	for (const std::wstring& subname : cls->ClassNames)
	{
		if (this->Attributes.contains(subname)) throw std::runtime_error("Duplicate property name");
		else this->Attributes[subname] = MyBoundAttribute(cls->ClassNames, cls);
	}
}
void MyClassDef::AddSubSpace(MyNamespaceDef* nspace)
{
	std::set<std::wstring> names({ nspace->GetName() });
	if (this->Attributes.contains(nspace->GetName())) throw std::runtime_error("Duplicate property name");
	else this->Attributes[nspace->GetName()] = MyBoundAttribute(names, nspace);
}


bool MyClassDef::IsName(const std::wstring& name) const
{
	return this->ClassNames.contains(name);
}
bool MyClassDef::HasAttribute(const std::wstring& name) const
{
	return this->Attributes.contains(name);
}
bool MyClassDef::IsChildClassOf(const MyClassDef* base, const MyMetaData& meta, MyObjectStorage* storage) const
{
	if (this == base) return true;
	std::queue<const MyClassDef*> types;
	types.push(this);

	while (!types.empty())
	{
		const MyClassDef* current = types.front();
		types.pop();
		if (current == base) return true;

		for (const MyTypeDef& super_class : current->GetSuperClasses(meta, storage))
		{
			const MyClassDef* super_class_def = super_class.GetClassDef();
			if (super_class_def != nullptr) types.push(super_class_def);
		}
	}

	return false;
}
bool MyClassDef::IsBaseClassOf(const MyClassDef* child, const MyMetaData& meta, MyObjectStorage* storage) const
{
	return child != nullptr && child->IsChildClassOf(this, meta, storage);
}

const MyAccessQualifiers& MyClassDef::GetAccessQualifiers() const
{
	return this->AccessQualifiers;
}
const MyClassQualifiers& MyClassDef::GetClassQualifiers() const
{
	return this->ClassQualifiers;
}

const MyGenericType& MyClassDef::GetTemplateType(const std::wstring& name) const
{
	for (const MyGenericType& generic : this->TemplateTypes) if (generic.GetGenericName() == name) return generic;
	throw std::runtime_error("Generic does not exist");
}

BooleanResult<const MyFunctionDef*> MyClassDef::GetConstructorFor(const MyMetaData& meta, MyObjectStorage* storage, const MyCallableArguments& arguments) const
{
	std::vector<const MyClassDef*> classes({ this });
	std::vector<const MyFunctionDef*> strict, match;
	for (const MyTypeDef& super_class : this->GetSuperClasses(meta, storage)) classes.push_back(super_class.GetClassDef());

	for (const MyClassDef* super_class : classes)
	{
		if (super_class == nullptr) continue;

		for (const MyFunctionDef* constructor : super_class->GetConstructors())
		{
			const MyCallableParameters& parameters = constructor->GetParameters();
			bool is_strict;
			if (!parameters.CanBeCalledWithArguments(arguments, meta, storage, &is_strict)) continue;
			else if (is_strict) strict.push_back(constructor);
			else match.push_back(constructor);
		}

		if (strict.size() > 1) return MyCompileError::CorruptError(L"Multiple strict matches found for callable [ " + *this->ClassNames.begin() + L"::INIT ]", storage->GetCurrentTraceback());
		else if (strict.size() == 1) return strict[0];
		else if (match.size() > 1) return MyCompileError::AmbiguousError(L"Multiple possible matches found for callable [ " + *this->ClassNames.begin() + L"::INIT ]", storage->GetCurrentTraceback());
		else if (match.size() == 1) return match[0];

		strict.clear();
		match.clear();
	}

	return nullptr;
}
BooleanResult<const MyFunctionDef*> MyClassDef::GetDestructorFor(const MyMetaData& meta, MyObjectStorage* storage, const MyCallableArguments& arguments) const
{
	std::vector<const MyClassDef*> classes({ this });
	std::vector<const MyFunctionDef*> strict, match;
	for (const MyTypeDef& super_class : this->GetSuperClasses(meta, storage)) classes.push_back(super_class.GetClassDef());

	for (const MyClassDef* super_class : classes)
	{
		if (super_class == nullptr) continue;

		for (const MyFunctionDef* destructor : super_class->GetDestructors())
		{
			const MyCallableParameters& parameters = destructor->GetParameters();
			bool is_strict;
			if (!parameters.CanBeCalledWithArguments(arguments, meta, storage, &is_strict)) continue;
			else if (is_strict) strict.push_back(destructor);
			else match.push_back(destructor);
		}

		if (strict.size() > 1) return MyCompileError::CorruptError(L"Multiple strict matches found for callable [ " + *this->ClassNames.begin() + L"::DEINIT ]", storage->GetCurrentTraceback());
		else if (strict.size() == 1) return strict[0];
		else if (match.size() > 1) return MyCompileError::AmbiguousError(L"Multiple possible matches found for callable [ " + *this->ClassNames.begin() + L"::DEINIT ]", storage->GetCurrentTraceback());
		else if (match.size() == 1) return match[0];

		strict.clear();
		match.clear();
	}

	return nullptr;
}
BooleanResult<const MyFunctionDef*> MyClassDef::GetMethodFor(const MyMetaData& meta, MyObjectStorage* storage, const MyCallableArguments& arguments) const
{
	return MyCompileError::NotImplementedException(L"Method get not implemented", storage->GetCurrentTraceback());
}

std::set<const MyFunctionDef*> MyClassDef::GetConstructors() const
{
	std::set<const MyFunctionDef*> constructors;

	for (const auto& [name, attr] : this->Attributes)
	{
		if (!attr.IsFunction()) continue;
		
		for (const MyFunctionDef* constructor : attr.GetFunctions())
			if (constructor->GetFunctionType() == MyFunctionDef::MyFunctionType::CONSTRUCTOR) constructors.insert(constructor);
	}

	return constructors;
}
std::set<const MyFunctionDef*> MyClassDef::GetDestructors() const
{
	std::set<const MyFunctionDef*> destructors;

	for (const auto& [name, attr] : this->Attributes)
	{
		if (!attr.IsFunction()) continue;

		for (const MyFunctionDef* destructor : attr.GetFunctions())
			if (destructor->GetFunctionType() == MyFunctionDef::MyFunctionType::DESTRUCTOR) destructors.insert(destructor);
	}

	return destructors;
}
std::set<const MyFunctionDef*> MyClassDef::GetOperators() const
{
	std::set<const MyFunctionDef*> operators;

	for (const auto& [name, attr] : this->Attributes)
	{
		if (!attr.IsFunction()) continue;

		for (const MyFunctionDef* operator_ : attr.GetFunctions())
			if (operator_->GetFunctionType() == MyFunctionDef::MyFunctionType::OPERATOR) operators.insert(operator_);
	}

	return operators;
}

std::unordered_set<MyTypeDef> MyClassDef::GetSuperClasses(const MyMetaData& meta, MyObjectStorage* storage) const
{
	std::unordered_set<MyTypeDef> supers;

	for (const std::wstring& super : this->ClassSupers)
	{
		const BooleanResult<MyTypeDef>& result = MyTypeDef::CreateFromString(super, meta, storage);

		if (!result)
		{
			result.GetError().Print(std::wcerr);
			throw std::runtime_error("Error decoding class super");
		}

		supers.insert(result.GetData());
	}

	return supers;
}

std::unordered_set<MyTypeDef> MyClassDef::GetDefaultCastToTypes(bool implicit_only, const MyMetaData& meta, MyObjectStorage* storage) const
{
	std::unordered_set<MyTypeDef>&& types = this->GetSuperClasses(meta, storage);

	for (const MyFunctionDef* castor : this->GetOperators())
	{
		if (castor->GetFunctionType() != MyFunctionDef::MyFunctionType::CASTOR || (implicit_only && castor->GetFunctionQualifiers().HasQualifier(MyTypeQualifiers::Qualifiers::EXPLICIT)) || castor->GetParameters().GetLength() != 1) continue;
		types.insert(castor->GetReturnType());
	}

	return types;
}

std::unordered_set<MyTypeDef> MyClassDef::GetDefaultCastFromTypes(MyObjectStorage* storage) const
{
	std::unordered_set<MyTypeDef> types;

	for (const MyFunctionDef* constructor : this->GetConstructors())
	{
		const MyCallableParameters& parameters = constructor->GetParameters();
		if (constructor->GetFunctionType() != MyFunctionDef::MyFunctionType::CONSTRUCTOR || parameters.GetLength() != 2) continue;
		types.insert(parameters[1].GetType());
	}

	return types;
}

const std::set<std::wstring>& MyClassDef::GetClassNames() const
{
	return this->ClassNames;
}

std::wstring MyClassDef::GetConstructorNameFor() const
{
	return *this->ClassNames.begin() + L"::INIT";
}
std::wstring MyClassDef::GetDestructorNameFor() const
{
	return *this->ClassNames.begin() + L"::DEINIT";
}
std::wstring MyClassDef::GetCastorNameFor(const MyTypeDef& cast_type) const
{
	return *this->ClassNames.begin() + L"::CASTOR_" + cast_type.ToString();
}
std::wstring MyClassDef::GetOperatorNameFor(const std::wstring& op) const
{
	return *this->ClassNames.begin() + L"::OPERATOR_" + op;
}

MyClassDef::MyBoundAttribute* MyClassDef::GetAttribute(const std::wstring& name)
{
	return (this->Attributes.contains(name)) ? &this->Attributes.at(name) : nullptr;
}
const MyClassDef::MyBoundAttribute* MyClassDef::GetAttribute(const std::wstring& name) const
{
	return (this->Attributes.contains(name)) ? &this->Attributes.at(name) : nullptr;
}

const MyFunctionDef* MyClassDef::GetDefaultCastorFor(const MyTypeDef& type, const MyMetaData& meta, MyObjectStorage* storage) const
{
	std::vector<const MyFunctionDef*> direct, semi;

	for (const MyFunctionDef* function : this->GetConstructors())
	{
		const MyCallableParameters& parameters = function->GetParameters();
		if (function->GetFunctionType() != MyFunctionDef::MyFunctionType::CASTOR || parameters.GetLength() != 1) continue;
		const MyTypeDef& returns = function->GetReturnType();
		if (returns.IsSameType(type)) direct.push_back(function);
		else if (returns.IsImplicitlyConvertibleTo(type, meta, storage)) semi.push_back(function);
	}

	return (!direct.empty()) ? direct.front() : ((!semi.empty()) ? semi.front() : nullptr);
}

const std::vector<MyGenericType>& MyClassDef::GetTemplateParameters() const
{
	return this->TemplateTypes;
}