#include "../../../Headers/Compiletime/Util/GenericType.h"

#include "../../../Headers/Utility/Stream.h"
#include "../../../Headers/Compiletime/Storage/StoredObject.h"
#include "../../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../../Headers/Compiletime/Compiler.h"

BooleanResult<std::vector<MyGenericType>> MyGenericType::CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage, const std::function<BooleanResult<MyGeneralObject>(const MyGrammarParseTree::MyTreeNode*)>& default_constructor_cb)
{
	if (node->Master->GetName() != "?CLASS_TEMPLATE") throw std::runtime_error("Invalid grammar tree node for task");
	if (!node->FullyMatched) return { {} };
	std::vector<MyGenericType> generics;

	for (const MyGrammarParseTree::MyTreeNode* child : node->FindAll(MyGrammarParser::GetNode("?_CLASS_TEMPLATE")))
	{
		const MyGrammarParseTree::MyTreeNode* sub_template = child->Find(MyGrammarParser::GetNode("?_CLASS_TEMPLATE_DEFAULT"), 0);
		MyGeneralObject template_default;

		if (sub_template != nullptr && sub_template->FullyMatched)
		{
			BooleanResult<MyGeneralObject> default_value = default_constructor_cb(sub_template->Find(MyGrammarParser::GetNode("?DEFAULT_VALUE"), 0));
			if (!default_value) return default_value.GetError();
			template_default = default_value.GetData();

			if (template_default.IsVariable())
			{
				MyStoredObject* variable = template_default.GetVariable();
				if (!variable->IsCompiletimeConstant()) return MyCompileError::ArgumentError(L"Template argument [ " + *variable->GetNames().begin() + L" ] is not a class-type or compile-time constant", storage->GetCurrentTraceback());
			}
			else if (!template_default.IsPrimitiveConstant() && !template_default.IsClass() && !template_default.IsType()) return MyCompileError::ArgumentError(L"Template argument [ " + *template_default.GetCalculatedNames().begin() + L" ] is not a class-type or compile-time constant", storage->GetCurrentTraceback());
		}


		sub_template = child->Find(MyGrammarParser::GetNode("?__CLASS_TEMPLATE"), 0);
		const MyGrammarParseTree::MyTreeNode* child_node;

		if (!child->FullyMatched || !sub_template->FullyMatched) continue;
		else if ((child_node = sub_template->Children[1])->FullyMatched)
		{
			const std::wstring& name = child_node->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0)->Tokens[0].Lexeme;
			generics.emplace_back(MyTypeDef::TYPE().CreateGeneric(), name, template_default);
		}
		else if ((child_node = sub_template->Children[0])->FullyMatched)
		{
			const BooleanResult<MyTypeDef>& type_result = MyTypeDef::CreateFromNode(child_node->Find(MyGrammarParser::GetNode("?TYPENAME"), 0), meta, storage);
			if (!type_result) return type_result.GetError();
			const std::wstring& name = child_node->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0)->Tokens[0].Lexeme;
			generics.emplace_back(type_result.GetData().CreateGeneric(), name, template_default);
		}
	}

	return generics;
}

MyGenericType::MyGenericType(const MyTypeDef& generic_type, const std::wstring& generic_name, const MyGeneralObject& default_value) : GenericType(generic_type), GenericName(generic_name), DefaultValue(default_value) {}

const MyTypeDef& MyGenericType::GetGenericType() const
{
	return this->GenericType;
}

const std::wstring& MyGenericType::GetGenericName() const
{
	return this->GenericName;
}

const MyGeneralObject& MyGenericType::GetDefaultValue() const
{
	return this->DefaultValue;
}