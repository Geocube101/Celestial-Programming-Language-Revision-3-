#include "../../../Headers/Compiletime/Util/GenericConstraint.h"

#include "../../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../../Headers/Utility/Stream.h"
#include "../../../Headers/Compiletime/Result.h"

BooleanResult<MyGenericConstraint> MyGenericConstraint::CreateFromNode(const MyGrammarParseTree::MyTreeNode* node, const MyMetaData& meta, MyObjectStorage* storage)
{
	if (node->Master->GetName() != "?CONSTRAINT") throw std::runtime_error("Invalid grammar tree node for task");
	const MyGrammarParseTree::MyTreeNode* typenames_node = node->Find(MyGrammarParser::GetNode("?CONSTRAINT_TYPENAMES"), 0);
	if (!typenames_node->FullyMatched) return MyCompileError::SyntaxError(L"Missing typenames in constraint definition", storage->GetCurrentTraceback());
	const std::set<std::wstring>& typenames = Stream(typenames_node->FindAll(MyGrammarParser::GetNode("IDENTIFIER")))
		.Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched && child->Matched; })
		.Transform([](const MyGrammarParseTree::MyTreeNode* child) { return child->Tokens[0].Lexeme; })
		.Collect<std::set<std::wstring>>();
	const MyGrammarParseTree::MyTreeNode* expression_node = node->Find(MyGrammarParser::GetNode("?EXPRESSION"));
	if (!typenames_node->FullyMatched) return MyCompileError::SyntaxError(L"Missing expression in constraint definition", storage->GetCurrentTraceback());
	return { {typenames, expression_node } };
}

MyGenericConstraint::MyGenericConstraint() : CompileExpression(nullptr) {}
MyGenericConstraint::MyGenericConstraint(const std::set<std::wstring>& typenames, const MyGrammarParseTree::MyTreeNode* expression) : ConstraintTypenames(typenames), CompileExpression(expression) {}

bool MyGenericConstraint::Evaluate(MyObjectStorage* storage) const
{
	std::cerr << "Implement constraint evaluation logic\n";
	return false;
}

const std::set<std::wstring>& MyGenericConstraint::GetTypenames() const
{
	return this->ConstraintTypenames;
}

const MyGrammarParseTree::MyTreeNode* MyGenericConstraint::GetExpression() const
{
	return this->CompileExpression;
}