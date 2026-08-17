#include "../../Headers/Compiletime/TypeDef.h"

#include "../../Headers/Compiletime/Objects/ClassDef.h"
#include "../../Headers/Compiletime/Objects/EnumDef.h"
#include "../../Headers/Compiletime/CompileError.h"
#include "../../Headers/Compiletime/Compiler.h"
#include "../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../Headers/Compiletime/Result.h"
#include "../../Headers/Compiletime/Lexer/Lexer.h"
#include "../../Headers/Utility/Stream.h"

/* MyTypeDef */
MyTypeDef MyTypeDef::CreateStackedPointer(MyTypeDef base_type, bool is_reference, celestial_pointer_level_t pointer_level, const MyTypeQualifiers& type_qualifiers)
{
	for (celestial_pointer_level_t i = 0; i < pointer_level; ++i) base_type = (is_reference) ? base_type.CreateReference(type_qualifiers) : base_type.CreatePointer(type_qualifiers);
	return base_type;
}
MyTypeDef MyTypeDef::CreateFromEnumDef(MyEnumDef* enum_def)
{
	MyTypeDef primitive_type = enum_def->GetBaseEnumType();
	primitive_type.EnumClassDef = enum_def;
	return primitive_type;
}

bool MyTypeDef::IsImplicitlyUnsigned(MyPrimitiveType type)
{
	switch (type)
	{
		case MyPrimitiveType::BOOL:
		case MyPrimitiveType::BIT:
		case MyPrimitiveType::CHAR:
		case MyPrimitiveType::BYTE:
		case MyPrimitiveType::WCHAR:
		case MyPrimitiveType::WBYTE:
		case MyPrimitiveType::COLOR:
		case MyPrimitiveType::ADDRESS:
			return true;
		default:
			return false;
	}
}
bool MyTypeDef::IsFloatingPoint(MyPrimitiveType type)
{
	return type == MyPrimitiveType::FLOAT || type == MyPrimitiveType::DOUBLE || type == MyPrimitiveType::QUADRUPLE;
}
bool MyTypeDef::IsIntegral(MyPrimitiveType type)
{
	switch (type)
	{
		case MyPrimitiveType::NONE:
		case MyPrimitiveType::VOID:
		case MyPrimitiveType::TYPE:
		case MyPrimitiveType::FUNCTION:
		case MyPrimitiveType::MODULE:
		case MyPrimitiveType::NAMESPACE:
		case MyPrimitiveType::FLOAT:
		case MyPrimitiveType::DOUBLE:
		case MyPrimitiveType::QUADRUPLE:
			return false;
		default:
			return true;
	}
}
bool MyTypeDef::IsStorable(MyPrimitiveType type)
{
	switch (type)
	{
		case MyPrimitiveType::NONE:
		case MyPrimitiveType::VOID:
		case MyPrimitiveType::TYPE:
		case MyPrimitiveType::FUNCTION:
		case MyPrimitiveType::MODULE:
		case MyPrimitiveType::NAMESPACE:
		case MyPrimitiveType::ENUM:
			return false;
		default:
			return true;
	}
}

MyTypeDef::MyPrimitiveType MyTypeDef::Parse(const std::wstring& string)
{
	static std::wstring STRINGS[] = { L"NONE", L"VOID", L"TYPE", L"FUNCTION", L"MODULE", L"NAMESPACE", L"ENUM", L"BOOL", L"BIT", L"CHAR", L"BYTE", L"TINY", L"WCHAR", L"WBYTE", L"SHORT", L"MEDIUM", L"COLOR", L"INT", L"FLOAT", L"ADDRESS", L"LONG", L"DOUBLE", L"EXTREME", L"QUADRUPLE"};
	static std::wstring* BEGIN = std::begin(STRINGS);
	static std::wstring* END = std::end(STRINGS);
	std::wstring* iter = std::find(BEGIN, END, STRING::toUpper(string));
	return (iter == END) ? MyPrimitiveType::NONE : static_cast<MyPrimitiveType>(std::distance(BEGIN, iter));
}

MyTypeDef::MyPrimitiveType MyTypeDef::NearestSignedVariant(MyPrimitiveType type)
{
	switch (type)
	{
		case MyPrimitiveType::CHAR:
		case MyPrimitiveType::BYTE:
		case MyPrimitiveType::TINY:
			return MyPrimitiveType::TINY;
		case MyPrimitiveType::WCHAR:
		case MyPrimitiveType::WBYTE:
		case MyPrimitiveType::SHORT:
			return MyPrimitiveType::SHORT;
		case MyPrimitiveType::COLOR:
		case MyPrimitiveType::MEDIUM:
			return MyPrimitiveType::MEDIUM;
		case MyPrimitiveType::ADDRESS:
		case MyPrimitiveType::LONG:
			return MyPrimitiveType::LONG;
		default:
			return type;
	}
}

std::wstring MyTypeDef::ToString(MyPrimitiveType type)
{
	switch (type)
	{
		case MyPrimitiveType::VOID:
			return L"void";
		case MyPrimitiveType::TYPE:
			return L"<TYPE>";
		case MyPrimitiveType::FUNCTION:
			return L"<FUNCTION>";
		case MyPrimitiveType::MODULE:
			return L"<MODULE>";
		case MyPrimitiveType::NAMESPACE:
			return L"<NAMESPACE>";
		case MyPrimitiveType::ENUM:
			return L"<ENUM>";
		case MyPrimitiveType::BOOL:
			return L"bool";
		case MyPrimitiveType::BIT:
			return L"bit";
		case MyPrimitiveType::CHAR:
			return L"char";
		case MyPrimitiveType::BYTE:
			return L"byte";
		case MyPrimitiveType::TINY:
			return L"tiny";
		case MyPrimitiveType::WCHAR:
			return L"wchar";
		case MyPrimitiveType::WBYTE:
			return L"wbyte";
		case MyPrimitiveType::SHORT:
			return L"short";
		case MyPrimitiveType::MEDIUM:
			return L"medium";
		case MyPrimitiveType::COLOR:
			return L"color";
		case MyPrimitiveType::INT:
			return L"int";
		case MyPrimitiveType::FLOAT:
			return L"float";
		case MyPrimitiveType::ADDRESS:
			return L"address";
		case MyPrimitiveType::LONG:
			return L"long";
		case MyPrimitiveType::DOUBLE:
			return L"double";
		case MyPrimitiveType::EXTREME:
			return L"extreme";
		case MyPrimitiveType::QUADRUPLE:
			return L"quadruple";
		default:
			throw std::runtime_error("Unknown primitive type");
	}
}

const MyTypeDef& MyTypeDef::NONE()
{
	static MyTypeDef none_type(nullptr, {}, 0);
	none_type.PrimitiveType = MyPrimitiveType::NONE;
	return none_type;
}
const MyTypeDef& MyTypeDef::VOID()
{
	static MyTypeDef void_type(nullptr, {}, 0);
	void_type.PrimitiveType = MyPrimitiveType::VOID;
	return void_type;
}
const MyTypeDef& MyTypeDef::TYPE()
{
	static MyTypeDef type_type(nullptr, {}, 0);
	type_type.PrimitiveType = MyPrimitiveType::TYPE;
	return type_type;
}
const MyTypeDef& MyTypeDef::FUNCTION()
{
	static MyTypeDef function_type(nullptr, {}, 0);
	function_type.PrimitiveType = MyPrimitiveType::FUNCTION;
	return function_type;
}
const MyTypeDef& MyTypeDef::MODULE()
{
	static MyTypeDef module_type(nullptr, {}, 0);
	module_type.PrimitiveType = MyPrimitiveType::MODULE;
	return module_type;
}
const MyTypeDef& MyTypeDef::NAMESPACE()
{
	static MyTypeDef namespace_type(nullptr, {}, 0);
	namespace_type.PrimitiveType = MyPrimitiveType::NAMESPACE;
	return namespace_type;
}
const MyTypeDef& MyTypeDef::ENUM()
{
	static MyTypeDef enum_Type(nullptr, {}, 0);
	enum_Type.PrimitiveType = MyPrimitiveType::ENUM;
	return enum_Type;
}

BooleanResult<MyTypeDef> MyTypeDef::CreatePrimitive(const MyObjectStorage* storage, MyPrimitiveType primitive_type, const MyTypeQualifiers& type_qualifiers)
{
	if (primitive_type == MyPrimitiveType::VOID) return MyTypeDef::VOID();
	else if (!MyTypeDef::IsStorable(primitive_type)) throw std::runtime_error("Cannot use specified type");
	MyTypeDef type(nullptr, {}, type_qualifiers);
	type.PrimitiveType = primitive_type;

	if (MyTypeDef::IsImplicitlyUnsigned(primitive_type))
	{
		if (type_qualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::SIGNED)) return MyCompileError::TypeQualificationError(L"Cannot apply signed qualifier to unsigned type", storage->GetCurrentTraceback());
		type.TypeQualifiers.Qualify(MyTypeQualifiers::Qualifiers::UNSIGNED);
	}
	else if (MyTypeDef::IsFloatingPoint(primitive_type) && (type_qualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::SIGNED) || type_qualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::UNSIGNED)))
		return MyCompileError::TypeQualificationError(L"Cannot modify signedness of floating-point type", storage->GetCurrentTraceback());

	return type;
}
BooleanResult<MyTypeDef> MyTypeDef::CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage)
{
	if (node->Master->GetName() != "?TYPENAME") throw std::runtime_error("Invalid grammar tree node for task");
	MyTypeDef alias = MyTypeDef::NONE();
	MyClassDef* class_def = nullptr;
	MyEnumDef* enum_type = nullptr;
	MyPrimitiveType primitive_type = MyPrimitiveType::NONE;
	const MyGrammarParseTree::MyTreeNode* return_type_node = node->Find(MyGrammarParser::GetNode("?RETURN_TYPE"));
	std::wstring class_name;
	const MyGrammarParseTree::MyTreeNode* first_matching = return_type_node->GetLongestSuccessfullBranch().at(1);//Stream(return_type_node->Children).Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched; }).FirstOrDefault(nullptr);
	
	if (first_matching != nullptr && first_matching->Master->GetName() == "?RETURN_IDENTIFIER")
	{
		const std::wstring& identifier = first_matching->FindAll(MyGrammarParser::GetNode("IDENTIFIER"), 0).back()->Tokens.front().Lexeme;
		std::wstring base_name = first_matching->Tokens.front().Lexeme;
		MyGeneralObject&& base = storage->GetObjectByName(base_name);
		const std::vector<MyToken>& tokens = first_matching->Find(MyGrammarParser::GetNode("?_ATTRIBUTE_GET_CHAIN"))->Tokens;
		if (base.IsEmpty()) return CompileError::ObjectNotFoundError::ObjectNotFoundError(base_name, storage->GetCurrentTraceback());
		std::vector<std::wstring> name_stack({*base.GetCalculatedNames().begin()});

		for (size_t i = 0; i < tokens.size(); i += 2)
		{
			const std::wstring& attr_operator = tokens[i].Lexeme;
			if (attr_operator != L"::") return MyCompileError::TypeException(L"Cannot use non-static member [ " + base_name + L" ] as typename", storage->GetCurrentTraceback());
			if (i + 1 >= tokens.size()) break;
			const std::wstring& attr_name = tokens[i + 1].Lexeme;
			const BooleanResult<MyObjectStorage::MyAttributeInfo>& attribute_result = storage->GetStaticAttributeFromObject(base, { attr_name });
			if (!attribute_result) return attribute_result.GetError();
			const MyObjectStorage::MyAttributeInfo& attribute = attribute_result.GetData();
			base = attribute.Base;
			base_name = *attribute.Base.GetCalculatedNames().begin();
			const std::wstring& attr_stack = STRING::join(L"::", name_stack.begin(), name_stack.end());
			name_stack.push_back(attr_name);

			MyAccessQualifiers attr_access = attribute.BaseAccess;
			const MyLayerScope* attr_scope = attribute.BaseLayer;

			if (!storage->CanLayerAccess(storage->GetTopLayerScope(), *attr_scope, attr_access.GetGetterAccess()))
				return MyCompileError::AccessException(L"Cannot access " + MyAccessQualifiers::ToString(attr_access.GetGetterAccess()) + L" attribute [ " + attr_stack + L"::" + STRING::join(L" ", attr_name.begin(), attr_name.end()) + L" ] from this scope", storage->GetCurrentTraceback());
		}

		const BooleanResult<MyObjectStorage::MyAttributeInfo>& attribute_result = storage->GetStaticAttributeFromObject(base, { identifier });
		if (!attribute_result) return attribute_result.GetError();
		const MyObjectStorage::MyAttributeInfo& attribute = attribute_result.GetData();
		if (!attribute.BaseType.IsTypeType()) return MyCompileError::TypeException(L"Cannot use \"" + identifier + L"\", object of type [ " + attribute.BaseType.ToString() + L" ] as a typename", storage->GetCurrentTraceback());

		const std::wstring& attr_stack = STRING::join(L"::", name_stack.begin(), name_stack.end());
		MyAccessQualifiers attr_access = attribute.BaseAccess;
		const MyLayerScope* attr_scope = attribute.BaseLayer;

		if (!storage->CanLayerAccess(storage->GetTopLayerScope(), *attr_scope, attr_access.GetGetterAccess()))
			return MyCompileError::AccessException(L"Cannot access " + MyAccessQualifiers::ToString(attr_access.GetGetterAccess()) + L" attribute [ " + attr_stack + L"::" + identifier + L" ] from this scope", storage->GetCurrentTraceback());
		
		class_name = identifier;
		class_def = attribute.Base.GetClass();
		const MyObjectStorage::MyTypeAliasInfo* type_alias_info = storage->GetTypeAliasByName(class_name);
		if (type_alias_info != nullptr) alias = type_alias_info->TypeDef;
		enum_type = storage->GetEnumByName(class_name);
		primitive_type = (enum_type == nullptr) ? MyTypeDef::Parse(class_name) : enum_type->GetBaseEnumType().PrimitiveType;
		
		if (!alias.IsNone());
		else if (primitive_type == MyPrimitiveType::NONE && class_def == nullptr && enum_type == nullptr) return MyCompileError::ObjectNotFoundError(L"The class or enum specified with literal ID [ " + class_name + L" ] does not exist", storage->GetCurrentTraceback());
		else if (primitive_type != MyPrimitiveType::NONE && primitive_type != MyPrimitiveType::VOID && !MyTypeDef::IsStorable(primitive_type)) throw std::runtime_error("Cannot use specified type");
	}
	else if (first_matching != nullptr)
	{
		class_name = first_matching->Tokens.front().Lexeme;
		class_def = storage->GetClassByName(class_name);
		const MyObjectStorage::MyTypeAliasInfo* type_alias_info = storage->GetTypeAliasByName(class_name);
		if (type_alias_info != nullptr) alias = type_alias_info->TypeDef;
		enum_type = storage->GetEnumByName(class_name);
		primitive_type = (enum_type == nullptr) ? MyTypeDef::Parse(class_name) : enum_type->GetBaseEnumType().PrimitiveType;
		
		if (!alias.IsNone());
		else if (primitive_type == MyPrimitiveType::NONE && class_def == nullptr && enum_type == nullptr) return MyCompileError::ObjectNotFoundError(L"The class or enum specified with literal ID [ " + class_name + L" ] does not exist", storage->GetCurrentTraceback());
		else if (primitive_type != MyPrimitiveType::NONE && primitive_type != MyPrimitiveType::VOID && !MyTypeDef::IsStorable(primitive_type)) throw std::runtime_error("Cannot use specified type");
	}
	else return MyCompileError::SyntaxError(L"Missing typename in variable declaration", storage->GetCurrentTraceback());

	const BooleanResult<MyTypeQualifiers>& type_qualifiers_result = MyTypeQualifiers::CreateFromNode(node->Find(MyGrammarParser::GetNode("?TYPE_QUALIFIERS")), (alias.IsNone()) ? meta : meta.SetVariable("alias", class_name), storage);
	if (!type_qualifiers_result) return type_qualifiers_result.GetError();
	const MyTypeQualifiers& type_quals = type_qualifiers_result.GetData();

	std::vector<std::vector<MyTypeDef>> container_types;
	const MyGrammarParseTree::MyTreeNode* container_types_node = node->Find(MyGrammarParser::GetNode("?_CONTAINER_TYPES"));

	if (container_types_node != nullptr && container_types_node->FullyMatched)
	{
		if (!alias.IsNone()) return MyCompileError::SyntaxError(L"Cannot apply qualifiers to type alias", storage->GetCurrentTraceback());
		else if (class_def == nullptr) // Or class is not a container
		{
			return MyCompileError::CompilerError(L"The class specified with literal ID [ " + class_name + L" ] is not a container", storage->GetCurrentTraceback());
		}

		for (const MyGrammarParseTree::MyTreeNode* group : container_types_node->FindAll(MyGrammarParser::GetNode("?__CONTAINER_TYPES")))
		{
			if (!group->FullyMatched) continue;
			std::vector<MyTypeDef> type_group;
			
			for (const MyGrammarParseTree::MyTreeNode* type : group->FindAll(MyGrammarParser::GetNode("?TYPENAME")))
			{
				if (!type->FullyMatched) continue;
				const BooleanResult<MyTypeDef>& subgroup_result = MyTypeDef::CreateFromNode(type, meta, storage);
				if (!subgroup_result) return subgroup_result;
				type_group.push_back(subgroup_result.GetData());
			}

			container_types.push_back(type_group);
		}
	}
	
	if (!alias.IsNone()) return alias;
	MyTypeDef new_type = (enum_type == nullptr) ? MyTypeDef(class_def, container_types, type_quals) : MyTypeDef::CreateFromEnumDef(enum_type);
	
	if (MyTypeDef::IsImplicitlyUnsigned(primitive_type))
	{
		if (type_quals.HasQualifier(MyTypeQualifiers::Qualifiers::SIGNED)) return MyCompileError::TypeQualificationError(L"Cannot apply signed qualifier to unsigned type", storage->GetCurrentTraceback());
		new_type.TypeQualifiers.Qualify(MyTypeQualifiers::Qualifiers::UNSIGNED);
	}
	else if (MyTypeDef::IsFloatingPoint(primitive_type) && (type_quals.HasQualifier(MyTypeQualifiers::Qualifiers::SIGNED) || type_quals.HasQualifier(MyTypeQualifiers::Qualifiers::UNSIGNED)))
		return MyCompileError::TypeQualificationError(L"Cannot modify signedness of floating-point type", storage->GetCurrentTraceback());

	new_type.IsGeneric = false;
	new_type.PrimitiveType = primitive_type;
	new_type.ArrayLength = (node->Find(MyGrammarParser::GetNode("?ARRAYNESS"))->FullyMatched) ? numeric_limit_max<uint64_t>() : 0;
	const MyGrammarParseTree::MyTreeNode* pointer_node = node->Find(MyGrammarParser::GetNode("?POINTERNESS"));

	if (pointer_node->FullyMatched && pointer_node->Match > 0)
	{
		const MyToken& token = pointer_node->Tokens.front();

		if (token.Token == "OPERATOR" && token.Lexeme == L"&") new_type = new_type.CreateReference();
		else
		{
			for (size_t i = 0; i < pointer_node->Tokens.size(); ++i)
			{
				new_type = new_type.CreatePointer();
			}
		}
	}

	return new_type;
}
BooleanResult<MyTypeDef> MyTypeDef::CreateFromString(const std::wstring& string, const MyMetaData& meta, MyObjectStorage* storage)
{
	std::wistringstream stream(string);
	const std::vector<std::pair<std::wstring, std::string>>& lexeme_tokens = Tokenizer::Tokenize(stream);
	const MyGrammarParser::MyGrammarResult& grammar_result = MyGrammarParser::Match(lexeme_tokens);
	
	if (!grammar_result.Success)
	{
		const std::wstring& trailing = lexeme_tokens.at(grammar_result.Matched).first;
		const std::wstring& last = lexeme_tokens.at(grammar_result.Matched - 1).first;
		size_t newlines = 0;
		size_t begin_newline_index = 0;
		size_t end_newline_index = 0;

		for (size_t i = 0; i < grammar_result.Matched; ++i)
		{
			if (lexeme_tokens.at(i).second != "NEWLINE") continue;
			++newlines;
			begin_newline_index = i;
		}

		for (size_t i = begin_newline_index; i < lexeme_tokens.size(); ++i)
		{
			if (lexeme_tokens.at(i).second != "NEWLINE") continue;
			end_newline_index = i;
			break;
		}

		const std::wstring& program_line = MyGrammarParser::ReconstructString(std::vector<std::pair<std::wstring, std::string>>(lexeme_tokens.begin() + begin_newline_index, lexeme_tokens.begin() + end_newline_index));
		return MyCompileError::SyntaxError(L"Trailing data [ " + trailing + L" ] after token [ " + last + L" ]", storage->GetCurrentTraceback());
	}

	return MyTypeDef::CreateFromNode(grammar_result.TokenTree.Root->Find(MyGrammarParser::GetNode("?TYPENAME")), meta, storage);
}
BooleanResult<MyTypeDef> MyTypeDef::CreateFromLiteralConverter(const std::wstring& literal_converter, MyPrimitiveType default_type, MyObjectStorage* storage)
{
	MyTypeQualifiers qualifiers;
	MyPrimitiveType type = MyPrimitiveType::NONE;
	wchar_t typeset = 0;
	bool wide = false;

	for (wchar_t chr : literal_converter)
	{
		switch (chr)
		{
			case L'U':
				qualifiers.Qualify(MyTypeQualifiers::Qualifiers::UNSIGNED);
				break;
			case L'P':
				qualifiers.Qualify(MyTypeQualifiers::Qualifiers::POSITIVE);
				break;
			case L'N':
				qualifiers.Qualify(MyTypeQualifiers::Qualifiers::NEGATIVE);
				break;
			case L'w':
				if (wide) return MyCompileError::CompilerError(L"A 'wide' converter was alreay specified", storage->GetCurrentTraceback());
				wide = true;
				break;
			case L'E':
			case L'L':
			case L's':
			case L'x':
			case L't':
			case L'b':
			case L'd':
			case L'f':
			case L'q':
			case L'c':
			case L'm':
				if (typeset != 0) return MyCompileError::CompilerError(L"A type converter was alreay specified", storage->GetCurrentTraceback());
				typeset = chr;
				break;
			default:
				return MyCompileError::CompilerError(L"Unknown digit or type specifier [ " + std::wstring(1, chr) + L" ]", storage->GetCurrentTraceback());
		}
	}

	switch (typeset)
	{
		case L'E':
			if (wide) return MyCompileError::CompilerError(L"Cannot apply wide type modifier to [ EXTREME ] type", storage->GetCurrentTraceback());
			type = MyPrimitiveType::EXTREME;
			break;
		case L'L':
			if (wide) return MyCompileError::CompilerError(L"Cannot apply wide type modifier to [ LONG ] type", storage->GetCurrentTraceback());
			type = MyPrimitiveType::LONG;
			break;
		case L's':
			if (wide) return MyCompileError::CompilerError(L"Cannot apply wide type modifier to [ SHORT ] type", storage->GetCurrentTraceback());
			type = MyPrimitiveType::SHORT;
			break;
		case L't':
			if (wide) return MyCompileError::CompilerError(L"Cannot apply wide type modifier to [ TINY ] type", storage->GetCurrentTraceback());
			type = MyPrimitiveType::TINY;
			break;
		case L'b':
			if (wide) return MyCompileError::CompilerError(L"Cannot apply wide type modifier to [ BOOL ] type", storage->GetCurrentTraceback());
			type = MyPrimitiveType::BOOL;
			break;
		case L'd':
			if (wide) return MyCompileError::CompilerError(L"Cannot apply wide type modifier to [ DOUBLE ] type", storage->GetCurrentTraceback());
			type = MyPrimitiveType::DOUBLE;
			break;
		case L'f':
			if (wide) return MyCompileError::CompilerError(L"Cannot apply wide type modifier to [ FLOAT ] type", storage->GetCurrentTraceback());
			type = MyPrimitiveType::FLOAT;
			break;
		case L'q':
			if (wide) return MyCompileError::CompilerError(L"Cannot apply wide type modifier to [ QUADRUPLE ] type", storage->GetCurrentTraceback());
			type = MyPrimitiveType::QUADRUPLE;
			break;
		case L'c':
			type = (wide) ? MyPrimitiveType::WCHAR : MyPrimitiveType::CHAR;
			break;
		case L'x':
			type = (wide) ? MyPrimitiveType::WBYTE : MyPrimitiveType::BYTE;
			break;
		case L'm':
			type = MyPrimitiveType::MEDIUM;
			break;
		default:
			if (wide) return MyCompileError::CompilerError(L"Cannot apply wide type modifier to [ " + MyTypeDef::ToString(default_type) + L" ] type", storage->GetCurrentTraceback());
			type = default_type;
	}

	return MyTypeDef::CreatePrimitive(storage, type, qualifiers);
}

MyTypeDef::MyTypeDef(MyTypeable* typeable, const std::vector<std::vector<MyTypeDef>>& container_types, const MyTypeQualifiers& type_qualifiers) : EnumClassDef(typeable), TypeQualifiers(type_qualifiers), ContainerTypes(container_types) {}

bool MyTypeDef::operator== (const MyTypeDef& other) const
{
	return this->EnumClassDef == other.EnumClassDef && this->TypeQualifiers == other.TypeQualifiers && this->PrimitiveType == other.PrimitiveType && this->PointerBases == other.PointerBases && this->IsPointerReference == other.IsPointerReference;
}

bool MyTypeDef::IsNone() const
{
	return this->PrimitiveType == MyPrimitiveType::NONE && this->EnumClassDef == nullptr;
}
bool MyTypeDef::IsPointer() const
{
	return !this->PointerBases.empty() && !this->IsPointerReference;
}
bool MyTypeDef::IsReference() const
{
	return !this->PointerBases.empty() && this->IsPointerReference;
}
bool MyTypeDef::IsPointerLike() const
{
	return this->IsPointer() || this->IsReference();
}
bool MyTypeDef::IsPrimitive() const
{
	switch (this->PrimitiveType)
	{
		case MyPrimitiveType::NONE:
		case MyPrimitiveType::VOID:
		case MyPrimitiveType::TYPE:
		case MyPrimitiveType::FUNCTION:
		case MyPrimitiveType::MODULE:
		case MyPrimitiveType::NAMESPACE:
		case MyPrimitiveType::ENUM:
			return false;
		default:
			return this->GetClassDef() == nullptr && !this->IsPointerLike();
	}
}
bool MyTypeDef::IsPrimitivePointer() const
{
	switch (this->PrimitiveType)
	{
		case MyPrimitiveType::NONE:
		case MyPrimitiveType::VOID:
		case MyPrimitiveType::TYPE:
		case MyPrimitiveType::FUNCTION:
		case MyPrimitiveType::MODULE:
		case MyPrimitiveType::NAMESPACE:
		case MyPrimitiveType::ENUM:
			return false;
		default:
			return this->GetClassDef() == nullptr && this->IsPointerLike();
	}
}
bool MyTypeDef::IsVoidType() const
{
	return this->PrimitiveType == MyPrimitiveType::VOID && this->EnumClassDef == nullptr;
}
bool MyTypeDef::IsFunctionType() const
{
	return this->PrimitiveType == MyPrimitiveType::FUNCTION && this->EnumClassDef == nullptr;
}
bool MyTypeDef::IsModuleType() const
{
	return this->PrimitiveType == MyPrimitiveType::MODULE && this->EnumClassDef == nullptr;
}
bool MyTypeDef::IsNamespaceType() const
{
	return this->PrimitiveType == MyPrimitiveType::NAMESPACE && this->EnumClassDef == nullptr;
}
bool MyTypeDef::IsEnumType() const
{
	return this->PrimitiveType == MyPrimitiveType::ENUM && this->EnumClassDef == nullptr;
}
bool MyTypeDef::IsTypeType() const
{
	return this->PrimitiveType == MyPrimitiveType::TYPE && this->EnumClassDef == nullptr;
}

bool MyTypeDef::IsSameType(const MyTypeDef& other) const
{
	return this->PrimitiveType == other.PrimitiveType && this->EnumClassDef == other.EnumClassDef && this->IsPointerReference == other.IsPointerReference && this->PointerBases == other.PointerBases;
}
bool MyTypeDef::IsSigned() const
{
	return this->TypeQualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::SIGNED) || !MyTypeDef::IsImplicitlyUnsigned(this->PrimitiveType);
}
bool MyTypeDef::IsUnsigned() const
{
	return this->TypeQualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::UNSIGNED) || MyTypeDef::IsImplicitlyUnsigned(this->PrimitiveType);
}
bool MyTypeDef::IsTemplateType() const
{
	return this->IsGeneric;
}
bool MyTypeDef::IsArray() const
{
	return this->ArrayLength > 0;
}
bool MyTypeDef::IsUnboundedArray() const
{
	return this->ArrayLength == numeric_limit_max<uint64_t>();
}

bool MyTypeDef::IsImplicitlyConvertibleTo(const MyTypeDef& other, const MyMetaData& meta, MyObjectStorage* storage) const
{
	MyClassDef* this_class_def = this->GetClassDef();
	MyClassDef* other_class_def = other.GetClassDef();
	MyEnumDef* this_enum_def = this->GetEnumDef();
	MyEnumDef* other_enum_def = other.GetEnumDef();
	if (this->IsArray()) return (this->ArrayLength == other.ArrayLength || this->IsUnboundedArray() || other.IsPointer()) && this->GetArrayBase().IsImplicitlyConvertibleTo(other.GetArrayBase(), meta, storage);
	else if (this->IsReference()) return this->PointerBases.back().IsImplicitlyConvertibleTo(other, meta, storage);
	else if (other.IsReference()) return this->IsImplicitlyConvertibleTo(other.PointerBases.back(), meta, storage);
	else if (this->IsPointer()) return other.IsPointer() && this->PointerBases.size() == other.PointerBases.size() && (this->PrimitiveType == MyPrimitiveType::VOID || other.PrimitiveType == MyPrimitiveType::VOID || this->PointerBases.back().IsSameType(other.PointerBases.back()));
	else if (other.IsPointer()) return false;
	else if (this_enum_def != nullptr || other_enum_def != nullptr) return this_enum_def == other_enum_def;
	else if (this->IsPrimitive() && other.IsPrimitive()) return this->GetSize() <= other.GetSize();
	else if (this->IsPrimitive() && other_class_def != nullptr) return other_class_def->GetDefaultCastFromTypes(storage).contains(*this);
	else if (other.IsPrimitive() && this_class_def != nullptr) return this_class_def->GetDefaultCastToTypes(true, meta, storage).contains(other);
	else if (this_class_def == nullptr || other_class_def == nullptr) return this->PrimitiveType == other.PrimitiveType;
	else return this->PrimitiveType == other.PrimitiveType && (this_class_def->GetDefaultCastToTypes(true, meta, storage).contains(other) || other_class_def->GetDefaultCastFromTypes(storage).contains(*this));
}
bool MyTypeDef::IsExplicitlyConvertibleTo(const MyTypeDef& other, const MyMetaData& meta, MyObjectStorage* storage) const
{
	MyClassDef* this_class_def = this->GetClassDef();
	MyClassDef* other_class_def = other.GetClassDef();
	MyEnumDef* this_enum_def = this->GetEnumDef();
	MyEnumDef* other_enum_def = other.GetEnumDef();
	if (this->IsArray()) return (this->ArrayLength == other.ArrayLength || this->IsUnboundedArray() || other.IsPointer()) && this->GetArrayBase().IsExplicitlyConvertibleTo(other.GetArrayBase(), meta, storage);
	else if (this->IsReference()) return this->PointerBases.back().IsExplicitlyConvertibleTo(other, meta, storage);
	else if (other.IsReference()) return this->IsExplicitlyConvertibleTo(other.PointerBases.back(), meta, storage);
	else if (this->IsPointer()) return other.IsPointer() && this->PointerBases.size() == other.PointerBases.size() && (this->PrimitiveType == MyPrimitiveType::VOID || other.PrimitiveType == MyPrimitiveType::VOID || this->PointerBases.back().IsSameType(other.PointerBases.back()));
	else if (this_enum_def != nullptr && other_enum_def != nullptr) return this_enum_def->GetBaseEnumType().IsExplicitlyConvertibleTo(other_enum_def->GetBaseEnumType(), meta, storage);
	else if (this_enum_def != nullptr) return this_enum_def->GetBaseEnumType().IsExplicitlyConvertibleTo(other, meta, storage);
	else if (other_enum_def != nullptr) return other_enum_def->GetBaseEnumType().IsExplicitlyConvertibleTo(*this, meta, storage);
	else if (this->IsPrimitive() && other.IsPrimitive()) return true;
	else if (this->IsPrimitive() && other_class_def != nullptr) return other_class_def->GetDefaultCastFromTypes(storage).contains(*this);
	else if (other.IsPrimitive() && this_class_def != nullptr) return this_class_def->GetDefaultCastToTypes(false, meta, storage).contains(other);
	else if (this_class_def == nullptr || other_class_def == nullptr) return this->PrimitiveType == other.PrimitiveType;
	else return this->PrimitiveType == other.PrimitiveType && (this_class_def->GetDefaultCastToTypes(false, meta, storage).contains(other) || other_class_def->GetDefaultCastFromTypes(storage).contains(*this));
}

MyTypeDef::MyPrimitiveType MyTypeDef::GetPrimitiveType() const
{
	return this->PrimitiveType;
}
IntegerSignedness MyTypeDef::GetIntegerSignedness() const
{
	if (this->TypeQualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::POSITIVE)) return IntegerSignedness::POSITIVE;
	else if (this->TypeQualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::NEGATIVE)) return IntegerSignedness::NEGATIVE;
	else if (this->IsSigned()) return IntegerSignedness::SIGNED;
	else if (this->IsUnsigned()) return IntegerSignedness::UNSIGNED;
	else throw std::runtime_error("Invalid type for signedness");
}

celestial_size_t MyTypeDef::GetBaseSize() const
{
	if (this->IsVoidType()) return 0;
	else if (this->IsPointerLike()) return sizeof(CelestialIdentifier) << 3;
	else if (!this->IsPrimitive()) return 0;

	switch (this->PrimitiveType)
	{
		case MyPrimitiveType::BOOL:
		case MyPrimitiveType::BIT:
			return 1;
		case MyPrimitiveType::CHAR:
		case MyPrimitiveType::BYTE:
		case MyPrimitiveType::TINY:
			return 8;
		case MyPrimitiveType::WCHAR:
		case MyPrimitiveType::WBYTE:
		case MyPrimitiveType::SHORT:
			return 16;
		case MyPrimitiveType::MEDIUM:
		case MyPrimitiveType::COLOR:
			return 24;
		case MyPrimitiveType::INT:
		case MyPrimitiveType::FLOAT:
			return 32;
		case MyPrimitiveType::ADDRESS:
		case MyPrimitiveType::LONG:
		case MyPrimitiveType::DOUBLE:
			return 64;
		case MyPrimitiveType::EXTREME:
		case MyPrimitiveType::QUADRUPLE:
			return 128;
		default:
			throw std::runtime_error("Unknown primitive type");
	}
}
celestial_size_t MyTypeDef::GetSize() const
{
	celestial_size_t size = this->GetBaseSize();
	return (this->IsArray()) ? size * this->ArrayLength : size;
}

MyTypeable* MyTypeDef::GetTypeable() const
{
	return this->EnumClassDef;
}
MyClassDef* MyTypeDef::GetClassDef() const
{
	return dynamic_cast<MyClassDef*>(this->EnumClassDef);
}
MyEnumDef* MyTypeDef::GetEnumDef() const
{
	return dynamic_cast<MyEnumDef*>(this->EnumClassDef);
}

size_t MyTypeDef::GetPointerLevel() const
{
	return this->IsPointerLike() ? this->PointerBases.size() : 0;
}

const MyTypeQualifiers& MyTypeDef::GetTypeQualifiers() const
{
	return this->TypeQualifiers;
}

MyTypeDef MyTypeDef::CreatePointer(const MyTypeQualifiers& type_qualifiers) const
{
	MyTypeQualifiers pointer_qualifiers = 0;
	if (this->TypeQualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::CONST) || type_qualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::CONST)) pointer_qualifiers.Qualify(MyTypeQualifiers::Qualifiers::CONST);
	if (this->TypeQualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::CONSTEXPR) || type_qualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::CONSTEXPR)) pointer_qualifiers.Qualify(MyTypeQualifiers::Qualifiers::CONSTEXPR);
	if (this->TypeQualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::ATOMIC) || type_qualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::ATOMIC)) pointer_qualifiers.Qualify(MyTypeQualifiers::Qualifiers::ATOMIC);;
	MyTypeDef type(this->EnumClassDef, this->ContainerTypes, this->TypeQualifiers);
	type.IsPointerReference = false;
	type.PointerBases.insert(type.PointerBases.end(), this->PointerBases.begin(), this->PointerBases.end());
	type.PointerBases.push_back(*this);
	type.PrimitiveType = this->PrimitiveType;
	return type;
}
MyTypeDef MyTypeDef::CreateReference(const MyTypeQualifiers& type_qualifiers) const
{
	MyTypeQualifiers pointer_qualifiers = 0;
	if (this->TypeQualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::CONST) || type_qualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::CONST)) pointer_qualifiers.Qualify(MyTypeQualifiers::Qualifiers::CONST);
	if (this->TypeQualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::CONSTEXPR) || type_qualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::CONSTEXPR)) pointer_qualifiers.Qualify(MyTypeQualifiers::Qualifiers::CONSTEXPR);
	if (this->TypeQualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::ATOMIC) || type_qualifiers.HasQualifier(MyTypeQualifiers::Qualifiers::ATOMIC)) pointer_qualifiers.Qualify(MyTypeQualifiers::Qualifiers::ATOMIC);;
	MyTypeDef type(this->EnumClassDef, this->ContainerTypes, this->TypeQualifiers);
	type.IsPointerReference = true;
	type.PointerBases.push_back(*this);
	type.PrimitiveType = this->PrimitiveType;
	return type;
}
MyTypeDef MyTypeDef::CreateGeneric() const
{
	MyTypeDef type(*this);
	type.IsGeneric = true;
	return type;
}
MyTypeDef MyTypeDef::CreateArray(uint64_t length) const
{
	MyTypeDef type(*this);
	type.ArrayLength = length;
	return type;
}

MyTypeDef MyTypeDef::GetArrayBase() const
{
	MyTypeDef clone(*this);
	clone.ArrayLength = 0;
	return clone;
}

std::wstring MyTypeDef::ToString() const
{
	std::wstringstream wos;
	MyClassDef* class_def;
	MyEnumDef* enum_def;

	if (this->EnumClassDef == nullptr)
	{
		for (MyTypeQualifiers::Qualifiers qualifier : this->TypeQualifiers)
		{
			if (qualifier == MyTypeQualifiers::Qualifiers::UNSIGNED && MyTypeDef::IsImplicitlyUnsigned(this->PrimitiveType)) continue;
			wos << STRING::toLower(MyTypeQualifiers::ToString(qualifier)) << ' ';
		}
	}

	if (this->IsVoidType()) wos << L"void";
	else if ((enum_def = this->GetEnumDef()) != nullptr) wos << enum_def->GetName();
	else if ((class_def = this->GetClassDef()) != nullptr) wos << *(class_def->GetClassNames().begin());
	else if (this->IsPrimitive() || this->IsPrimitivePointer()) wos << MyTypeDef::ToString(this->PrimitiveType);
	else if (this->EnumClassDef == nullptr) wos << L"<NULL>";
	if (this->IsPointerReference) wos << L"&";
	else wos << std::wstring(this->PointerBases.size(), L'*');
	if (this->IsArray()) wos << L"[]";
	return wos.str();
}

/* Hash */
size_t std::hash<MyTypeDef>::operator() (const MyTypeDef& type) const
{
	const MyClassDef* cls = type.GetClassDef();
	size_t hash1 = (cls == nullptr) ? 0 : std::hash<std::wstring>()(*cls->GetClassNames().begin());
	size_t hash2 = static_cast<size_t>(type.GetPrimitiveType()) | (static_cast<size_t>(type.GetTypeQualifiers().Pack()) << 8);
	return hash1 ^ hash2;
}