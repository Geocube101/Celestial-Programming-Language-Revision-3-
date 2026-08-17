#include "../../../Headers/Compiletime/Objects/ConstantObject.h"

#include "../../../Headers/Compiletime/Result.h"
#include "../../../Headers/Compiletime/Objects/EnumDef.h"

/* MyPrimitiveConstant */

template <typename T>
	requires ((std::is_integral_v<T> || std::is_floating_point_v<T> || std::is_base_of_v<Integral, T>) && sizeof(T) <= CELESTIAL_MAX_INTEGRAL_SIZE)
BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateFromPrimitive(MyObjectStorage* storage, MyTypeDef::MyPrimitiveType primitive_type, T object, const MyTypeQualifiers& qualifiers)
{
	MyPrimitiveConstant constant;
	const BooleanResult<MyTypeDef>& type_def = MyTypeDef::CreatePrimitive(storage, primitive_type, qualifiers);
	if (!type_def) return type_def.GetError();
	constant.TypeDef = type_def.GetData();
	constant.SignedNegative = object < 0 && (qualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::SIGNED) || !qualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::UNSIGNED));
	constant.SetBuffer<T>(object);
	return constant;
}

BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateBool(MyObjectStorage* storage, bool x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::BOOL, static_cast<uint8_t>(x), qualifiers);
}
BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateBit(MyObjectStorage* storage, bool x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::BIT, static_cast<uint8_t>(x), qualifiers);
}

BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateChar(MyObjectStorage* storage, char x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::CHAR, x, qualifiers);
}
BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateByte(MyObjectStorage* storage, byte x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::BYTE, x, qualifiers);
}
BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateTiny(MyObjectStorage* storage, int8_t x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::TINY, x, qualifiers);
}

BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateWChar(MyObjectStorage* storage, wchar_t x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::WCHAR, x, qualifiers);
}
BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateWByte(MyObjectStorage* storage, uint16_t x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::WBYTE, x, qualifiers);
}
BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateShort(MyObjectStorage* storage, int16_t x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::SHORT, x, qualifiers);
}

BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateMedium(MyObjectStorage* storage, uint24_t x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::MEDIUM, x, qualifiers);
}
BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateColor(MyObjectStorage* storage, int24_t x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::COLOR, x, qualifiers);
}

BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateInt(MyObjectStorage* storage, int32_t x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::INT, x, qualifiers);
}

BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateAddress(MyObjectStorage* storage, uint64_t x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::ADDRESS, x, qualifiers);
}
BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateLong(MyObjectStorage* storage, int64_t x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::LONG, x, qualifiers);
}

BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateExtreme(MyObjectStorage* storage, const int128_t& x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::EXTREME, x, qualifiers);
}

BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateFloat(MyObjectStorage* storage, float x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::FLOAT, x, qualifiers);
}
BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateDouble(MyObjectStorage* storage, double x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::DOUBLE, x, qualifiers);
}
BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::CreateQuadruple(MyObjectStorage* storage, long double x, const MyTypeQualifiers& qualifiers)
{
	return MyPrimitiveConstant::CreateFromPrimitive(storage, MyTypeDef::MyPrimitiveType::QUADRUPLE, x, qualifiers);
}

MyPrimitiveConstant::MyPrimitiveConstant() : TypeDef(MyTypeDef::VOID()) {}

void MyPrimitiveConstant::GetBytes(std::vector<byte>& bytes) const
{
	for (size_t i = 0; i < CELESTIAL_MAX_INTEGRAL_SIZE; ++i) bytes.push_back(this->Buffer[i]);
}

bool MyPrimitiveConstant::operator== (const MyPrimitiveConstant& other) const
{
	for (byte i = 0; i < CELESTIAL_MAX_INTEGRAL_SIZE; ++i) if (this->Buffer[i] != other.Buffer[i]) return false;
	return this->TypeDef == other.TypeDef && this->SignedNegative == other.SignedNegative;
}

bool MyPrimitiveConstant::IsNegative() const
{
	switch (this->TypeDef.GetPrimitiveType())
	{
		case MyTypeDef::MyPrimitiveType::FLOAT:
			return this->GetAs<float>() < 0;
		case MyTypeDef::MyPrimitiveType::DOUBLE:
			return this->GetAs<double>() < 0;
		case MyTypeDef::MyPrimitiveType::QUADRUPLE:
			return this->GetAs<long double>() < 0;
		default:
			return this->GetAs<int64_t>() < 0;
	}
}

const MyTypeDef& MyPrimitiveConstant::GetType() const
{
	return this->TypeDef;
}

BooleanResult<MyPrimitiveConstant> MyPrimitiveConstant::AsType(MyObjectStorage* storage, MyTypeDef::MyPrimitiveType type, const MyTypeQualifiers& qualifiers) const
{
	MyTypeDef::MyPrimitiveType primitive_type = this->TypeDef.GetPrimitiveType();
	if (primitive_type == type) return *this;

	switch (primitive_type)
	{
		case MyTypeDef::MyPrimitiveType::FLOAT:
			switch (type)
			{
				case MyTypeDef::MyPrimitiveType::BOOL:
					return MyPrimitiveConstant::CreateBool(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::BIT:
					return MyPrimitiveConstant::CreateBit(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::CHAR:
					return MyPrimitiveConstant::CreateChar(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::BYTE:
					return MyPrimitiveConstant::CreateByte(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::TINY:
					return MyPrimitiveConstant::CreateTiny(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::WCHAR:
					return MyPrimitiveConstant::CreateWChar(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::WBYTE:
					return MyPrimitiveConstant::CreateWByte(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::SHORT:
					return MyPrimitiveConstant::CreateShort(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::MEDIUM:
					return MyPrimitiveConstant::CreateMedium(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::COLOR:
					return MyPrimitiveConstant::CreateColor(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::INT:
					return MyPrimitiveConstant::CreateInt(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::FLOAT:
					return MyPrimitiveConstant::CreateFloat(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::ADDRESS:
					return MyPrimitiveConstant::CreateAddress(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::LONG:
					return MyPrimitiveConstant::CreateLong(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::DOUBLE:
					return MyPrimitiveConstant::CreateDouble(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::EXTREME:
					return MyPrimitiveConstant::CreateExtreme(storage, this->GetAs<float>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::QUADRUPLE:
					return MyPrimitiveConstant::CreateQuadruple(storage, this->GetAs<float>(), qualifiers);
				default:
					throw std::runtime_error("You shouldn't be here - Invalid primitive type");
			}
		case MyTypeDef::MyPrimitiveType::DOUBLE:
			switch (type)
			{
				case MyTypeDef::MyPrimitiveType::BOOL:
					return MyPrimitiveConstant::CreateBool(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::BIT:
					return MyPrimitiveConstant::CreateBit(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::CHAR:
					return MyPrimitiveConstant::CreateChar(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::BYTE:
					return MyPrimitiveConstant::CreateByte(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::TINY:
					return MyPrimitiveConstant::CreateTiny(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::WCHAR:
					return MyPrimitiveConstant::CreateWChar(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::WBYTE:
					return MyPrimitiveConstant::CreateWByte(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::SHORT:
					return MyPrimitiveConstant::CreateShort(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::MEDIUM:
					return MyPrimitiveConstant::CreateMedium(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::COLOR:
					return MyPrimitiveConstant::CreateColor(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::INT:
					return MyPrimitiveConstant::CreateInt(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::FLOAT:
					return MyPrimitiveConstant::CreateFloat(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::ADDRESS:
					return MyPrimitiveConstant::CreateAddress(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::LONG:
					return MyPrimitiveConstant::CreateLong(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::DOUBLE:
					return MyPrimitiveConstant::CreateDouble(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::EXTREME:
					return MyPrimitiveConstant::CreateExtreme(storage, this->GetAs<double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::QUADRUPLE:
					return MyPrimitiveConstant::CreateQuadruple(storage, this->GetAs<double>(), qualifiers);
				default:
					throw std::runtime_error("You shouldn't be here - Invalid primitive type");
			}
		case MyTypeDef::MyPrimitiveType::QUADRUPLE:
			switch (type)
			{
				case MyTypeDef::MyPrimitiveType::BOOL:
					return MyPrimitiveConstant::CreateBool(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::BIT:
					return MyPrimitiveConstant::CreateBit(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::CHAR:
					return MyPrimitiveConstant::CreateChar(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::BYTE:
					return MyPrimitiveConstant::CreateByte(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::TINY:
					return MyPrimitiveConstant::CreateTiny(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::WCHAR:
					return MyPrimitiveConstant::CreateWChar(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::WBYTE:
					return MyPrimitiveConstant::CreateWByte(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::SHORT:
					return MyPrimitiveConstant::CreateShort(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::MEDIUM:
					return MyPrimitiveConstant::CreateMedium(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::COLOR:
					return MyPrimitiveConstant::CreateColor(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::INT:
					return MyPrimitiveConstant::CreateInt(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::FLOAT:
					return MyPrimitiveConstant::CreateFloat(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::ADDRESS:
					return MyPrimitiveConstant::CreateAddress(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::LONG:
					return MyPrimitiveConstant::CreateLong(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::DOUBLE:
					return MyPrimitiveConstant::CreateDouble(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::EXTREME:
					return MyPrimitiveConstant::CreateExtreme(storage, this->GetAs<long double>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::QUADRUPLE:
					return MyPrimitiveConstant::CreateQuadruple(storage, this->GetAs<long double>(), qualifiers);
				default:
					throw std::runtime_error("You shouldn't be here - Invalid primitive type");
			}
		default:
			switch (type)
			{
				case MyTypeDef::MyPrimitiveType::BOOL:
					return MyPrimitiveConstant::CreateBool(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::BIT:
					return MyPrimitiveConstant::CreateBit(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::CHAR:
					return MyPrimitiveConstant::CreateChar(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::BYTE:
					return MyPrimitiveConstant::CreateByte(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::TINY:
					return MyPrimitiveConstant::CreateTiny(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::WCHAR:
					return MyPrimitiveConstant::CreateWChar(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::WBYTE:
					return MyPrimitiveConstant::CreateWByte(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::SHORT:
					return MyPrimitiveConstant::CreateShort(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::MEDIUM:
					return MyPrimitiveConstant::CreateMedium(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::COLOR:
					return MyPrimitiveConstant::CreateColor(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::INT:
					return MyPrimitiveConstant::CreateInt(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::FLOAT:
					return MyPrimitiveConstant::CreateFloat(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::ADDRESS:
					return MyPrimitiveConstant::CreateAddress(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::LONG:
					return MyPrimitiveConstant::CreateLong(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::DOUBLE:
					return MyPrimitiveConstant::CreateDouble(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::EXTREME:
					return MyPrimitiveConstant::CreateExtreme(storage, this->GetAs<uint64_t>(), qualifiers);
				case MyTypeDef::MyPrimitiveType::QUADRUPLE:
					return MyPrimitiveConstant::CreateQuadruple(storage, this->GetAs<uint64_t>(), qualifiers);
				default:
					throw std::runtime_error("You shouldn't be here - Invalid primitive type");
			}
	}
}

/* MyEnumConstant */

MyEnumConstant::MyEnumConstant() : EnumDef(nullptr) {}
MyEnumConstant::MyEnumConstant(const MyPrimitiveConstant& primitive_constant, MyEnumDef* enum_def) : MyPrimitiveConstant(primitive_constant), EnumDef(enum_def) {}

bool MyEnumConstant::operator== (const MyEnumConstant& other) const
{
	return MyPrimitiveConstant::operator==(other) && this->EnumDef == other.EnumDef;
}

const MyEnumDef* MyEnumConstant::GetEnumDef() const
{
	return this->EnumDef;
}

MyTypeDef MyEnumConstant::GetType() const
{
	return MyTypeDef::CreateFromEnumDef(this->EnumDef);
}