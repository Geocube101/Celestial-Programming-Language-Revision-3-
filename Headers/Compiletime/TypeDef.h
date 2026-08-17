#pragma once

#include "../Utility/Qualifiers.h"
#include "Grammar.h"
#include "Util/Common.h"
#include "Util/MetaData.h"

#include <string>

class MyClassDef;
class MyEnumDef;
class MyObjectStorage;
template <typename T>
class BooleanResult;

enum class IntegerSignedness : byte { SIGNED, UNSIGNED, POSITIVE, NEGATIVE };

class MyTypeDef
{
public:
	enum class MyPrimitiveType : byte { NONE, VOID, TYPE, FUNCTION, MODULE, NAMESPACE, ENUM, BOOL, BIT, CHAR, BYTE, TINY, WCHAR, WBYTE, SHORT, MEDIUM, COLOR, INT, FLOAT, ADDRESS, LONG, DOUBLE, EXTREME, QUADRUPLE };
private:
	bool IsPointerReference = false;
	bool IsGeneric = false;
	uint64_t ArrayLength = 0;
	MyPrimitiveType PrimitiveType = MyPrimitiveType::NONE;
	MyTypeable* EnumClassDef = nullptr;
	MyTypeQualifiers TypeQualifiers = 0;
	std::vector<MyTypeDef> PointerBases;
	std::vector<std::vector<MyTypeDef>> ContainerTypes;
public:
	static bool IsImplicitlyUnsigned(MyPrimitiveType type);
	static bool IsFloatingPoint(MyPrimitiveType type);
	static bool IsIntegral(MyPrimitiveType type);
	static bool IsStorable(MyPrimitiveType type);

	static MyPrimitiveType Parse(const std::wstring& string);

	static MyPrimitiveType NearestSignedVariant(MyPrimitiveType type);

	static std::wstring ToString(MyPrimitiveType type);

	static const MyTypeDef& NONE();
	static const MyTypeDef& VOID();
	static const MyTypeDef& TYPE();
	static const MyTypeDef& FUNCTION();
	static const MyTypeDef& MODULE();
	static const MyTypeDef& NAMESPACE();
	static const MyTypeDef& ENUM();

	static MyTypeDef CreateStackedPointer(MyTypeDef base_type, bool is_reference, celestial_pointer_level_t pointer_level, const MyTypeQualifiers& type_qualifiers = 0);
	static MyTypeDef CreateFromEnumDef(MyEnumDef* enum_def);
	static BooleanResult<MyTypeDef> CreatePrimitive(const MyObjectStorage* storage, MyPrimitiveType primitive_type, const MyTypeQualifiers& type_qualifiers = 0);
	static BooleanResult<MyTypeDef> CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage);
	static BooleanResult<MyTypeDef> CreateFromString(const std::wstring& string, const MyMetaData& meta, MyObjectStorage* storage);
	static BooleanResult<MyTypeDef> CreateFromLiteralConverter(const std::wstring& literal_converter, MyPrimitiveType default_type, MyObjectStorage* storage);

	MyTypeDef(MyTypeable* typeable, const std::vector<std::vector<MyTypeDef>>& container_types = {}, const MyTypeQualifiers& type_qualifiers = 0);

	bool operator== (const MyTypeDef& other) const;

	bool IsNone() const;
	bool IsPointer() const;
	bool IsReference() const;
	bool IsPointerLike() const;
	bool IsPrimitive() const;
	bool IsPrimitivePointer() const;
	bool IsVoidType() const;
	bool IsFunctionType() const;
	bool IsModuleType() const;
	bool IsNamespaceType() const;
	bool IsEnumType() const;
	bool IsTypeType() const;

	bool IsSameType(const MyTypeDef& other) const;
	bool IsSigned() const;
	bool IsUnsigned() const;
	bool IsTemplateType() const;
	bool IsArray() const;
	bool IsUnboundedArray() const;

	bool IsImplicitlyConvertibleTo(const MyTypeDef& other, const MyMetaData& meta, MyObjectStorage* storage) const;
	bool IsExplicitlyConvertibleTo(const MyTypeDef& other, const MyMetaData& meta, MyObjectStorage* storage) const;

	MyPrimitiveType GetPrimitiveType() const;
	IntegerSignedness GetIntegerSignedness() const;

	celestial_size_t GetBaseSize() const;
	celestial_size_t GetSize() const;

	MyTypeable* GetTypeable() const;
	MyClassDef* GetClassDef() const;
	MyEnumDef* GetEnumDef() const;

	size_t GetPointerLevel() const;

	const MyTypeQualifiers& GetTypeQualifiers() const;

	MyTypeDef CreatePointer(const MyTypeQualifiers& type_qualifiers = 0) const;
	MyTypeDef CreateReference(const MyTypeQualifiers& type_qualifiers = 0) const;
	MyTypeDef CreateGeneric() const;
	MyTypeDef CreateArray(uint64_t size) const;

	MyTypeDef GetArrayBase() const;

	std::wstring ToString() const;
};

template <>
struct std::hash<MyTypeDef>
{
	size_t operator()(const MyTypeDef& type) const;
};