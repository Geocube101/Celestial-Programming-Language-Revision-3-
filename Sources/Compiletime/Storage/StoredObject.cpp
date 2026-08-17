#include "../../../Headers/Compiletime/Storage/StoredObject.h"

#include "../../../Headers/Compiletime/Result.h"
#include "../../../Headers/Compiletime/Objects/ClassDef.h"
#include "../../../Headers/Compiletime/Storage/ObjectStorage.h"

MyStoredObject::MyStoredObject(const std::wstring& name, const MyTypeDef& type, MyAccessQualifiers access, const MyLayerScope* source_layer) : Names({ name }), TypeInfo(type), AccessQualifiers(access), SourceLayer(source_layer), UniqueID(MyStoredObject::NextUniqueID++) {}
MyStoredObject::MyStoredObject(const std::set<std::wstring>& names, const MyTypeDef& type, MyAccessQualifiers access, const MyLayerScope* source_layer) : Names(names), TypeInfo(type), AccessQualifiers(access), SourceLayer(source_layer), UniqueID(MyStoredObject::NextUniqueID++) {}
MyStoredObject::MyStoredObject(const std::wstring& name, const MyTypeDef& type, MyAccessQualifiers access, const MyLayerScope& source_layer) : Names({ name }), TypeInfo(type), AccessQualifiers(access), SourceLayer(&source_layer), UniqueID(MyStoredObject::NextUniqueID++) {}
MyStoredObject::MyStoredObject(const std::set<std::wstring>& names, const MyTypeDef& type, MyAccessQualifiers access, const MyLayerScope& source_layer) : Names(names), TypeInfo(type), AccessQualifiers(access), SourceLayer(&source_layer), UniqueID(MyStoredObject::NextUniqueID++) {}
MyStoredObject::~MyStoredObject()
{
	this->Destroy();
}

void MyStoredObject::Destroy()
{
	this->UniqueID = 0;
	this->SourceLayer = nullptr;
}

bool MyStoredObject::IsName(const std::wstring& name) const
{
	return this->Names.contains(name);
}
bool MyStoredObject::IsCompiletimeConstant() const
{
	return this->CompileConstant.has_value();
}
bool MyStoredObject::IsCached() const
{
	return this->SourceLayer == nullptr;
}

celestial_identifier_t MyStoredObject::GetUniqueVariableID() const
{
	return this->UniqueID;
}

const std::set<std::wstring>& MyStoredObject::GetNames() const
{
	return this->Names;
}

const MyTypeDef& MyStoredObject::GetType() const
{
	return this->TypeInfo;
}
MyAccessQualifiers MyStoredObject::GetAccessQualifiers() const
{
	return this->AccessQualifiers;
}

const MyLayerScope& MyStoredObject::GetLayerScope() const
{
	return *this->SourceLayer;
}

const std::optional<MyPrimitiveConstant>& MyStoredObject::GetCompiletimeConstant() const
{
	return this->CompileConstant;
}

BooleanResult<MyGeneralObject> MyStoredObject::ExplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, MyStoredObject* object, const MyMetaData& meta, MyObjectStorage* storage)
{
	if (object->IsCompiletimeConstant()) return this->ExplicitAssignFrom(instructions, cond, object->CompileConstant.value(), meta, storage);
	this->CompileConstant.reset();
	bool is_same = this->TypeInfo.IsSameType(object->TypeInfo);
	MyTypeDef::MyPrimitiveType this_primitive_type = this->TypeInfo.GetPrimitiveType();
	MyTypeDef::MyPrimitiveType other_primitive_type = object->TypeInfo.GetPrimitiveType();
	celestial_size_t this_size = this->TypeInfo.GetSize();
	celestial_size_t other_size = object->TypeInfo.GetSize();
	
	if (!object->TypeInfo.IsExplicitlyConvertibleTo(this->TypeInfo, meta, storage)) return CompileError::TypeCastError::CastError(object->TypeInfo.ToString(), this->TypeInfo.ToString(), storage->GetCurrentTraceback());
	else if (is_same && this->TypeInfo.IsPrimitive()) MyBytecodeEncoder::CopyVariable(instructions, cond, this, object);
	else if (is_same && this->TypeInfo.IsPointer() && object->TypeInfo.IsPointer() && this->TypeInfo.GetPointerLevel() == object->TypeInfo.GetPointerLevel()) MyBytecodeEncoder::CopyVariable(instructions, cond, this, object);
	else if (this_primitive_type == MyTypeDef::MyPrimitiveType::FLOAT)
	{
		switch (other_primitive_type)
		{
			case MyTypeDef::MyPrimitiveType::DOUBLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertDoubleToFloat(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			case MyTypeDef::MyPrimitiveType::QUADRUPLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertQuadrupleToFloat(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			default:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertIntegerToFloat(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
		}
	}
	else if (this_primitive_type == MyTypeDef::MyPrimitiveType::DOUBLE)
	{
		switch (other_primitive_type)
		{
			case MyTypeDef::MyPrimitiveType::FLOAT:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertFloatToDouble(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			case MyTypeDef::MyPrimitiveType::QUADRUPLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertQuadrupleToDouble(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			default:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertIntegerToDouble(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
		}
	}
	else if (this_primitive_type == MyTypeDef::MyPrimitiveType::QUADRUPLE)
	{
		switch (other_primitive_type)
		{
			case MyTypeDef::MyPrimitiveType::FLOAT:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertFloatToQuadruple(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			case MyTypeDef::MyPrimitiveType::DOUBLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertDoubleToQuadruple(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			default:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertIntegerToQuadruple(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
		}
	}
	else if (MyTypeDef::IsFloatingPoint(other_primitive_type))
	{
		switch (other_primitive_type)
		{
			case MyTypeDef::MyPrimitiveType::FLOAT:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertFloatToInteger(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			case MyTypeDef::MyPrimitiveType::DOUBLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertDoubleToInteger(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			case MyTypeDef::MyPrimitiveType::QUADRUPLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertQuadrupleToInteger(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			default:
				throw std::runtime_error("You shouldn't be here");
		}
	}
	else if (MyTypeDef::IsIntegral(this_primitive_type) && MyTypeDef::IsIntegral(other_primitive_type)) MyBytecodeEncoder::CopyVariable(instructions, cond, this, object);
	else
	{
		MyClassDef* cls = object->TypeInfo.GetClassDef();
		if (cls == nullptr) return CompileError::CorruptError::CorruptClassError(this->TypeInfo.ToString(), storage->GetCurrentTraceback());
		const MyFunctionDef* castor = cls->GetDefaultCastorFor(this->TypeInfo, meta, storage);
		if (castor == nullptr) throw std::runtime_error("You shouldn't be here");
		return castor->Call(instructions, { { { object } } }, storage);
	}

	return { this };
}
BooleanResult<MyGeneralObject> MyStoredObject::ImplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, MyStoredObject* object, const MyMetaData& meta, MyObjectStorage* storage)
{
	if (object->IsCompiletimeConstant()) return this->ImplicitAssignFrom(instructions, cond, object->CompileConstant.value(), meta, storage);
	bool is_same = this->TypeInfo.IsSameType(object->TypeInfo);
	MyTypeDef::MyPrimitiveType this_primitive_type = this->TypeInfo.GetPrimitiveType();
	MyTypeDef::MyPrimitiveType other_primitive_type = object->TypeInfo.GetPrimitiveType();
	celestial_size_t this_size = this->TypeInfo.GetSize();
	celestial_size_t other_size = object->TypeInfo.GetSize();

	if (!object->TypeInfo.IsImplicitlyConvertibleTo(this->TypeInfo, meta, storage)) return CompileError::TypeCastError::ImplicitTypeCastError(object->TypeInfo.ToString(), this->TypeInfo.ToString(), storage->GetCurrentTraceback());
	else if (is_same && this->TypeInfo.IsPrimitive()) MyBytecodeEncoder::CopyVariable(instructions, cond, this, object);
	else if (is_same && this->TypeInfo.IsPointer() && object->TypeInfo.IsPointer() && this->TypeInfo.GetPointerLevel() == object->TypeInfo.GetPointerLevel()) MyBytecodeEncoder::CopyVariable(instructions, cond, this, object);
	else if (this_primitive_type == MyTypeDef::MyPrimitiveType::FLOAT)
	{
		switch (other_primitive_type)
		{
			case MyTypeDef::MyPrimitiveType::DOUBLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertDoubleToFloat(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			case MyTypeDef::MyPrimitiveType::QUADRUPLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertQuadrupleToFloat(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			default:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertIntegerToFloat(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
		}
	}
	else if (this_primitive_type == MyTypeDef::MyPrimitiveType::DOUBLE)
	{
		switch (other_primitive_type)
		{
			case MyTypeDef::MyPrimitiveType::FLOAT:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertFloatToDouble(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			case MyTypeDef::MyPrimitiveType::QUADRUPLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertQuadrupleToDouble(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			default:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertIntegerToDouble(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
		}
	}
	else if (this_primitive_type == MyTypeDef::MyPrimitiveType::QUADRUPLE)
	{
		switch (other_primitive_type)
		{
			case MyTypeDef::MyPrimitiveType::FLOAT:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertFloatToQuadruple(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			case MyTypeDef::MyPrimitiveType::DOUBLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertDoubleToQuadruple(instructions, cond);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			default:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertIntegerToQuadruple(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
		}
	}
	else if (MyTypeDef::IsFloatingPoint(other_primitive_type))
	{
		switch (other_primitive_type)
		{
			case MyTypeDef::MyPrimitiveType::FLOAT:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertFloatToInteger(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			case MyTypeDef::MyPrimitiveType::DOUBLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertDoubleToInteger(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			case MyTypeDef::MyPrimitiveType::QUADRUPLE:
				MyBytecodeEncoder::PushVariable(instructions, cond, object, other_size);
				MyBytecodeEncoder::ConvertQuadrupleToInteger(instructions, cond, object->TypeInfo);
				MyBytecodeEncoder::PullVariable(instructions, cond, this, this_size);
				break;
			default:
				throw std::runtime_error("You shouldn't be here");
		}
	}
	else if (MyTypeDef::IsIntegral(this_primitive_type) && MyTypeDef::IsIntegral(other_primitive_type))
	{
		if (this_size < other_size) return CompileError::TypeCastError::NarrowingConversionError(object->TypeInfo.ToString(), this->TypeInfo.ToString(), storage->GetCurrentTraceback());
		MyBytecodeEncoder::CopyVariable(instructions, cond, this, object);
	}
	else
	{
		MyClassDef* cls = object->TypeInfo.GetClassDef();
		if (cls == nullptr) return CompileError::CorruptError::CorruptClassError(this->TypeInfo.ToString(), storage->GetCurrentTraceback());
		const MyFunctionDef* castor = cls->GetDefaultCastorFor(this->TypeInfo, meta, storage);
		if (castor == nullptr) throw std::runtime_error("You shouldn't be here");
		return castor->Call(instructions, { { { object } } }, storage);
	}

	return { this };
}
BooleanResult<MyGeneralObject> MyStoredObject::ExplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyPrimitiveConstant& object, const MyMetaData& meta, MyObjectStorage* storage)
{
	const MyTypeDef& object_type = object.GetType();
	bool is_same = this->TypeInfo.IsSameType(object_type);
	MyTypeDef::MyPrimitiveType this_primitive_type = this->TypeInfo.GetPrimitiveType();
	MyTypeDef::MyPrimitiveType other_primitive_type = object_type.GetPrimitiveType();

	if (!object_type.IsExplicitlyConvertibleTo(this->TypeInfo, meta, storage)) return CompileError::TypeCastError::CastError(object_type.ToString(), this->TypeInfo.ToString(), storage->GetCurrentTraceback());
	else if (is_same && this->TypeInfo.IsPrimitive())
	{
		this->CompileConstant.emplace(object);
		MyBytecodeEncoder::SetVariable(instructions, cond, this, object);
	}
	else if (is_same && this->TypeInfo.IsPointer() && object_type.IsPointer() && this->TypeInfo.GetPointerLevel() == object_type.GetPointerLevel())
	{
		this->CompileConstant.reset();
		MyBytecodeEncoder::SetVariable(instructions, cond, this, object);
	}
	else if (MyTypeDef::IsFloatingPoint(this_primitive_type) || MyTypeDef::IsFloatingPoint(other_primitive_type))
	{
		const BooleanResult<MyPrimitiveConstant>& result = object.AsType(storage, this_primitive_type, this->TypeInfo.GetTypeQualifiers());
		if (!result) return result.GetError();
		const MyPrimitiveConstant& casted = result.GetData();
		this->CompileConstant.emplace(casted);
		MyBytecodeEncoder::SetVariable(instructions, cond, this, casted);
	}
	else if (MyTypeDef::IsIntegral(this_primitive_type) && MyTypeDef::IsIntegral(other_primitive_type))
	{
		const BooleanResult<MyPrimitiveConstant>& result = object.AsType(storage, this_primitive_type, this->TypeInfo.GetTypeQualifiers());
		if (!result) return result.GetError();
		const MyPrimitiveConstant& casted = result.GetData();
		this->CompileConstant.emplace(casted);
		MyBytecodeEncoder::SetVariable(instructions, cond, this, casted);
	}
	else
	{
		MyClassDef* cls = object_type.GetClassDef();
		if (cls == nullptr) return CompileError::CorruptError::CorruptClassError(this->TypeInfo.ToString(), storage->GetCurrentTraceback());
		const MyFunctionDef* castor = cls->GetDefaultCastorFor(this->TypeInfo, meta, storage);
		if (castor == nullptr) throw std::runtime_error("You shouldn't be here");
		this->CompileConstant.reset();
		return castor->Call(instructions, { { { object } } }, storage);
	}

	return { this };
}
BooleanResult<MyGeneralObject> MyStoredObject::ImplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyPrimitiveConstant& object, const MyMetaData& meta, MyObjectStorage* storage)
{
	const MyTypeDef& object_type = object.GetType();
	bool is_same = this->TypeInfo.IsSameType(object_type);
	MyTypeDef::MyPrimitiveType this_primitive_type = this->TypeInfo.GetPrimitiveType();
	MyTypeDef::MyPrimitiveType other_primitive_type = object_type.GetPrimitiveType();
	
	if (!object_type.IsImplicitlyConvertibleTo(this->TypeInfo, meta, storage)) return CompileError::TypeCastError::ImplicitTypeCastError(object_type.ToString(), this->TypeInfo.ToString(), storage->GetCurrentTraceback());
	else if (is_same && this->TypeInfo.IsPrimitive())
	{
		this->CompileConstant.emplace(object);
		MyBytecodeEncoder::SetVariable(instructions, cond, this, object);
	}
	else if (is_same && this->TypeInfo.IsPointer() && object_type.IsPointer() && this->TypeInfo.GetPointerLevel() == object_type.GetPointerLevel())
	{
		this->CompileConstant.reset();
		MyBytecodeEncoder::SetVariable(instructions, cond, this, object);
	}
	else if (MyTypeDef::IsFloatingPoint(this_primitive_type) || MyTypeDef::IsFloatingPoint(other_primitive_type))
	{
		const BooleanResult<MyPrimitiveConstant>& result = object.AsType(storage, this_primitive_type, this->TypeInfo.GetTypeQualifiers());
		if (!result) return result.GetError();
		const MyPrimitiveConstant& casted = result.GetData();
		this->CompileConstant.emplace(casted);
		MyBytecodeEncoder::SetVariable(instructions, cond, this, casted);
	}
	else if (MyTypeDef::IsIntegral(this->TypeInfo.GetPrimitiveType()) && MyTypeDef::IsIntegral(object_type.GetPrimitiveType()))
	{
		const BooleanResult<MyPrimitiveConstant>& result = object.AsType(storage, this->TypeInfo.GetPrimitiveType(), this->TypeInfo.GetTypeQualifiers());
		if (!result) return result.GetError();
		const MyPrimitiveConstant& casted = result.GetData();
		this->CompileConstant.emplace(casted);
		MyBytecodeEncoder::SetVariable(instructions, cond, this, casted);
	}
	else
	{
		MyClassDef* cls = object_type.GetClassDef();
		if (cls == nullptr) return CompileError::CorruptError::CorruptClassError(this->TypeInfo.ToString(), storage->GetCurrentTraceback());
		const MyFunctionDef* castor = cls->GetDefaultCastorFor(this->TypeInfo, meta, storage);
		if (castor == nullptr) throw std::runtime_error("You shouldn't be here");
		this->CompileConstant.reset();
		return castor->Call(instructions, { { { object } } }, storage);
	}

	return { this };
}
BooleanResult<MyGeneralObject> MyStoredObject::ExplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyEnumConstant& object, const MyMetaData& meta, MyObjectStorage* storage)
{
	throw std::runtime_error("Not implemented");
}
BooleanResult<MyGeneralObject> MyStoredObject::ImplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyEnumConstant& object, const MyMetaData& meta, MyObjectStorage* storage)
{
	const MyTypeDef& object_type = object.GetType();
	bool is_same = this->TypeInfo.IsSameType(object_type);
	MyTypeDef::MyPrimitiveType this_primitive_type = this->TypeInfo.GetPrimitiveType();
	MyTypeDef::MyPrimitiveType other_primitive_type = object_type.GetPrimitiveType();
	
	if (!object_type.IsImplicitlyConvertibleTo(this->TypeInfo, meta, storage)) return CompileError::TypeCastError::ImplicitTypeCastError(object_type.ToString(), this->TypeInfo.ToString(), storage->GetCurrentTraceback());
	else if (is_same && this->TypeInfo.IsPrimitive())
	{
		this->CompileConstant.emplace(object);
		MyBytecodeEncoder::SetVariable(instructions, cond, this, object);
	}
	else if (is_same && this->TypeInfo.IsPointer() && object_type.IsPointer() && this->TypeInfo.GetPointerLevel() == object_type.GetPointerLevel())
	{
		this->CompileConstant.reset();
		MyBytecodeEncoder::SetVariable(instructions, cond, this, object);
	}
	else if (MyTypeDef::IsFloatingPoint(this_primitive_type) || MyTypeDef::IsFloatingPoint(other_primitive_type))
	{
		const BooleanResult<MyPrimitiveConstant>& result = object.AsType(storage, this_primitive_type, this->TypeInfo.GetTypeQualifiers());
		if (!result) return result.GetError();
		this->CompileConstant.emplace(result.GetData());
		MyBytecodeEncoder::SetVariable(instructions, cond, this, result.GetData());
	}
	else if (MyTypeDef::IsIntegral(this->TypeInfo.GetPrimitiveType()) && MyTypeDef::IsIntegral(object_type.GetPrimitiveType()))
	{
		const BooleanResult<MyPrimitiveConstant>& result = object.AsType(storage, this->TypeInfo.GetPrimitiveType(), this->TypeInfo.GetTypeQualifiers());
		if (!result) return result.GetError();
		this->CompileConstant.emplace(result.GetData());
		MyBytecodeEncoder::SetVariable(instructions, cond, this, object);
	}
	else
	{
		MyClassDef* cls = object_type.GetClassDef();
		if (cls == nullptr) return CompileError::CorruptError::CorruptClassError(this->TypeInfo.ToString(), storage->GetCurrentTraceback());
		const MyFunctionDef* castor = cls->GetDefaultCastorFor(this->TypeInfo, meta, storage);
		if (castor == nullptr) throw std::runtime_error("You shouldn't be here");
		this->CompileConstant.reset();
		return castor->Call(instructions, { { { object } } }, storage);
	}

	return { this };
}
BooleanResult<MyGeneralObject> MyStoredObject::ExplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyGeneralObject& object, const MyMetaData& meta, MyObjectStorage* storage)
{
	if (object.IsVariable()) return this->ExplicitAssignFrom(instructions, cond, object.GetVariable(), meta, storage);
	else if (object.IsPrimitiveConstant()) return this->ExplicitAssignFrom(instructions, cond, object.GetPrimitiveConstant(), meta, storage);
	else if (object.IsEnumConstant()) return this->ExplicitAssignFrom(instructions, cond, object.GetEnumConstant(), meta, storage);
	else return MyCompileError::TypeCastError(L"Cannot assign from non-storable type", storage->GetCurrentTraceback());
}
BooleanResult<MyGeneralObject> MyStoredObject::ImplicitAssignFrom(celestial_instruction_stack& instructions, ConditionFlags cond, const MyGeneralObject& object, const MyMetaData& meta, MyObjectStorage* storage)
{
	if (object.IsVariable()) return this->ImplicitAssignFrom(instructions, cond, object.GetVariable(), meta, storage);
	else if (object.IsPrimitiveConstant()) return this->ImplicitAssignFrom(instructions, cond, object.GetPrimitiveConstant(), meta, storage);
	else if (object.IsEnumConstant()) return this->ImplicitAssignFrom(instructions, cond, object.GetEnumConstant(), meta, storage);
	else return MyCompileError::TypeCastError(L"Cannot assign from non-storable type", storage->GetCurrentTraceback());
}
BooleanResult<MyGeneralObject> MyStoredObject::ApplyOperator(celestial_instruction_stack& instructions, ConditionFlags cond, const std::wstring& op, const MyCallableArguments& arguments, const MyMetaData& meta, MyObjectStorage* storage)
{
	if (this->TypeInfo.IsPointerLike())
	{
		if (arguments.size() != 1 || arguments.GetPositionalArguments().size() != 1) return MyCompileError::ArgumentOverflowError(L"Primitive type operator [ " + this->TypeInfo.ToString() + L" ] takes 1 positional argument", storage->GetCurrentTraceback());
		const MyGeneralObject argument = arguments[0];

		if (op == L"=") return this->ImplicitAssignFrom(instructions, cond, argument, meta, storage);
		else throw std::runtime_error("Not implemented");
	}
	else if (this->TypeInfo.IsPrimitive())
	{
		if (arguments.size() != 1 || arguments.GetPositionalArguments().size() != 1) return MyCompileError::ArgumentOverflowError(L"Primitive type operator [ " + this->TypeInfo.ToString() + L" ] takes 1 positional argument", storage->GetCurrentTraceback());
		const MyGeneralObject argument = arguments[0];
		
		if (op == L"=") return this->ImplicitAssignFrom(instructions, cond, argument, meta, storage);
		else throw std::runtime_error("Not implemented");
	}
	else
	{
		MyClassDef* cls = this->TypeInfo.GetClassDef();
		throw std::runtime_error("Not implemented");
	}
}