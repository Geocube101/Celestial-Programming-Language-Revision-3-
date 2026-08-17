#pragma once

#include <set>
#include <string>

#include "../Grammar.h"
#include "../Objects/GeneralObject.h"

class MyGenericConstraint
{
private:
	std::set<std::wstring> ConstraintTypenames;
	const MyGrammarParseTree::MyTreeNode* CompileExpression;
public:
	static BooleanResult<MyGenericConstraint> CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage);

	MyGenericConstraint();
	MyGenericConstraint(const std::set<std::wstring>& typenames, const MyGrammarParseTree::MyTreeNode* expression);

	bool Evaluate(MyObjectStorage* storage) const;

	const std::set<std::wstring>& GetTypenames() const;

	const MyGrammarParseTree::MyTreeNode* GetExpression() const;
};