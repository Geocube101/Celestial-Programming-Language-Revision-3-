#pragma once

#include "../../Utility/StandardUtil.h"
#include "../../Utility/BigInteger.h"
#include "../TypeDef.h"

class MyEnumDef;
class MyObjectStorage;
template <typename SuccessType>
class BooleanResult;

class MyPrimitiveConstant
{
private:
	MyTypeDef TypeDef;
	byte Buffer[CELESTIAL_MAX_INTEGRAL_SIZE];
	bool SignedNegative;

	template <typename T>
		requires ((std::is_integral_v<T> || std::is_floating_point_v<T> || std::is_base_of_v<Integral, T>) && sizeof(T) <= CELESTIAL_MAX_INTEGRAL_SIZE)
	void SetBuffer(T object)
	{
		const byte* ptr = pointer_cast<const byte>(&object);
		for (size_t i = 0; i < sizeof(T); ++i) this->Buffer[i] = ptr[i];
	}

	template <typename T>
		requires ((std::is_integral_v<T> || std::is_floating_point_v<T> || std::is_base_of_v<Integral, T>) && sizeof(T) <= CELESTIAL_MAX_INTEGRAL_SIZE)
	void GetBuffer(T& object) const
	{
		byte* ptr = pointer_cast<byte>(&object);
		for (size_t i = 0; i < sizeof(T); ++i) ptr[i] = this->Buffer[i];
	}
public:
	template <typename T>
		requires ((std::is_integral_v<T> || std::is_floating_point_v<T> || std::is_base_of_v<Integral, T>) && sizeof(T) <= CELESTIAL_MAX_INTEGRAL_SIZE)
	static BooleanResult<MyPrimitiveConstant> CreateFromPrimitive(MyObjectStorage* storage, MyTypeDef::MyPrimitiveType primitive_type, T object, const MyTypeQualifiers& qualifiers);

	static BooleanResult<MyPrimitiveConstant> CreateBool(MyObjectStorage* storage, bool x, const MyTypeQualifiers& qualifiers = 0);
	static BooleanResult<MyPrimitiveConstant> CreateBit(MyObjectStorage* storage, bool x, const MyTypeQualifiers& qualifiers = 0);

	static BooleanResult<MyPrimitiveConstant> CreateChar(MyObjectStorage* storage, char x, const MyTypeQualifiers& qualifiers = 0);
	static BooleanResult<MyPrimitiveConstant> CreateByte(MyObjectStorage* storage, byte x, const MyTypeQualifiers& qualifiers = 0);
	static BooleanResult<MyPrimitiveConstant> CreateTiny(MyObjectStorage* storage, int8_t x, const MyTypeQualifiers& qualifiers = 0);

	static BooleanResult<MyPrimitiveConstant> CreateWChar(MyObjectStorage* storage, wchar_t x, const MyTypeQualifiers& qualifiers = 0);
	static BooleanResult<MyPrimitiveConstant> CreateWByte(MyObjectStorage* storage, uint16_t x, const MyTypeQualifiers& qualifiers = 0);
	static BooleanResult<MyPrimitiveConstant> CreateShort(MyObjectStorage* storage, int16_t x, const MyTypeQualifiers& qualifiers = 0);

	static BooleanResult<MyPrimitiveConstant> CreateMedium(MyObjectStorage* storage, uint24_t x, const MyTypeQualifiers& qualifiers = 0);
	static BooleanResult<MyPrimitiveConstant> CreateColor(MyObjectStorage* storage, int24_t x, const MyTypeQualifiers& qualifiers = 0);

	static BooleanResult<MyPrimitiveConstant> CreateInt(MyObjectStorage* storage, int32_t x, const MyTypeQualifiers& qualifiers = 0);

	static BooleanResult<MyPrimitiveConstant> CreateAddress(MyObjectStorage* storage, uint64_t x, const MyTypeQualifiers& qualifiers = 0);
	static BooleanResult<MyPrimitiveConstant> CreateLong(MyObjectStorage* storage, int64_t x, const MyTypeQualifiers& qualifiers = 0);

	static BooleanResult<MyPrimitiveConstant> CreateExtreme(MyObjectStorage* storage, const int128_t& x, const MyTypeQualifiers& qualifiers = 0);

	static BooleanResult<MyPrimitiveConstant> CreateFloat(MyObjectStorage* storage, float x, const MyTypeQualifiers& qualifiers = 0);
	static BooleanResult<MyPrimitiveConstant> CreateDouble(MyObjectStorage* storage, double x, const MyTypeQualifiers& qualifiers = 0);
	static BooleanResult<MyPrimitiveConstant> CreateQuadruple(MyObjectStorage* storage, long double x, const MyTypeQualifiers& qualifiers = 0);

	MyPrimitiveConstant();

	void GetBytes(std::vector<byte>& bytes) const;

	bool operator== (const MyPrimitiveConstant& other) const;

	bool IsNegative() const;

	template <typename T>
		requires ((std::is_integral_v<T> || std::is_floating_point_v<T> || std::is_base_of_v<Integral, T>) && sizeof(T) <= CELESTIAL_MAX_INTEGRAL_SIZE)
	T GetAs() const
	{
		celestial_size_t size = this->TypeDef.GetSize();
		T result = (this->SignedNegative && size > 1) ? -1 : 0;
		byte byte_size = static_cast<byte>((size >> 3) + (size & 0b111 != 0));
		memcpy(&result, this->Buffer, min(sizeof(T), byte_size));
		return result;
	}

	BooleanResult<MyPrimitiveConstant> AsType(MyObjectStorage* storage, MyTypeDef::MyPrimitiveType type, const MyTypeQualifiers& qualifiers = 0) const;

	const MyTypeDef& GetType() const;
};

class MyEnumConstant : public MyPrimitiveConstant
{
private:
	MyEnumDef* EnumDef;
public:
	MyEnumConstant();
	MyEnumConstant(const MyPrimitiveConstant& primitive_constant, MyEnumDef* enum_def);

	bool operator== (const MyEnumConstant& other) const;

	const MyEnumDef* GetEnumDef() const;

	MyTypeDef GetType() const;
};