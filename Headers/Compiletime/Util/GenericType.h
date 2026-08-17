#pragma once

#include <functional>
#include <string>
#include <vector>

#include "../TypeDef.h"
#include "../Result.h"
#include "../Objects/GeneralObject.h"

class MyGenericType
{
private:
	MyTypeDef GenericType;
	std::wstring GenericName;
	MyGeneralObject DefaultValue;
public:
	static BooleanResult<std::vector<MyGenericType>> CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage, const std::function<BooleanResult<MyGeneralObject>(const MyGrammarParseTree::MyTreeNode*)>& default_constructor_cb);

	MyGenericType(const MyTypeDef& generic_type, const std::wstring& generic_name, const MyGeneralObject& default_value);

	const MyTypeDef& GetGenericType() const;

	const std::wstring& GetGenericName() const;

	const MyGeneralObject& GetDefaultValue() const;
};