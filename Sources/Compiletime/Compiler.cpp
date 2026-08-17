#include "../../Headers/Compiletime/Compiler.h"

#include <bit>
#include <cwctype>
#include <set>

#include "../../Headers/Compiletime/Grammar.h"
#include "../../Headers/Compiletime/Lexer/Lexer.h"
#include "../../Headers/Compiletime/Objects/GeneralObject.h"
#include "../../Headers/Compiletime/Objects/ConstantObject.h"
#include "../../Headers/Compiletime/Objects/EnumDef.h"
#include "../../Headers/Compiletime/Util/GenericConstraint.h"
#include "../../Headers/Utility/Stream.h"
#include "../../Headers/Linktime/BytecodeEncoder.h"
#include "../../Headers/Compiletime/Result.h"

std::set<std::wstring> MyCompiler::ParseIdentifierNode(const MyGrammarParseTree::MyTreeNode* _node, bool* is_multi, bool* is_reference)
{
	const MyGrammarParseTree::MyTreeNode* node = (_node == nullptr || _node->Master->GetName() == "?_IDENTIFIER") ? _node : _node->Find(MyGrammarParser::GetNode("?_IDENTIFIER"));
	if (node == nullptr) throw std::runtime_error("Node was null");
	const MyGrammarParseTree::MyTreeNode* child;
	std::set<std::wstring> names;

	if ((child = node->Find(MyGrammarParser::GetNode("?_ALIAS_IDENTIFIER"))) != nullptr && child->FullyMatched)
	{
		for (const MyGrammarParseTree::MyTreeNode* identifier : child->FindAll(MyGrammarParser::GetNode("IDENTIFIER"))) names.insert(identifier->Tokens.front().Lexeme);
		if (is_multi != nullptr) *is_multi = true;
		if (is_reference != nullptr) *is_reference = true;
	}
	else if ((child = node->Find(MyGrammarParser::GetNode("?_COPY_IDENTIFIER"))) != nullptr && child->FullyMatched)
	{
		for (const MyGrammarParseTree::MyTreeNode* identifier : child->FindAll(MyGrammarParser::GetNode("IDENTIFIER"))) names.insert(identifier->Tokens.front().Lexeme);
		if (is_multi != nullptr) *is_multi = true;
		if (is_reference != nullptr) *is_reference = false;
	}
	else
	{
		names.insert(node->Find(MyGrammarParser::GetNode("IDENTIFIER"))->Tokens.front().Lexeme);
		if (is_multi != nullptr) *is_multi = false;
		if (is_reference != nullptr) *is_reference = false;
	}

	return names;
}

bool MyCompiler::EvaluateGenericConstraint(const MyGenericConstraint& constraint, const MyLayerScope* layer, const MyGeneralObject& src, const std::map<std::wstring, MyGeneralObject>& template_arguments_map)
{
	return true;
}

BooleanResult<MyCallableArguments> MyCompiler::CreateCallableArgumentsFromNode(celestial_instruction_stack& instructions, const MyGrammarParseTree::MyTreeNode* node, size_t line_number, const std::wstring& program_line, const MyMetaData& meta, ConditionFlags cond)
{
	const std::string& node_name = node->Master->GetName();
	if (node_name == "?ARGUMENT_LIST") return this->CreateCallableArgumentsFromNode(instructions, node->Find(MyGrammarParser::GetNode("?_ARGUMENT_LIST")), line_number, program_line, meta, cond);
	else if (node_name != "?_ARGUMENT_LIST") throw std::runtime_error("Invalid grammar tree node for task");
	std::vector<MyGeneralObject> positional_arguments;
	std::map<std::wstring, MyGeneralObject> keyword_arguments;
	if (!node->FullyMatched) return { { {}, {} } };

	for (const MyGrammarParseTree::MyTreeNode* argument_node : node->FindAll(MyGrammarParser::GetNode("?ARGUMENT"), 0))
	{
		if (!argument_node->FullyMatched) continue;
		const MyGrammarParseTree::MyTreeNode* matched = Stream(argument_node->Children).Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched; }).FirstOrDefault(nullptr);
		if (matched == nullptr) throw std::runtime_error("You shouldn't be here");
		else if (matched->Master->GetName() == "?POSITIONAL_ARGUMENT")
		{
			const BooleanResult<MyGeneralObject>& argument_result = this->Compile(instructions, matched->Children[0], line_number, program_line, meta, nullptr, cond);
			if (!argument_result) return argument_result.GetError();
			positional_arguments.push_back(argument_result.GetData());
		}
		else if (matched->Master->GetName() == "?KEYWORD_ARGUMENT")
		{
			const std::wstring& argument_name = matched->Children[0]->Tokens[0].Lexeme;
			const BooleanResult<MyGeneralObject>& argument_result = this->Compile(instructions, matched->Children[2], line_number, program_line, meta, nullptr, cond);
			if (!argument_result) return argument_result.GetError();
			keyword_arguments[argument_name] = argument_result.GetData();
		}
		else throw std::runtime_error("You shouldn't be here");
	}

	return { { positional_arguments, keyword_arguments } };
}

MyCompiler::MyCompiler(const std::filesystem::path& filepath) : Filepath(filepath), ObjectStorage(new MyObjectStorage()), ModuleStack(new std::stack<std::filesystem::path>()), Modules(new std::unordered_map<std::filesystem::path, MyModuleObject>) {}
MyCompiler::MyCompiler(const std::filesystem::path& filepath, const std::wstring& module_name, MyCompiler& source) : Filepath(filepath), ModuleName(module_name), ObjectStorage(source.ObjectStorage), ModuleStack(source.ModuleStack), Modules(source.Modules) {}
MyCompiler::~MyCompiler() noexcept
{
	if (this->ModuleName.empty())
	{
		this->Modules->clear();
		while (!this->ModuleStack->empty()) this->ModuleStack->pop();

		delete this->ObjectStorage;
		delete this->Modules;
		delete this->ModuleStack;
	}

	this->ObjectStorage = nullptr;
	this->Modules = nullptr;
	this->ModuleStack = nullptr;
}

MyCompileError MyCompiler::CompileWrapper(celestial_instruction_stack& instructions, const std::vector<std::pair<std::wstring, std::string>>& lexeme_tokens, const MyGrammarParser::MyGrammarResult& grammar_result)
{
	if (!grammar_result.Success)
	{
		std::cout << *grammar_result.TokenTree.Root << '\n';
		const std::wstring& trailing = lexeme_tokens.at(grammar_result.Matched).first;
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

		if (grammar_result.Matched == 0)
		{
			size_t index = 0;
			std::wstringstream expected_tokens;
			std::unordered_set<const MyGrammarNode*> terminals;

			const MyCompoundGrammarNode* compound_node;
			const MyGrammarParseTree::MyTreeNode* deepest_matched_node = grammar_result.TokenTree.DeepestFullyMatchedNodes()[0];
			const MyGrammarParseTree::MyTreeNode* deepest_nonterminal_node = deepest_matched_node;

			if (dynamic_cast<const MyTerminalGrammarNode*>(deepest_matched_node->Master) != nullptr)
			{
				do
				{
					deepest_matched_node = deepest_nonterminal_node;
					deepest_nonterminal_node = deepest_nonterminal_node->Parent;
				}
				while (deepest_nonterminal_node->FullyMatched);
			}

			const MyGrammarNode* master;
			const MyDelimitedGrammarNode* delimited;
			const MyBranchGrammarNode* branched;
			const MySequencedGrammarNode* sequenced;

			if ((delimited = dynamic_cast<const MyDelimitedGrammarNode*>(deepest_nonterminal_node->Master)) != nullptr)
			{
				size_t child_index = std::distance(deepest_nonterminal_node->Children.begin(), std::find(deepest_nonterminal_node->Children.begin(), deepest_nonterminal_node->Children.end(), deepest_matched_node));

			}
			else if ((branched = dynamic_cast<const MyBranchGrammarNode*>(deepest_nonterminal_node->Master)) != nullptr)
			{

			}
			else if ((sequenced = dynamic_cast<const MySequencedGrammarNode*>(deepest_nonterminal_node->Master)) != nullptr)
			{
				std::vector<MyGrammarParseTree::MyTreeNode*>::const_iterator&& child_index = std::find(deepest_nonterminal_node->Children.begin(), deepest_nonterminal_node->Children.end(), deepest_matched_node);
				
				while (child_index != deepest_nonterminal_node->Children.end())
				{
					const MyGrammarParseTree::MyTreeNode* child = *(child_index++);
					if (child->FullyMatched) continue;
					child->Master->GetTerminals(terminals);
					if (child->Master->IsRequired()) break;
				}
			}
			else
			{
				master = deepest_nonterminal_node->Master;
				master->GetTerminals(terminals);
			}

			for (const MyGrammarNode* node : terminals)
			{
				++index;
				const MyTerminalGrammarNode* terminal = dynamic_cast<const MyTerminalGrammarNode*>(node);
				if (terminal == nullptr || terminal->GetName() == "ENDLINE" || terminal->GetName() == "NEWLINE") continue;
				const std::wstring& lexeme = terminal->GetToken().Lexeme;
				if (lexeme.length() == 0) expected_tokens << L"<" << terminal->GetName().c_str() << L">";
				else expected_tokens << lexeme;
				expected_tokens << ((index == terminals.size()) ? "\n" : ", ");
			}

			return MyCompileError::SyntaxError(L"Missing data after token [ " + deepest_matched_node->Tokens.back().Lexeme + L" ]\nExpected one of:\n ... " + expected_tokens.str(), MyErrorTraceback().Append(this->Filepath, program_line, newlines + 1, program_line.length() - 1));
		}

		const std::wstring& last = lexeme_tokens.at(grammar_result.Matched - 1).first;
		return MyCompileError::SyntaxError(L"Trailing data [ " + trailing + L" ] after token [ " + last + L" ]", MyErrorTraceback().Append(this->Filepath, program_line, newlines + 1, program_line.length() - 1));
	}
	else
	{
		//grammar_result.TokenTree.Root->PrintSuccessfull(std::wcout, 0);
		const std::vector<const MyGrammarParseTree::MyTreeNode*>& program = grammar_result.TokenTree.GetLongestSuccessfullBranch();
		const std::vector<const MyGrammarParseTree::MyTreeNode*>& program_lines = program.front()->FindAll(MyGrammarParser::GetNode("?PROGRAM_LINE"), 1);
		size_t line_number = 0;
		
		for (const MyGrammarParseTree::MyTreeNode* program_line : program_lines)
		{
			if (!program_line->FullyMatched) continue;
			const std::wstring& whole_string = MyGrammarParser::ReconstructString(program_line->Tokens);
			BooleanResult<MyGeneralObject>&& line_result = this->Compile(instructions, program_line, ++line_number, whole_string, {}, nullptr);
			if (!line_result) return line_result.GetError().InsertTraceback(0, MyErrorTraceback::TracebackLevel(line_number, -1, this->Filepath, whole_string));
		}
	}

	return MyCompileError::Success();
}

MyCompileError MyCompiler::Compile(celestial_instruction_stack& instructions, MyRoutingTable* routing_table)
{
	const bool is_main = this->ModuleName.empty();
	std::wifstream wfis(this->Filepath, std::ios::in);
	if (!wfis.good()) return MyCompileError::CompilerError(L"Failed to read input file", MyErrorTraceback());
	const std::vector<std::pair<std::wstring, std::string>>& lexeme_tokens = Tokenizer::Tokenize(wfis);
	//for (const auto& [lexeme, token] : lexeme_tokens) std::cout << token << ' ';
	if (is_main) MyGrammarParser::Load();
	const MyGrammarParser::MyGrammarResult& grammar_result = MyGrammarParser::Match(lexeme_tokens);
	const std::wstring& main_module = (is_main) ? L"<MAIN>" : this->ModuleName;
	this->ModuleStack->push(main_module);
	const MyLayerScope* root = this->ObjectStorage->EnqueueLayerScope(0, L"", main_module, this->Filepath, MyFunctionSignature(main_module, MyCallableParameters(), MyTypeDef::CreatePrimitive(this->ObjectStorage, MyTypeDef::MyPrimitiveType::INT).GetData(), {}, -1));
	const MyCompileError& compile_result = this->CompileWrapper(instructions, lexeme_tokens, grammar_result);
	this->ObjectStorage->DequeueLayerScope(instructions);

	if (is_main)
	{
		MyGrammarParser::Unload();
		if (routing_table != nullptr) *routing_table = this->ObjectStorage;
	}

	return compile_result;
}

BooleanResult<MyGeneralObject> MyCompiler::Compile(celestial_instruction_stack& instructions, const MyGrammarParseTree::MyTreeNode* node, size_t line_number, const std::wstring& program_line, const MyMetaData& meta, MyStoredObject* target, ConditionFlags cond)
{
	if (node == nullptr) throw std::runtime_error("Node is null");
	const std::string& node_name = node->Master->GetName();
	const MyBranchGrammarNode* branch_node;
	MyClassDef* parent_class = meta.GetClass(this->ObjectStorage);
	std::vector<MyFunctionDef*> parent_functions = meta.GetFunctions(this->ObjectStorage);
	
	// Main nodes
	if (node_name == "?PROGRAM_LINE" && (branch_node = dynamic_cast<const MyBranchGrammarNode*>(node->Master)) != nullptr)
	{
		const MyGrammarParseTree::MyTreeNode* matching_child = Stream(node->Children).Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched; }).FirstOrDefault(nullptr);
		if (matching_child == nullptr) throw std::runtime_error("Grammar tree token was NULL");
		return this->Compile(instructions, matching_child, line_number, program_line, meta, target, cond);
	}
	else if (node_name == "?EOL") return { {} };
	else if (node_name == "?BLOCK_SCOPE")
	{
		const MyGrammarParseTree::MyTreeNode* matching_child;
		if ((matching_child = node->Children[0])->FullyMatched && matching_child->Matched) return this->Compile(instructions, matching_child->Children[1], line_number, program_line, meta, target, cond);
		else if ((matching_child = node->Children[1])->FullyMatched && matching_child->Matched) return this->Compile(instructions, matching_child, line_number, program_line, meta, target, cond);
		else throw std::runtime_error("You shouldn't be here");
	}
	else if (node_name == "?SCOPE")
	{
		const std::vector<const MyGrammarParseTree::MyTreeNode*>& program_lines = node->FindAll(MyGrammarParser::GetNode("?PROGRAM_LINE"), 3);

		for (const MyGrammarParseTree::MyTreeNode* program_line_node : program_lines)
		{
			if (!program_line_node->FullyMatched || !Stream(program_line_node->Children).Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched && child->Matched; }).Any()) continue;
			const std::wstring& whole_string = MyGrammarParser::ReconstructString(program_line_node->Tokens);
			BooleanResult<MyGeneralObject>&& line_result = this->Compile(instructions, program_line_node, ++line_number, whole_string, meta, nullptr);
			if (line_result) continue;
			const MyFunctionDef* source_function = meta.GetFunctions(this->ObjectStorage).front();
			if (source_function == nullptr) return line_result.GetError().InsertTraceback(0, MyErrorTraceback::TracebackLevel(line_number, -1, this->Filepath, whole_string));
			else return line_result.GetError().AppendTraceback(MyErrorTraceback::TracebackLevel(line_number, -1, this->Filepath, whole_string, source_function->GetSignature()));
		}

		return MyGeneralObject();
	}
	else if (node_name == "?STATEMENT")
	{
		const MyGrammarParseTree::MyTreeNode* matching_child = Stream(node->Children).Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched && child->Matched; }).FirstOrDefault(nullptr);
		if (matching_child == nullptr) throw std::runtime_error("Grammar tree token was NULL");
		return this->Compile(instructions, matching_child, line_number, program_line, meta, target, cond);
	}
	else if (node_name == "?EXPRESSION_LINE")
	{
		const MyGrammarParseTree::MyTreeNode* expression = node->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0);
		if (expression == nullptr) throw std::runtime_error("Grammar tree token was NULL");
		return this->Compile(instructions, expression, line_number, program_line, meta, target, cond);
	}
	else if (node_name == "?TYPENAME") return MyTypeDef::CreateFromNode(node, meta, this->ObjectStorage).AsResult<MyGeneralObject>();
	
	// Statement nodes
	else if (node_name == "?FUNCTION")
	{
		const MyGrammarParseTree::MyTreeNode* template_types_node = node->Find(MyGrammarParser::GetNode("?CLASS_TEMPLATE"), 0);
		const BooleanResult<std::vector<MyGenericType>>& template_types_result = MyGenericType::CreateFromNode(template_types_node, meta, this->ObjectStorage, [&](const MyGrammarParseTree::MyTreeNode* template_default_node) {
			return this->Compile(instructions, template_default_node, line_number, program_line, meta, nullptr, cond);
		});
		if (!template_types_result) return template_types_result.GetError();
		std::vector<MyGenericConstraint> header_constraints;
		std::vector<MyGenericType> function_template_types(template_types_result.GetData());
		std::set<std::wstring> template_typenames = Stream(function_template_types).Transform([](const MyGenericType& generic) { return generic.GetGenericName(); }).Collect<std::set<std::wstring>>();
		const MyGrammarParseTree::MyTreeNode* header_constraints_node = node->Find(MyGrammarParser::GetNode("?HEADER_CONSTRAINTS"), 0);

		for (const MyGeneralObject& obj : this->ObjectStorage->GetAllObjectsAccessableByLayer(this->ObjectStorage->GetTopLayerScope()))
		{
			if (!obj.IsClass()) continue;

			for (const MyGenericType& generic : obj.GetClass()->GetTemplateParameters())
			{
				template_typenames.insert(generic.GetGenericName());
				function_template_types.push_back(generic);
			}
		}

		if (header_constraints_node != nullptr && header_constraints_node->FullyMatched && header_constraints_node->Matched)
		{
			for (const MyGrammarParseTree::MyTreeNode* header_constraint_node : header_constraints_node->FindAll(MyGrammarParser::GetNode("?CONSTRAINT"), 1))
			{
				if (!header_constraint_node->FullyMatched || !header_constraint_node->Matched) continue;
				const BooleanResult<MyGenericConstraint>& constraint_result = MyGenericConstraint::CreateFromNode(header_constraint_node, meta, this->ObjectStorage);
				if (!constraint_result) return constraint_result.GetError();
				const MyGenericConstraint& constraint = constraint_result.GetData();
				const std::set<std::wstring>& constraint_typenames = constraint.GetTypenames();
				std::set<std::wstring> difference;
				std::set_difference(constraint_typenames.begin(), constraint_typenames.end(), template_typenames.begin(), template_typenames.end(), std::inserter(difference, difference.begin()));
				if (!difference.empty()) return MyCompileError::ObjectNotFoundError(L"Failed to find generic template parameters with the specified names: [ " + STRING::join(L", ", difference.begin(), difference.end()) + L" ]", this->ObjectStorage->GetCurrentTraceback());
				header_constraints.push_back(constraint);
			}
		}

		MyAccessQualifiers access_qualifiers;
		const MyGrammarParseTree::MyTreeNode* access_qualifiers_node = node->Find(MyGrammarParser::GetNode("?OPTIONAL_ACCESS_QUALIFIER"), 0);
		if (access_qualifiers_node->FullyMatched && access_qualifiers_node->Matched) access_qualifiers.Qualify(MyAccessQualifiers::Parse(access_qualifiers_node->Tokens[0].Lexeme));

		const MyGrammarParseTree::MyTreeNode* return_type_node = node->Find(MyGrammarParser::GetNode("?TYPENAME"));
		const std::wstring& template_name = return_type_node->Tokens.front().Lexeme;
		MyTypeDef return_type = MyTypeDef::NONE();
		
		if (return_type_node->Tokens.size() == 1 && template_typenames.contains(template_name))
		{
			const MyGenericType& generic = Stream(function_template_types).Filter([&](const MyGenericType& gen) { return gen.GetGenericName() == template_name; }).First();
			return_type = generic.GetGenericType();
		}
		else
		{
			const BooleanResult<MyTypeDef>& return_type_result = MyTypeDef::CreateFromNode(return_type_node, meta, this->ObjectStorage);
			if (!return_type_result) return return_type_result.GetError();
			return_type = return_type_result.GetData();
		}

		const std::wstring& function_name = node->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0)->Tokens.front().Lexeme;
		const MyGeneralObject& original = this->ObjectStorage->GetObjectByName(function_name);

		const BooleanResult<MyCallableParameters>& parameters_result = MyCallableParameters::CreateFromNode(node->Find(MyGrammarParser::GetNode("?PARAMETER_LIST")), meta, this->ObjectStorage, function_template_types);
		if (!parameters_result) return parameters_result.GetError();
		const MyCallableParameters& parameters = parameters_result.GetData();

		const MyGrammarParseTree::MyTreeNode* function_qualifiers_node = node->Find(MyGrammarParser::GetNode("?FUNCTION_QUALIFIERS"));
		MyTypeQualifiers function_qualifiers;
		for (const MyGrammarParseTree::MyTreeNode* child : function_qualifiers_node->FindAll(MyGrammarParser::GetNode("TYPE_QUALIFIER")))
			if (child->FullyMatched) function_qualifiers.Qualify(MyTypeQualifiers::Parse(child->Tokens.front().Lexeme));

		const MyGrammarParseTree::MyTreeNode* function_priority_node = node->Find(MyGrammarParser::GetNode("?FUNCTION_PRIORITY"));
		celestial_function_priority_t function_priority = -1;

		if (function_priority_node->FullyMatched)
		{
			MyGrammarParseTree::MyTreeNode literal(MyGrammarParser::GetNode("?LITERAL"), nullptr, true, true, 1, function_priority_node->Children[1]->Tokens);
			literal.Children.push_back(function_priority_node->Children[1]);
			const BooleanResult<MyGeneralObject> priority_result = this->Compile(instructions, &literal, line_number, program_line, meta, nullptr, cond);
			if (!priority_result) return priority_result.GetError();
			const MyPrimitiveConstant& priority = priority_result.GetData().GetPrimitiveConstant();
			if (!MyTypeDef::IsIntegral(priority.GetType().GetPrimitiveType())) return MyCompileError::SyntaxError(L"Function priority must be an unsigned short value", this->ObjectStorage->GetCurrentTraceback());
			function_priority = priority.GetAs<celestial_function_priority_t>();
		}

		MyFunctionDef* function = this->ObjectStorage->Store(MyFunctionDef::NewFunctionDef(function_name, -1, parameters, return_type, function_qualifiers, access_qualifiers, function_template_types, header_constraints, function_priority));
		const MyLayerScope* layer = this->ObjectStorage->EnqueueLayerScope(line_number, program_line, this->ModuleStack->top(), this->Filepath, function->GetSignature());
		MyBytecodeEncoder::CreateStackFrame(instructions, cond, layer->StackFrameIndex);
		std::vector<MyStoredObject*> parameter_variables;
		for (const MyCallableParameters::MyParameter& parameter : parameters) parameter_variables.push_back(this->ObjectStorage->Store(parameter.GetParameterNames(), parameter.GetType(), {}, cond, instructions));

		celestial_instruction_stack function_instructions;
		const BooleanResult<MyGeneralObject>& scope_result = this->Compile(function_instructions, node->Find(MyGrammarParser::GetNode("?SCOPE")), line_number, program_line, meta.SetFunction(function_name, layer->StackFrameIndex), nullptr, cond);
		if (!scope_result) return scope_result.GetError();

		for (MyStoredObject* parameter_variable : parameter_variables) parameter_variable->Destroy();
		this->ObjectStorage->DequeueLayerScope(instructions);
		MyBytecodeEncoder::DestroyStackFrame(instructions, cond, false);
		function->FinalizeIndex(0);
		const MyFunctionSignature& signature = function->GetSignature();
		if (!original.IsEmpty() && (!original.IsFunction() || Stream(original.GetFunctions()).Any([&](MyFunctionDef* func) { return func->GetSignature() == signature; }))) return CompileError::ObjectRedeclaredError::ObjectRedeclaredError(function_name, this->ObjectStorage->GetCurrentTraceback());
		return { function };
	}
	else if (node_name == "?DEFINITION" || node_name == "?_DEFINITION")
	{
		const MyGrammarParseTree::MyTreeNode* definition = (node_name == "?_DEFINITION") ? node : node->Find(MyGrammarParser::GetNode("?_DEFINITION"), 0);
		const MyGrammarParseTree::MyTreeNode* typename_node = definition->Find(MyGrammarParser::GetNode("?TYPENAME"), 0);
		const BooleanResult<MyTypeDef>& type_def_result = MyTypeDef::CreateFromNode(typename_node, meta, this->ObjectStorage);
		if (!type_def_result) return type_def_result.GetError();
		
		const BooleanResult<MyAccessQualifiers>& access_qualifiers_result = MyAccessQualifiers::CreateFromNode(definition->Find(MyGrammarParser::GetNode("?ACCESS_QUALIFIERS"), 0), meta, this->ObjectStorage);
		if (!access_qualifiers_result) return access_qualifiers_result.GetError();
		
		bool is_multi, is_reference;
		const std::set<std::wstring>& names = MyCompiler::ParseIdentifierNode(definition, &is_multi, &is_reference);
		MyStoredObject* variable = this->ObjectStorage->Store(names, type_def_result.GetData(), access_qualifiers_result.GetData(), cond, instructions);
		
		const BooleanResult<MyGeneralObject>& expression_result = this->Compile(instructions, definition->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0), line_number, program_line, meta, variable, cond);
		if (!expression_result) return expression_result.GetError();
		const MyGeneralObject& expression = expression_result.GetData();
		if (expression.IsVariable() && expression.GetVariable() == variable) return { variable };
		return variable->ApplyOperator(instructions, cond, L"=", { { expression_result.GetData() } }, meta, this->ObjectStorage);
	}
	else if (node_name == "?DECLARATION" || node_name == "?_DECLARATION")
	{
		const MyGrammarParseTree::MyTreeNode* declaration = (node_name == "?_DECLARATION") ? node : node->Find(MyGrammarParser::GetNode("?_DECLARATION"), 0);
		const MyGrammarParseTree::MyTreeNode* typename_node = declaration->Find(MyGrammarParser::GetNode("?TYPENAME"), 0);
		const BooleanResult<MyTypeDef>& type_def_result = MyTypeDef::CreateFromNode(typename_node, meta, this->ObjectStorage);
		if (!type_def_result) return type_def_result.GetError();
		const MyTypeDef& type_def = type_def_result.GetData();

		const BooleanResult<MyAccessQualifiers>& access_qualifiers_result = MyAccessQualifiers::CreateFromNode(declaration->Find(MyGrammarParser::GetNode("?ACCESS_QUALIFIERS"), 0), meta, this->ObjectStorage);
		if (!access_qualifiers_result) return access_qualifiers_result.GetError();

		if (type_def.IsArray()) return MyCompileError::SyntaxError(L"Array declaration must have a size", this->ObjectStorage->GetCurrentTraceback());
		bool is_multi, is_reference;
		const std::set<std::wstring>& names = MyCompiler::ParseIdentifierNode(declaration, &is_multi, &is_reference);
		MyStoredObject* variable = this->ObjectStorage->Store(names, type_def, access_qualifiers_result.GetData(), cond, instructions);
		return { variable };
	}
	else if (node_name == "?ARRAY_DECLARATION")
	{
		const MyGrammarParseTree::MyTreeNode* typename_node = node->Find(MyGrammarParser::GetNode("?TYPENAME"), 0);
		const BooleanResult<MyTypeDef>& type_def_result = MyTypeDef::CreateFromNode(typename_node, meta, this->ObjectStorage);
		if (!type_def_result) return type_def_result.GetError();

		const BooleanResult<MyAccessQualifiers>& access_qualifiers_result = MyAccessQualifiers::CreateFromNode(node->Find(MyGrammarParser::GetNode("?ACCESS_QUALIFIERS"), 0), meta, this->ObjectStorage);
		if (!access_qualifiers_result) return access_qualifiers_result.GetError();

		bool is_multi, is_reference;
		const std::set<std::wstring>& names = MyCompiler::ParseIdentifierNode(node, &is_multi, &is_reference);
		
		const MyGrammarParseTree::MyTreeNode* length_node = node->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0);
		const BooleanResult<MyGeneralObject>& length_result = this->Compile(instructions, length_node, line_number, program_line, meta, target, cond);
		if (!length_result) return length_result.GetError();
		const MyGeneralObject& length = length_result.GetData();
		uint64_t array_length;
		MyStoredObject* length_variable;

		if (length.IsEnumConstant()) array_length = length.GetEnumConstant().GetAs<uint64_t>();
		else if (length.IsPrimitiveConstant()) array_length = length.GetPrimitiveConstant().GetAs<uint64_t>();
		else if (length.IsVariable() && (length_variable = length.GetVariable())->IsCompiletimeConstant()) array_length = length_variable->GetCompiletimeConstant()->GetAs<uint64_t>();
		else return MyCompileError::TypeException(L"Stack array length must be a primitive constant, enum value, or compile time constant", this->ObjectStorage->GetCurrentTraceback());

		const MyTypeDef& type_def = type_def_result.GetData().CreateArray(array_length);
		MyStoredObject* variable = this->ObjectStorage->Store(names, type_def, access_qualifiers_result.GetData(), cond, instructions);
		return { variable };
	}
	else if (node_name == "?KW_BREAK")
	{
		if (!meta.IsLoop()) return MyCompileError::SyntaxError(L"Keyword [ break ] outside of loop", this->ObjectStorage->GetCurrentTraceback());
		const MyGrammarParseTree::MyTreeNode* break_count_node = node->Find(MyGrammarParser::GetNode("?EXPRESSION"));
		size_t break_count = 1;

		if (break_count_node != nullptr && break_count_node->FullyMatched)
		{
			const BooleanResult<MyGeneralObject>& break_count_result = this->Compile(instructions, break_count_node, line_number, program_line, meta, nullptr, cond);
			if (!break_count_result) return break_count_result.GetError();
			const MyGeneralObject& break_count_obj = break_count_result.GetData();
			if (break_count_obj.IsPrimitiveConstant()) break_count = break_count_obj.GetPrimitiveConstant().GetAs<size_t>();
			else return MyCompileError::ArgumentError(L"Keyword [ break ] argument must be a compiletime constant", this->ObjectStorage->GetCurrentTraceback());
		}

		std::cerr << "Implement linker 'break'\n";
		return { {} };
	}
	else if (node_name == "?KW_CLASS")
	{
		const BooleanResult<MyAccessQualifiers>& access_qualifiers_result = MyAccessQualifiers::CreateFromNode(node->Find(MyGrammarParser::GetNode("?ACCESS_QUALIFIERS"), 0), meta, this->ObjectStorage);
		if (!access_qualifiers_result) return access_qualifiers_result.GetError();
		MyAccessQualifiers access_qualifiers = access_qualifiers_result.GetData();

		const BooleanResult<MyClassQualifiers>& class_qualifiers_result = MyClassQualifiers::CreateFromNode(node->Find(MyGrammarParser::GetNode("?CLASS_QUALIFIERS"), 0), meta, this->ObjectStorage);
		if (!class_qualifiers_result) return class_qualifiers_result.GetError();
		MyClassQualifiers class_qualifiers = class_qualifiers_result.GetData();

		const MyGrammarParseTree::MyTreeNode* class_name_node = node->Find(MyGrammarParser::GetNode("?CLASS_NAME"), 0);
		const std::set<std::wstring>& class_names = Stream(class_name_node->FindAll(MyGrammarParser::GetNode("IDENTIFIER")))
			.Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched; })
			.Transform([](const MyGrammarParseTree::MyTreeNode* child) { return child->Tokens[0].Lexeme; })
			.Collect<std::set<std::wstring>>();

		const MyGrammarParseTree::MyTreeNode* class_template_node = node->Find(MyGrammarParser::GetNode("?CLASS_TEMPLATE"), 0);
		const BooleanResult<std::vector<MyGenericType>>& template_parameters_result = MyGenericType::CreateFromNode(class_template_node, meta, this->ObjectStorage, [&](const MyGrammarParseTree::MyTreeNode* template_default_node) {
			return this->Compile(instructions, template_default_node, line_number, program_line, meta, nullptr, cond);
			});
		if (!template_parameters_result) return template_parameters_result.GetError();
		std::vector<MyGenericType> template_parameters = template_parameters_result.GetData();
		std::set<std::wstring> template_typenames = Stream(template_parameters).Transform([](const MyGenericType& generic) { return generic.GetGenericName(); }).Collect<std::set<std::wstring>>();

		for (const MyGeneralObject& obj : this->ObjectStorage->GetAllObjectsAccessableByLayer(this->ObjectStorage->GetTopLayerScope()))
		{
			if (!obj.IsClass()) continue;

			for (const MyGenericType& generic : obj.GetClass()->GetTemplateParameters())
			{
				template_typenames.insert(generic.GetGenericName());
				template_parameters.push_back(generic);
			}
		}

		const MyGrammarParseTree::MyTreeNode* class_supers_node = node->Find(MyGrammarParser::GetNode("?CLASS_SUPERS"), 0);
		std::vector<std::wstring> class_supers;

		if (class_supers_node->FullyMatched)
		{
			class_supers = Stream(class_supers_node->FindAll(MyGrammarParser::GetNode("IDENTIFIER")))
				.Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched; })
				.Transform([](const MyGrammarParseTree::MyTreeNode* child) { return child->Tokens[0].Lexeme; })
				.Collect<std::vector<std::wstring>>();
		}

		const MyGrammarParseTree::MyTreeNode* class_scope_node = node->Find(MyGrammarParser::GetNode("?CLASS_SCOPE"), 0);
		const std::vector<const MyGrammarParseTree::MyTreeNode*>& class_def_lines = class_scope_node->FindAll(MyGrammarParser::GetNode("?CLASSDEF_LINE"), 3);
		MyMetaData class_scope_meta = meta.SetVariable("default_access", L"public");
		MyAccessQualifiers::Qualifiers default_access_qualifier = MyAccessQualifiers::Qualifiers::PUBLIC;

		std::vector<MyGenericConstraint> class_constraints;

		for (const MyGrammarParseTree::MyTreeNode* class_constraint_node : class_scope_node->FindAll(MyGrammarParser::GetNode("?CLASS_CONSTRAINT"), 3))
		{
			if (!class_constraint_node->FullyMatched || !class_constraint_node->Matched) continue;
			const BooleanResult<MyGenericConstraint>& constraint_result = MyGenericConstraint::CreateFromNode(class_constraint_node->Find(MyGrammarParser::GetNode("?CONSTRAINT"), 0), meta, this->ObjectStorage);
			if (!constraint_result) return constraint_result.GetError();
			const MyGenericConstraint& constraint = constraint_result.GetData();
			const std::set<std::wstring>& constraint_typenames = constraint.GetTypenames();
			std::set<std::wstring> difference;
			std::set_difference(constraint_typenames.begin(), constraint_typenames.end(), template_typenames.begin(), template_typenames.end(), std::inserter(difference, difference.begin()));
			if (!difference.empty()) return MyCompileError::ObjectNotFoundError(L"Failed to find generic template parameters with the specified names: [ " + STRING::join(L", ", difference.begin(), difference.end()) + L" ]", this->ObjectStorage->GetCurrentTraceback());
			class_constraints.push_back(constraint);
		}

		MyClassDef* class_def = this->ObjectStorage->Store({ class_names, class_qualifiers, access_qualifiers, template_parameters, class_supers, class_constraints });
		this->ObjectStorage->EnqueueLayerScope(line_number, program_line, this->ModuleStack->top(), this->Filepath, *class_def);

		for (const MyGrammarParseTree::MyTreeNode* classdef_line_node : class_def_lines)
		{
			const MyGrammarParseTree::MyTreeNode* classdef_line = Stream(classdef_line_node->Children).Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched && child->Matched; }).FirstOrDefault(nullptr);
			if (!classdef_line_node->FullyMatched || classdef_line == nullptr) continue;
			const std::wstring& whole_string = MyGrammarParser::ReconstructString(classdef_line->Tokens);
			const std::string& line_node_name = classdef_line->Master->GetName();
			BooleanResult<MyGeneralObject> line_result = MyCompileError::Success();

			std::vector<MyGenericConstraint> header_constraints;
			const MyGrammarParseTree::MyTreeNode* header_constraints_node = classdef_line->Find(MyGrammarParser::GetNode("?HEADER_CONSTRAINTS"), 1);

			if (header_constraints_node != nullptr && header_constraints_node->FullyMatched && header_constraints_node->Matched)
			{
				for (const MyGrammarParseTree::MyTreeNode* header_constraint_node : header_constraints_node->FindAll(MyGrammarParser::GetNode("?CONSTRAINT"), 1))
				{
					if (!header_constraint_node->FullyMatched || !header_constraint_node->Matched) continue;
					const BooleanResult<MyGenericConstraint>& constraint_result = MyGenericConstraint::CreateFromNode(header_constraint_node, meta, this->ObjectStorage);
					if (!constraint_result) return constraint_result.GetError();
					const MyGenericConstraint& constraint = constraint_result.GetData();
					const std::set<std::wstring>& constraint_typenames = constraint.GetTypenames();
					std::set<std::wstring> difference;
					std::set_difference(constraint_typenames.begin(), constraint_typenames.end(), template_typenames.begin(), template_typenames.end(), std::inserter(difference, difference.begin()));
					if (!difference.empty()) return MyCompileError::ObjectNotFoundError(L"Failed to find generic template parameters with the specified names: [ " + STRING::join(L", ", difference.begin(), difference.end()) + L" ]", this->ObjectStorage->GetCurrentTraceback());
					header_constraints.push_back(constraint);
				}
			}
			
			if (line_node_name == "?MEMBER_DECLARATION" || line_node_name == "?MEMBER_DEFINITION")
			{
				const BooleanResult<MyGeneralObject>& member_result = this->Compile(instructions, classdef_line->Children[1], line_number, program_line, meta, nullptr, cond);
				if (!member_result) return member_result.GetError();
				const MyGeneralObject& property = member_result.GetData();
				class_def->AddProperty(property.GetCalculatedNames(), property.GetCalculatedType(), header_constraints, property);
				continue;
			}
			else if (line_node_name == "?METHOD_DEFINITION")
			{
				const BooleanResult<MyGeneralObject>& method_result = this->Compile(instructions, classdef_line->Children[1], line_number, program_line, meta, nullptr, cond);
				if (!method_result) return method_result.GetError();
				const MyGeneralObject& property = method_result.GetData();
				if (!property.IsFunction()) return MyCompileError::CorruptError(L"Method definition returned non-function object of type [ " + property.GetCalculatedType().ToString() + L" ]", this->ObjectStorage->GetCurrentTraceback());
				class_def->AddMethod(property.GetFunction(), header_constraints);
				continue;
			}
			else if (line_node_name == "?ACCESS_SEPARATOR")
			{
				default_access_qualifier = MyAccessQualifiers::Parse(classdef_line->Find(MyGrammarParser::GetNode("ACCESS_QUALIFIER"), 0)->Tokens[0].Lexeme);
				continue;
			}
			else if (line_node_name == "?CLASS_CONSTRAINT") continue;
			else if (line_node_name == "?CLASS_CONSTRUCTOR")
			{
				MyAccessQualifiers constructor_access;
				const MyGrammarParseTree::MyTreeNode* constructor_access_node = classdef_line->Find(MyGrammarParser::GetNode("?OPTIONAL_ACCESS_QUALIFIER"), 0);
				if (constructor_access_node->FullyMatched) constructor_access.Qualify(MyAccessQualifiers::Parse(constructor_access_node->Find(MyGrammarParser::GetNode("ACCESS_QUALIFIER"), 0)->Tokens[0].Lexeme));

				const std::wstring& constructor_name = classdef_line->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0)->Tokens[0].Lexeme;
				if (!class_names.contains(constructor_name)) return MyCompileError::ObjectNotFoundError(L"Unbound constructor [ " + constructor_name + L" ] does not belong to this class", this->ObjectStorage->GetCurrentTraceback());
				const BooleanResult<MyCallableParameters>& constructor_parameters_result = MyCallableParameters::CreateFromNode(classdef_line->Find(MyGrammarParser::GetNode("?PARAMETER_LIST"), 0), meta, this->ObjectStorage, template_parameters);
				const MyCallableParameters& constructor_parameters = constructor_parameters_result.GetData();

				MyFunctionDef* constructor = this->ObjectStorage->Store(MyFunctionDef::NewConstructorDef(class_def->GetConstructorNameFor(), -1, constructor_parameters, MyTypeDef::VOID(), 0, constructor_access));
				const MyLayerScope* layer = this->ObjectStorage->EnqueueLayerScope(line_number, program_line, this->ModuleStack->top(), this->Filepath, constructor->GetSignature());
				std::vector<MyStoredObject*> parameter_variables;
				for (const MyCallableParameters::MyParameter& parameter : constructor_parameters) parameter_variables.push_back(this->ObjectStorage->Store(parameter.GetParameterNames(), parameter.GetType(), {}, cond, instructions));

				celestial_instruction_stack function_instructions;
				const BooleanResult<MyGeneralObject>& scope_result = this->Compile(function_instructions, node->Find(MyGrammarParser::GetNode("?SCOPE")), line_number, program_line, meta.SetFunction(constructor->GetFunctionName(), layer->StackFrameIndex), nullptr, cond);
				if (!scope_result) return scope_result.GetError();

				for (MyStoredObject* parameter_variable : parameter_variables) parameter_variable->Destroy();
				this->ObjectStorage->DequeueLayerScope(instructions);
				//constructor->FinalizeIndex(function_index);
				class_def->AddConstructor(constructor, header_constraints);
				continue;
			}
			else if (line_node_name == "?CLASS_DESTRUCTOR")
			{
				MyAccessQualifiers destructor_access;
				const MyGrammarParseTree::MyTreeNode* destructor_access_node = classdef_line->Find(MyGrammarParser::GetNode("?OPTIONAL_ACCESS_QUALIFIER"), 0);
				if (destructor_access_node->FullyMatched) destructor_access.Qualify(MyAccessQualifiers::Parse(destructor_access_node->Find(MyGrammarParser::GetNode("ACCESS_QUALIFIER"), 0)->Tokens[0].Lexeme));

				const std::wstring& destructor_name = classdef_line->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0)->Tokens[0].Lexeme;
				if (!class_names.contains(destructor_name)) return MyCompileError::ObjectNotFoundError(L"Unbound destructor [ " + destructor_name + L" ] does not belong to this class", this->ObjectStorage->GetCurrentTraceback());
				const BooleanResult<MyCallableParameters>& destructor_parameters_result = MyCallableParameters::CreateFromNode(classdef_line->Find(MyGrammarParser::GetNode("?PARAMETER_LIST"), 0), meta, this->ObjectStorage, template_parameters);
				const MyCallableParameters& destructor_parameters = destructor_parameters_result.GetData();

				MyFunctionDef* destructor = this->ObjectStorage->Store(MyFunctionDef::NewDestructorDef(class_def->GetDestructorNameFor(), -1, destructor_parameters, MyTypeDef::VOID(), 0, destructor_access));
				const MyLayerScope* layer = this->ObjectStorage->EnqueueLayerScope(line_number, program_line, this->ModuleStack->top(), this->Filepath, destructor->GetSignature());
				std::vector<MyStoredObject*> parameter_variables;
				for (const MyCallableParameters::MyParameter& parameter : destructor_parameters) parameter_variables.push_back(this->ObjectStorage->Store(parameter.GetParameterNames(), parameter.GetType(), {}, cond, instructions));

				celestial_instruction_stack function_instructions;
				const BooleanResult<MyGeneralObject>& scope_result = this->Compile(function_instructions, node->Find(MyGrammarParser::GetNode("?SCOPE")), line_number, program_line, meta.SetFunction(destructor->GetFunctionName(), layer->StackFrameIndex), nullptr, cond);
				if (!scope_result) return scope_result.GetError();

				for (MyStoredObject* parameter_variable : parameter_variables) parameter_variable->Destroy();
				this->ObjectStorage->DequeueLayerScope(instructions);
				//destructor->FinalizeIndex(function_index);
				class_def->AddDestructor(destructor, header_constraints);
				continue;
			}
			else if (line_node_name == "?CLASS_OPERATOR")
			{
				MyAccessQualifiers operator_access;
				const MyGrammarParseTree::MyTreeNode* operator_access_node = classdef_line->Find(MyGrammarParser::GetNode("?OPTIONAL_ACCESS_QUALIFIER"), 0);
				if (operator_access_node->FullyMatched) operator_access.Qualify(MyAccessQualifiers::Parse(operator_access_node->Find(MyGrammarParser::GetNode("ACCESS_QUALIFIER"), 0)->Tokens[0].Lexeme));

				const BooleanResult<MyTypeDef>& operator_returns = MyTypeDef::CreateFromNode(classdef_line->Find(MyGrammarParser::GetNode("?TYPENAME"), 0), meta, this->ObjectStorage);
				if (!operator_returns) return operator_returns.GetError();

				const BooleanResult<MyCallableParameters>& operator_parameters_result = MyCallableParameters::CreateFromNode(classdef_line->Find(MyGrammarParser::GetNode("?PARAMETER_LIST"), 0), meta, this->ObjectStorage, template_parameters);
				const MyCallableParameters& operator_parameters = operator_parameters_result.GetData();

				const std::wstring& operator_target = classdef_line->Find(MyGrammarParser::GetNode("?OPERATOR_TARGET"), 0)->Tokens[0].Lexeme;

				MyFunctionDef* operator_ = this->ObjectStorage->Store(MyFunctionDef::NewOperatorDef(class_def->GetOperatorNameFor(operator_target), -1, operator_parameters, operator_returns.GetData(), 0, operator_access));
				const MyLayerScope* layer = this->ObjectStorage->EnqueueLayerScope(line_number, program_line, this->ModuleStack->top(), this->Filepath, operator_->GetSignature());
				std::vector<MyStoredObject*> parameter_variables;
				for (const MyCallableParameters::MyParameter& parameter : operator_parameters) parameter_variables.push_back(this->ObjectStorage->Store(parameter.GetParameterNames(), parameter.GetType(), {}, cond, instructions));

				celestial_instruction_stack function_instructions;
				const BooleanResult<MyGeneralObject>& scope_result = this->Compile(function_instructions, node->Find(MyGrammarParser::GetNode("?SCOPE")), line_number, program_line, meta.SetFunction(operator_->GetFunctionName(), layer->StackFrameIndex), nullptr, cond);
				if (!scope_result) return scope_result.GetError();

				for (MyStoredObject* parameter_variable : parameter_variables) parameter_variable->Destroy();
				this->ObjectStorage->DequeueLayerScope(instructions);
				//operator_->FinalizeIndex(function_index);
				class_def->AddOperator(operator_, header_constraints);
				continue;
			}
			else if (line_node_name == "?CLASS_CASTOR")
			{
				MyAccessQualifiers operator_access;
				const MyGrammarParseTree::MyTreeNode* operator_access_node = classdef_line->Find(MyGrammarParser::GetNode("?OPTIONAL_ACCESS_QUALIFIER"), 0);
				if (operator_access_node->FullyMatched) operator_access.Qualify(MyAccessQualifiers::Parse(operator_access_node->Find(MyGrammarParser::GetNode("ACCESS_QUALIFIER"), 0)->Tokens[0].Lexeme));

				const BooleanResult<MyTypeDef>& operator_returns_result = MyTypeDef::CreateFromNode(classdef_line->Find(MyGrammarParser::GetNode("?TYPENAME"), 0), meta, this->ObjectStorage);
				if (!operator_returns_result) return operator_returns_result.GetError();
				const MyTypeDef& operator_returns = operator_returns_result.GetData();

				const BooleanResult<MyCallableParameters>& operator_parameters_result = MyCallableParameters::CreateFromNode(classdef_line->Find(MyGrammarParser::GetNode("?PARAMETER_LIST"), 0), meta, this->ObjectStorage, template_parameters);
				const MyCallableParameters& operator_parameters = operator_parameters_result.GetData();

				MyFunctionDef* operator_ = this->ObjectStorage->Store(MyFunctionDef::NewCastorDef(class_def->GetCastorNameFor(operator_returns), -1, operator_parameters, operator_returns, 0, operator_access));
				const MyLayerScope* layer = this->ObjectStorage->EnqueueLayerScope(line_number, program_line, this->ModuleStack->top(), this->Filepath, operator_->GetSignature());
				std::vector<MyStoredObject*> parameter_variables;
				for (const MyCallableParameters::MyParameter& parameter : operator_parameters) parameter_variables.push_back(this->ObjectStorage->Store(parameter.GetParameterNames(), parameter.GetType(), {}, cond, instructions));

				celestial_instruction_stack function_instructions;
				const BooleanResult<MyGeneralObject>& scope_result = this->Compile(function_instructions, node->Find(MyGrammarParser::GetNode("?SCOPE")), line_number, program_line, meta.SetFunction(operator_->GetFunctionName(), layer->StackFrameIndex), nullptr, cond);
				if (!scope_result) return scope_result.GetError();

				for (MyStoredObject* parameter_variable : parameter_variables) parameter_variable->Destroy();
				this->ObjectStorage->DequeueLayerScope(instructions);
				//operator_->FinalizeIndex(function_index);
				class_def->AddCastor(operator_, header_constraints);
				continue;
			}
			else line_result = this->Compile(instructions, classdef_line, ++line_number, whole_string, meta, nullptr);
			
			if (line_result)
			{
				const MyGeneralObject& obj = line_result.GetData();
				if (obj.IsClass()) class_def->AddSubClass(obj.GetClass());
				else if (obj.IsNamespace()) class_def->AddSubSpace(obj.GetNamespace());
				else return MyCompileError::AttributeException(L"Unrecognized child object of type [ " + obj.GetCalculatedType().ToString() + L" ]", this->ObjectStorage->GetCurrentTraceback());;
				continue;
			}

			const MyFunctionDef* source_function = Stream(meta.GetFunctions(this->ObjectStorage)).FirstOrDefault(nullptr);
			if (source_function == nullptr) return line_result.GetError().InsertTraceback(0, MyErrorTraceback::TracebackLevel(line_number, -1, this->Filepath, whole_string));
			else return line_result.GetError().AppendTraceback(MyErrorTraceback::TracebackLevel(line_number, -1, this->Filepath, whole_string, source_function->GetSignature()));
		}
		
		this->ObjectStorage->DequeueLayerScope(instructions);
		return { { class_def } };
	}
	else if (node_name == "?KW_ENUM")
	{
		const BooleanResult<MyAccessQualifiers>& access_qualifiers_result = MyAccessQualifiers::CreateFromNode(node->Find(MyGrammarParser::GetNode("?ACCESS_QUALIFIERS"), 0), meta, this->ObjectStorage);
		if (!access_qualifiers_result) return access_qualifiers_result.GetError();
		const std::wstring& name = node->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0)->Tokens[0].Lexeme;
		std::map<std::wstring, MyPrimitiveConstant> enum_values, typed_enum_values;
		uint64_t last_defined_enum = -1;

		std::vector<const MyGrammarParseTree::MyTreeNode*> enum_nodes = Stream(node->FindAll(MyGrammarParser::GetNode("?ENUM")))
			.Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->Matched && child->FullyMatched; })
			.Collect();

		for (const MyGrammarParseTree::MyTreeNode* enum_node : enum_nodes)
		{
			const std::wstring& enum_name = enum_node->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0)->Tokens[0].Lexeme;
			const MyGrammarParseTree::MyTreeNode* enum_value_node = enum_node->Find(MyGrammarParser::GetNode("?INTEGRAL_LITERAL"), 1);

			if (enum_value_node != nullptr && enum_value_node->FullyMatched && enum_value_node->Matched)
			{
				const BooleanResult<MyGeneralObject>& value_result = this->Compile(instructions, enum_value_node, line_number, program_line, meta, nullptr, cond);
				if (!value_result) return value_result.GetError();
				else if (!value_result.GetData().IsPrimitiveConstant()) throw std::runtime_error("You shouldn't be here");
				const MyPrimitiveConstant& constant = value_result.GetData().GetPrimitiveConstant();
				last_defined_enum = constant.AsType(this->ObjectStorage, MyTypeDef::MyPrimitiveType::LONG).GetData().GetAs<uint64_t>();
				enum_values[enum_name] = constant;
			}
			else
			{
				const BooleanResult<MyPrimitiveConstant>& constant_result = MyPrimitiveConstant::CreateLong(this->ObjectStorage, last_defined_enum++);
				if (!constant_result) return constant_result.GetError();
				enum_values[enum_name] = constant_result.GetData();
			}
		}
		
		const MyGrammarParseTree::MyTreeNode* enum_type_node = node->Find(MyGrammarParser::GetNode("?ENUM_TYPE"), 0);
		MyTypeDef enum_type = MyTypeDef::NONE();

		if (enum_type_node->FullyMatched && enum_type_node->Matched)
		{
			const BooleanResult<MyTypeDef>& enum_type_result = MyTypeDef::CreateFromNode(enum_type_node->Find(MyGrammarParser::GetNode("?TYPENAME"), 0), meta, this->ObjectStorage);
			if (!enum_type_result) return enum_type_result.GetError();
			enum_type = enum_type_result.GetData();
		}
		else
		{
			MyTypeDef largest_type = MyTypeDef::CreatePrimitive(this->ObjectStorage, MyTypeDef::MyPrimitiveType::BIT).GetData();
			uint64_t largest_value;

			for (const auto& [enum_name, enum_value] : enum_values)
			{
				const MyTypeDef& enum_value_type = enum_value.GetType();
				
				if (enum_value_type.GetSize() > largest_type.GetSize())
				{
					uint64_t enum_value_int = enum_value.GetAs<uint64_t>();
					bool is_negative = static_cast<int64_t>(enum_value_int) < 0;
					if (is_negative) largest_type = MyTypeDef::CreatePrimitive(this->ObjectStorage, MyTypeDef::NearestSignedVariant(largest_type.GetPrimitiveType())).GetData();
					else largest_type = enum_value_type;
				}
			}

			enum_type = largest_type;
		}
		
		for (const auto& [enum_name, enum_value] : enum_values)
		{
			const BooleanResult<MyPrimitiveConstant>& typed = enum_value.AsType(this->ObjectStorage, enum_type.GetPrimitiveType(), enum_type.GetTypeQualifiers());
			if (!typed) return typed.GetError();
			typed_enum_values[enum_name] = typed.GetData();
		}

		MyEnumDef* enum_def = this->ObjectStorage->Store({ name, enum_type, typed_enum_values, access_qualifiers_result.GetData(), this->ObjectStorage });
		return { { enum_def } };
	}
	else if (node_name == "?KW_DESTROY")
	{
		const MyGrammarParseTree::MyTreeNode* destroy_arguments_node = node->Find(MyGrammarParser::GetNode("?OPTIONAL_ARGUMENT_LIST"), 0);
		const std::wstring& target_name = node->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0)->Tokens[0].Lexeme;
		MyCallableArguments arguments;

		if (destroy_arguments_node != nullptr && destroy_arguments_node->FullyMatched)
		{
			const BooleanResult<MyCallableArguments>& arguments_result = this->CreateCallableArgumentsFromNode(instructions, destroy_arguments_node->Children[0], line_number, program_line, meta, cond);
			if (!arguments_result) return arguments_result.GetError();
			arguments = arguments_result.GetData();
		}

		const MyGeneralObject& target = this->ObjectStorage->GetObjectByName(target_name);
		const MyTypeDef& target_type = target.GetCalculatedType();
		size_t arguments_size = arguments.size();

		if (target.IsEmpty()) return CompileError::ObjectNotFoundError::ObjectNotFoundError(target_name, this->ObjectStorage->GetCurrentTraceback());
		else if (target.IsVariable() && !target_type.IsPrimitive())
		{
			MyClassDef* cls = target_type.GetClassDef();
			BooleanResult<const MyFunctionDef*> destructor_result = cls->GetDestructorFor(meta, this->ObjectStorage, arguments);
			if (!destructor_result) return destructor_result.GetError();
			const BooleanResult<MyGeneralObject>& call_result = destructor_result.GetData()->Call(instructions, arguments, this->ObjectStorage);
			if (!call_result) return call_result.GetError();
			else if (!call_result.GetData().GetCalculatedType().IsVoidType()) return MyCompileError::TypeException(L"Destructor function returned non-void value", this->ObjectStorage->GetCurrentTraceback());
			this->ObjectStorage->Destroy(target_name);
		}
		else if (arguments_size > 0 && target.IsStorable()) return MyCompileError::ArgumentOverflowError(L"Default destructor for primitive type [ " + target_type.ToString() + L" ] takes no arguments, got " + std::to_wstring(arguments_size), this->ObjectStorage->GetCurrentTraceback());
		else if (arguments_size > 0) return MyCompileError::ArgumentOverflowError(L"Default destructor for non-storable type [ " + target_type.ToString() + L" ] takes no arguments, got " + std::to_wstring(arguments_size), this->ObjectStorage->GetCurrentTraceback());
		else this->ObjectStorage->Destroy(target_name);
		
		std::cerr << "Implement linker 'destroy'\n";
		return { {} };
	}
	else if (node_name == "?KW_DELETE")
	{
		const MyGrammarParseTree::MyTreeNode* delete_arguments_node = node->Find(MyGrammarParser::GetNode("?OPTIONAL_ARGUMENT_LIST"), 0);
		const std::wstring& target_name = node->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0)->Tokens[0].Lexeme;
		MyCallableArguments arguments;

		if (delete_arguments_node != nullptr && delete_arguments_node->FullyMatched)
		{
			const BooleanResult<MyCallableArguments>& arguments_result = this->CreateCallableArgumentsFromNode(instructions, delete_arguments_node->Children[0], line_number, program_line, meta, cond);
			if (!arguments_result) return arguments_result.GetError();
			arguments = arguments_result.GetData();
		}

		const MyGeneralObject& target = this->ObjectStorage->GetObjectByName(target_name);
		const MyTypeDef& target_type = target.GetCalculatedType();
		size_t arguments_size = arguments.size();

		if (target.IsEmpty()) return CompileError::ObjectNotFoundError::ObjectNotFoundError(target_name, this->ObjectStorage->GetCurrentTraceback());
		else if (target.IsVariable() && !target_type.IsPrimitive())
		{
			MyClassDef* cls = target_type.GetClassDef();
			BooleanResult<const MyFunctionDef*> destructor_result = cls->GetDestructorFor(meta, this->ObjectStorage, arguments);
			if (!destructor_result) return destructor_result.GetError();
			const BooleanResult<MyGeneralObject>& call_result = destructor_result.GetData()->Call(instructions, arguments, this->ObjectStorage);
			if (!call_result) return call_result.GetError();
			else if (!call_result.GetData().GetCalculatedType().IsVoidType()) return MyCompileError::TypeException(L"Destructor function returned non-void value", this->ObjectStorage->GetCurrentTraceback());
			this->ObjectStorage->Destroy(target_name);
		}
		else if (arguments_size > 0 && target.IsStorable()) return MyCompileError::ArgumentOverflowError(L"Default destructor for primitive type [ " + target_type.ToString() + L" ] takes no arguments, got " + std::to_wstring(arguments_size), this->ObjectStorage->GetCurrentTraceback());
		else if (arguments_size > 0) return MyCompileError::ArgumentOverflowError(L"Default destructor for non-storable type [ " + target_type.ToString() + L" ] takes no arguments, got " + std::to_wstring(arguments_size), this->ObjectStorage->GetCurrentTraceback());
		else this->ObjectStorage->Destroy(target_name);

		std::cerr << "Implement linker 'delete'\n";
		return { {} };
	}
	else if (node_name == "?KW_IMPORT")
	{
		const MyGrammarParseTree::MyTreeNode* module_access_node = node->Find(MyGrammarParser::GetNode("?OPTIONAL_ACCESS_QUALIFIER"), 0);
		MyAccessQualifiers module_access;
		if (module_access_node->Matched && module_access_node->FullyMatched) module_access.Qualify(MyAccessQualifiers::Parse(module_access_node->Tokens[0].Lexeme));

		const MyGrammarParseTree::MyTreeNode* import_type_node = node->Find(MyGrammarParser::GetNode("?KW_IMPORT_TYPE"), 0);
		const MyGrammarParseTree::MyTreeNode* import_as_node = node->Find(MyGrammarParser::GetNode("?IMPORT_AS"), 0);
		const bool is_import_dynamic = import_type_node != nullptr && import_type_node->FullyMatched && import_type_node->Tokens[0].Lexeme == L"dynamic";
		const std::wstring& path_str = node->Find(MyGrammarParser::GetNode("STRING_LITERAL"), 0)->Tokens[0].Lexeme;
		const std::filesystem::path& module_path = std::filesystem::weakly_canonical(path_str.substr(1, path_str.length() - 2));
		const std::wstring& module_name = (import_as_node == nullptr || !import_as_node->FullyMatched) ? module_path.filename().wstring() : import_as_node->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0)->Tokens[0].Lexeme;
		MyModuleObject* result_module = nullptr;
		
		if (this->Modules->contains(module_path)) result_module = &this->Modules->at(module_path);
		else if (std::filesystem::is_regular_file(module_path))
		{
			result_module = &(*this->Modules->insert_or_assign(module_path, MyModuleObject(module_path, module_name, module_access)).first).second;
			MyCompiler module_compiler(module_path, module_name, *this);
			const MyCompileError& module_error = module_compiler.Compile(instructions, nullptr);
			if (module_error.ExitCode() != 0) return module_error;
		}
		else if (std::filesystem::is_directory(module_path))
		{
			std::unordered_map<std::wstring, MyModuleObject*> module_children;
			
			for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(module_path))
			{
				const std::filesystem::path& child_module_path = entry.path();
				const std::wstring& child_module_name = child_module_path.filename().wstring();
				MyModuleObject* child;

				if (!entry.is_regular_file() || child_module_path.extension() != L".cstl") continue;
				else if (this->Modules->contains(child_module_path)) child = &this->Modules->at(child_module_path);
				else
				{
					child = &(*this->Modules->insert_or_assign(child_module_path, MyModuleObject(child_module_path, child_module_name, MyAccessQualifiers())).first).second;
					MyCompiler module_compiler(child_module_path, child_module_name, *this);
					const MyCompileError& module_error = module_compiler.Compile(instructions, nullptr);
					if (module_error.ExitCode() != 0) return module_error;
				}

				module_children.insert({ child_module_name, child });
			}

			result_module = &(*this->Modules->insert_or_assign(module_path, MyModuleObject(module_path, module_name, module_children, module_access)).first).second;
		}
		else return MyCompileError::ImportException(L"The specified file or package does not exist\n" + module_path.wstring(), this->ObjectStorage->GetCurrentTraceback());

		if (is_import_dynamic)
		{
			return MyCompileError::NotImplementedException(L"Dynamic imports not yet implemented", this->ObjectStorage->GetCurrentTraceback());
		}

		MyModuleObject* module_ = this->ObjectStorage->Store(result_module);
		std::cerr << "Implement linker 'import'\n";
		return { { module_ } };
	}
	else if (node_name == "?KW_LOCK")
	{
		const MyGrammarParseTree::MyTreeNode* semaphore_node = node->Find(MyGrammarParser::GetNode("?SUB_EXPRESSION"), 0);
		const BooleanResult<MyGeneralObject>& semaphore_result = this->Compile(instructions, semaphore_node, line_number, program_line, meta, nullptr, cond);
		if (!semaphore_result) return semaphore_result.GetError();

		const MyGrammarParseTree::MyTreeNode* block_scope = node->Find(MyGrammarParser::GetNode("?BLOCK_SCOPE"), 0);
		const BooleanResult<MyGeneralObject>& block_scope_result = this->Compile(instructions, block_scope, line_number, program_line, meta, nullptr, cond);
		if (!block_scope_result) return semaphore_result.GetError();

		std::cerr << "Implement linker 'lock'\n";
		return { {} };
	}
	else if (node_name == "?KW_NAMESPACE")
	{
		const BooleanResult<MyAccessQualifiers>& access_qualifiers_result = MyAccessQualifiers::CreateFromNode(node->Find(MyGrammarParser::GetNode("?ACCESS_QUALIFIERS"), 0), meta, this->ObjectStorage);
		if (!access_qualifiers_result) return access_qualifiers_result.GetError();

		const std::wstring& namespace_name = node->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0)->Tokens[0].Lexeme;
		MyNamespaceDef* namespace_ = this->ObjectStorage->Store({ namespace_name, access_qualifiers_result.GetData() });

		this->ObjectStorage->EnqueueLayerScope(line_number, program_line, this->ModuleName, this->Filepath, *namespace_);
		const MyGrammarParseTree::MyTreeNode* scope = node->Find(MyGrammarParser::GetNode("?SCOPE"), 0);
		const BooleanResult<MyGeneralObject>& scope_result = this->Compile(instructions, scope, line_number, program_line, meta, nullptr, cond);
		if (!scope_result) return scope_result.GetError();
		this->ObjectStorage->DequeueLayerScope(instructions);
		
		return { { namespace_ } };
	}
	else if (node_name == "?KW_RETURN")
	{
		const MyGrammarParseTree::MyTreeNode* return_value_node = node->Find(MyGrammarParser::GetNode("?KW_RETURN_VALUE"), 0);
		const MyFunctionDef* source_function = meta.GetFunctions(this->ObjectStorage).front();
		if (source_function == nullptr) return MyCompileError::SyntaxError(L"Return outside of function", this->ObjectStorage->GetCurrentTraceback());
		const MyTypeDef& return_type = source_function->GetReturnType();
		
		if (return_value_node != nullptr && return_value_node->FullyMatched && return_value_node->Matched)
		{
			if (return_type.IsVoidType()) return MyCompileError::SyntaxError(L"Void function cannot return value", this->ObjectStorage->GetCurrentTraceback());
			const BooleanResult<MyGeneralObject>& return_value = this->Compile(instructions, return_value_node->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0), line_number, program_line, meta, nullptr, cond);
			if (!return_value) return return_value.GetError();
			const MyTypeDef& return_value_type = return_value.GetData().GetCalculatedType();
			if (!return_value_type.IsImplicitlyConvertibleTo(return_type, meta, this->ObjectStorage)) return CompileError::TypeCastError::ImplicitTypeCastError(return_value_type.ToString(), return_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
		}
		else if (!return_type.IsVoidType()) return MyCompileError::SyntaxError(L"Non-void function must return value", this->ObjectStorage->GetCurrentTraceback());

		std::cerr << "Implement linker 'return'\n";
		return { { } };
	}
	else if (node_name == "?KW_YIELD")
	{
		const MyGrammarParseTree::MyTreeNode* yield_value_node = node->Find(MyGrammarParser::GetNode("?KW_YIELD_VALUE"), 0);
		const MyFunctionDef* source_function = meta.GetFunctions(this->ObjectStorage).front();
		if (source_function == nullptr) return MyCompileError::SyntaxError(L"Yield outside of function", this->ObjectStorage->GetCurrentTraceback());
		const MyTypeDef& return_type = source_function->GetReturnType();

		if (yield_value_node != nullptr && yield_value_node->FullyMatched && yield_value_node->Matched)
		{
			if (return_type.IsVoidType()) return MyCompileError::SyntaxError(L"Void function cannot yield value", this->ObjectStorage->GetCurrentTraceback());
			const BooleanResult<MyGeneralObject>& return_value = this->Compile(instructions, yield_value_node->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0), line_number, program_line, meta, nullptr, cond);
			if (!return_value) return return_value.GetError();
			const MyTypeDef& return_value_type = return_value.GetData().GetCalculatedType();
			if (!return_value_type.IsImplicitlyConvertibleTo(return_type, meta, this->ObjectStorage)) return CompileError::TypeCastError::ImplicitTypeCastError(return_value_type.ToString(), return_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
		}
		else if (!return_type.IsVoidType()) return MyCompileError::SyntaxError(L"Non-void function must yield value", this->ObjectStorage->GetCurrentTraceback());

		std::cerr << "Implement linker 'yield'\n";
		return { { } };
	}
	else if (node_name == "?KW_TYPEDEF")
	{
		const MyGrammarParseTree::MyTreeNode* typename_node = node->Find(MyGrammarParser::GetNode("?TYPENAME"), 0);
		const BooleanResult<MyTypeDef>& type_result = MyTypeDef::CreateFromNode(typename_node, meta.SetVariable("typedef", L""), this->ObjectStorage);
		if (!type_result) return type_result.GetError();
		
		const MyGrammarParseTree::MyTreeNode* typename_alias = node->Find(MyGrammarParser::GetNode("IDENTIFIER"), 0);
		this->ObjectStorage->CreateTypeAlias(typename_alias->Tokens[0].Lexeme, type_result.GetData(), false);
		return { { } };
	}
	else if (node_name == "?KW_IF")
	{
		const MyGrammarParseTree::MyTreeNode* condition_node = node->Find(MyGrammarParser::GetNode("?SUB_EXPRESSION"), 0);
		const BooleanResult<MyGeneralObject>& condition_result = this->Compile(instructions, condition_node, line_number, program_line, meta, nullptr, cond);
		if (!condition_result) return condition_result.GetError();

		const MyGrammarParseTree::MyTreeNode* block_scope_node = node->Find(MyGrammarParser::GetNode("?BLOCK_SCOPE"), 0);
		const BooleanResult<MyGeneralObject>& block_scope_result = this->Compile(instructions, block_scope_node, line_number, program_line, meta.SetLoop(L"if"), nullptr, cond);
		if (!block_scope_result) return block_scope_result.GetError();

		for (const MyGrammarParseTree::MyTreeNode* elseif_child : node->FindAll(MyGrammarParser::GetNode("?ELSEIF"), 1))
		{
			if (!elseif_child->FullyMatched) continue;
			condition_node = elseif_child->Find(MyGrammarParser::GetNode("?SUB_EXPRESSION"), 0);
			const BooleanResult<MyGeneralObject>& elseif_condition_result = this->Compile(instructions, condition_node, line_number, program_line, meta, nullptr, cond);
			if (!elseif_condition_result) return elseif_condition_result.GetError();

			block_scope_node = elseif_child->Find(MyGrammarParser::GetNode("?BLOCK_SCOPE"), 0);
			const BooleanResult<MyGeneralObject>& elseif_block_scope_result = this->Compile(instructions, block_scope_node, line_number, program_line, meta.SetLoop(L"if"), nullptr, cond);
			if (!elseif_block_scope_result) return elseif_block_scope_result.GetError();
		}

		const MyGrammarParseTree::MyTreeNode* else_node = node->Find(MyGrammarParser::GetNode("?KW_ELSE"), 0);

		if (else_node->FullyMatched)
		{
			block_scope_node = else_node->Find(MyGrammarParser::GetNode("?BLOCK_SCOPE"), 0);
			const BooleanResult<MyGeneralObject>& elseif_block_scope_result = this->Compile(instructions, block_scope_node, line_number, program_line, meta.SetLoop(L"if"), nullptr, cond);
			if (!elseif_block_scope_result) return elseif_block_scope_result.GetError();
		}

		std::cerr << "Implement linker 'if'\n";
		return { { } };
	}
	else if (node_name == "?LOOP_WHILE" || node_name == "?LOOP_UNTIL")
	{
		const MyGrammarParseTree::MyTreeNode* condition_node = node->Find(MyGrammarParser::GetNode("?SUB_EXPRESSION"), 0);
		const BooleanResult<MyGeneralObject>& condition_result = this->Compile(instructions, condition_node, line_number, program_line, meta, nullptr, cond);
		if (!condition_result) return condition_result.GetError();

		const MyGrammarParseTree::MyTreeNode* block_scope_node = node->Find(MyGrammarParser::GetNode("?BLOCK_SCOPE"), 0);
		const BooleanResult<MyGeneralObject>& block_scope_result = this->Compile(instructions, block_scope_node, line_number, program_line, meta.SetLoop(L"while"), nullptr, cond);
		if (!block_scope_result) return block_scope_result.GetError();

		std::cerr << "Implement linker 'while/until'\n";
		return { { } };
	}
	else if (node_name == "?LOOP_DOWHILE" || node_name == "?LOOP_DOUNTIL")
	{
		const MyGrammarParseTree::MyTreeNode* condition_node = node->Find(MyGrammarParser::GetNode("?SUB_EXPRESSION"), 0);
		const BooleanResult<MyGeneralObject>& condition_result = this->Compile(instructions, condition_node, line_number, program_line, meta, nullptr, cond);
		if (!condition_result) return condition_result.GetError();
		
		const MyGrammarParseTree::MyTreeNode* block_scope_node = node->Find(MyGrammarParser::GetNode("?BLOCK_SCOPE"), 0);
		const BooleanResult<MyGeneralObject>& block_scope_result = this->Compile(instructions, block_scope_node, line_number, program_line, meta.SetLoop(L"do-while"), nullptr, cond);
		if (!block_scope_result) return block_scope_result.GetError();

		std::cerr << "Implement linker 'do while/do until'\n";
		return { { } };
	}
	else if (node_name == "?LOOP_FOR")
	{
		const MyGrammarParseTree::MyTreeNode* for_target_node = node->Find(MyGrammarParser::GetNode("?FOR_TARGET"), 0);
		const MyGrammarParseTree::MyTreeNode* for_target_child = for_target_node->GetLongestSuccessfullBranch()[1];
		
		const BooleanResult<MyGeneralObject>& for_target_result = this->Compile(instructions, for_target_child, line_number, program_line, meta, nullptr, cond);
		if (!for_target_result) return for_target_result.GetError();
		
		const BooleanResult<MyGeneralObject>& comparer_result = this->Compile(instructions, node->Find(MyGrammarParser::GetNode("?FOR_COMPARER"), 0)->Children[0], line_number, program_line, meta, nullptr, cond);
		if (!comparer_result) return comparer_result.GetError();
		
		const BooleanResult<MyGeneralObject>& iterator_result = this->Compile(instructions, node->Find(MyGrammarParser::GetNode("?FOR_ITERATOR"), 0)->Children[0], line_number, program_line, meta, nullptr, cond);
		if (!iterator_result) return iterator_result.GetError();
		
		// Add storage scope start
		const MyGrammarParseTree::MyTreeNode* block_scope_node = node->Find(MyGrammarParser::GetNode("?BLOCK_SCOPE"), 0);
		const BooleanResult<MyGeneralObject>& block_scope_result = this->Compile(instructions, block_scope_node, line_number, program_line, meta.SetLoop(L"for"), nullptr, cond);
		if (!block_scope_result) return block_scope_result.GetError();
		// Add storage scope end
		std::cerr << "Implement linker 'for'\n";
		return { {} };
	}

	// Expression nodes
	else if (node_name == "?EXPRESSION")
	{
		const MyGrammarParseTree::MyTreeNode* expression_body = node->Find(MyGrammarParser::GetNode("?EXPRESSION_BODY"), 0);
		const MyGrammarParseTree::MyTreeNode* expression_extras = node->Find(MyGrammarParser::GetNode("?EXPRESSION_EXTRAS"), 0);
		
		for (const MyGrammarParseTree::MyTreeNode* expression_extra : expression_extras->FindAll(MyGrammarParser::GetNode("?EXPRESSION_EXTRA"), 0))
		{
			const BooleanResult<MyGeneralObject>& expression_body_result = this->Compile(instructions, expression_body, line_number, program_line, meta, target, cond);
			if (!expression_extra->Matched || expression_extra->Match == 0) return expression_body_result;
			else if (!expression_body_result) return expression_body_result.GetError();
			expression_extra = Stream(expression_extra->Children).Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched && child->Matched; }).FirstOrDefault(nullptr);
			const std::string& extra_node_name = expression_extra->Master->GetName();

			if (extra_node_name == "?ATTRIBUTE_GET_CHAIN")
			{
				MyGeneralObject base = expression_body_result.GetData();
				MyTypeDef&& base_type = base.GetCalculatedType();
				const MyGrammarParseTree::MyTreeNode* chain_node = expression_extra->Find(MyGrammarParser::GetNode("?_ATTRIBUTE_GET_CHAIN"), 0);
				std::vector<std::vector<std::wstring>> name_stack({ {*base.GetCalculatedNames().begin()} });
				bool last_is_static;

				for (size_t i = 0; i < chain_node->Children.size(); i += 2)
				{
					const MyGrammarParseTree::MyTreeNode* attr_operator_node = chain_node->Children[i];
					const std::wstring& attr_operator = attr_operator_node->Tokens[0].Lexeme;
					last_is_static = attr_operator == L"::";

					const MyGrammarParseTree::MyTreeNode* identifier = chain_node->Children[i + 1];
					if (!identifier->FullyMatched) break;
					const std::vector<std::wstring>& attr_name = Stream(identifier->Tokens).Transform([](const MyToken& token) { return token.Lexeme; }).Collect<std::vector<std::wstring>>();
					const std::wstring& attr_stack = STRING::join(L"::", name_stack.begin(), name_stack.end());
					name_stack.push_back(attr_name);

					const BooleanResult<MyObjectStorage::MyAttributeInfo>& attribute_result = (last_is_static) ? this->ObjectStorage->GetStaticAttributeFromObject(base, attr_name) : this->ObjectStorage->GetAttributeFromObject(base, attr_name);
					if (!attribute_result) return attribute_result.GetError();
					const MyObjectStorage::MyAttributeInfo& attribute = attribute_result.GetData();
					base = attribute.Base;
					base_type = attribute.BaseType;
					MyAccessQualifiers attr_access = attribute.BaseAccess;
					const MyLayerScope* attr_scope = attribute.BaseLayer;

					if (!this->ObjectStorage->CanLayerAccess(this->ObjectStorage->GetTopLayerScope(), *attr_scope, attr_access.GetGetterAccess()))
						return MyCompileError::AccessException(L"Cannot access " + MyAccessQualifiers::ToString(attr_access.GetGetterAccess()) + L" attribute [ " + attr_stack + L"::" + STRING::join(L" ", attr_name.begin(), attr_name.end()) + L" ] from this scope", this->ObjectStorage->GetCurrentTraceback());
				}

				const MyGrammarParseTree::MyTreeNode* attribute_node = expression_extra->Find(MyGrammarParser::GetNode("?ATTRIBUTE"), 0);
				const MyGrammarParseTree::MyTreeNode* matching_child = Stream(attribute_node->Children).Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched && child->Matched; }).FirstOrDefault(nullptr);
				const std::string& attribute_node_type = matching_child->Master->GetName();
				const std::vector<std::wstring>& attr_name = Stream(matching_child->Tokens).Transform([](const MyToken& token) { return token.Lexeme; }).Collect<std::vector<std::wstring>>();
				const std::wstring& attr_header = STRING::join(L" ", attr_name.begin(), attr_name.end());
				const std::wstring& attr_stack = STRING::join(L"::", name_stack.begin(), name_stack.end());

				std::vector<MyFunctionDef*> functions;
				std::vector<std::vector<MyGenericConstraint>> constraints;
				const BooleanResult<MyObjectStorage::MyAttributeInfo>& attribute_result = (last_is_static) ? this->ObjectStorage->GetStaticAttributeFromObject(base, attr_name, &functions, &constraints) : this->ObjectStorage->GetAttributeFromObject(base, attr_name, &functions, &constraints);
				if (!attribute_result) return attribute_result.GetError();
				const MyObjectStorage::MyAttributeInfo& attribute = attribute_result.GetData();
				const MyTypeDef& attr_type = attribute.BaseType;
				MyAccessQualifiers attr_access = attribute.BaseAccess;
				const MyLayerScope* attr_scope = attribute.BaseLayer;

				if (!this->ObjectStorage->CanLayerAccess(this->ObjectStorage->GetTopLayerScope(), *attr_scope, attr_access.GetGetterAccess()))
					return MyCompileError::AccessException(L"Cannot access " + MyAccessQualifiers::ToString(attr_access.GetGetterAccess()) + L" attribute [ " + attr_stack + L"::" + attr_header + L" ] from this scope", this->ObjectStorage->GetCurrentTraceback());

				if (attribute_node_type == "?ATTRIBUTE_OPERATOR")
				{
					std::cout << functions.size() << '\n';
					throw std::runtime_error("Not Implemented");
				}
				else if (attribute_node_type == "?ATTRIBUTE_CALL")
				{
					MyClassDef* attr_type_cls = attr_type.GetClassDef();

					if (!attr_type.IsFunctionType() && attr_type_cls == nullptr) return MyCompileError::AttributeException(L"Object of type [ " + attr_type.ToString() + L" ] is not callable", this->ObjectStorage->GetCurrentTraceback());
					else if (!attr_type.IsFunctionType())
					{
						const MyClassDef::MyBoundAttribute* bound_attribute = attr_type_cls->GetAttribute(attr_header);
						if (!bound_attribute->IsFunction()) return MyCompileError::AttributeException(L"Object of type [ " + attr_type.ToString() + L" ] is not callable", this->ObjectStorage->GetCurrentTraceback());
						functions = bound_attribute->GetFunctions();
					}

					const MyGrammarParseTree::MyTreeNode* arguments_node = matching_child->Find(MyGrammarParser::GetNode("?ARGUMENT_LIST"));
					const BooleanResult<MyCallableArguments>& attr_arguments_result = this->CreateCallableArgumentsFromNode(instructions, arguments_node, line_number, program_line, meta, cond);
					if (!attr_arguments_result) return attr_arguments_result.GetError();
					const MyCallableArguments& attr_arguments = attr_arguments_result.GetData();
					std::vector<MyFunctionDef*> strict, matched;
					MyFunctionDef* target = nullptr;
					const MyLayerScope& layer = this->ObjectStorage->GetTopLayerScope();
					celestial_function_priority_t smallest_matched_priority = -1;

					for (size_t i = 0; i < functions.size(); ++i)
					{
						MyFunctionDef* function = functions.at(i);
						const MyCallableParameters& params = function->GetParameters();
						bool constraint_matched = true;

						for (const MyGenericConstraint& constraint : constraints.at(i))
						{
							if (!this->EvaluateGenericConstraint(constraint, &layer, function, {}))
							{
								constraint_matched = false;
								break;
							}
						}

						bool is_strict;
						if (!constraint_matched || !params.CanBeCalledWithArguments(attr_arguments, meta, this->ObjectStorage, &is_strict)) continue;
						else if (is_strict) strict.push_back(function);
						else
						{
							matched.push_back(function);
							smallest_matched_priority = min(smallest_matched_priority, function->GetPriority());
						}
					}

					if (strict.size() == 1) target = strict.front();
					else if (strict.size() > 0) return MyCompileError::CorruptError(L"Multiple strict matches found for function [ " + attr_header + L" ]", this->ObjectStorage->GetCurrentTraceback());
					else if (matched.size() > 0)
					{
						const std::vector<MyFunctionDef*>::iterator& end = std::remove_if(matched.begin(), matched.end(), [smallest_matched_priority](const MyFunctionDef* function) { return function->GetPriority() != smallest_matched_priority; });
						if (end != matched.end()) matched.erase(end);
						if (matched.size() > 1) return MyCompileError::AmbiguousError(L"Multiple matches found for function [ " + attr_header + L" ]", this->ObjectStorage->GetCurrentTraceback());
						else target = matched.front();
					}
					else return MyCompileError::AttributeException(L"No matching functions found to call - [ " + attr_header + L" ]", this->ObjectStorage->GetCurrentTraceback());

					const BooleanResult<MyCallableArguments>& converted_arguments_result = target->GetParameters().ToConvertedCallableArguments(instructions, cond, target->GetFunctionName(), attr_arguments, meta, this->ObjectStorage, nullptr);
					if (!converted_arguments_result) return converted_arguments_result.GetError();
					return target->Call(instructions, converted_arguments_result.GetData(), this->ObjectStorage);
				}
				else if (attribute_node_type == "?ATTRIBUTE_SUBSCRIPT")
				{
					throw std::runtime_error("Not Implemented");
				}
				else if (attribute_node_type == "IDENTIFIER")
				{
					//return MyCompileError::AttributeException(L"Object of type [ " + object_type.ToString() + L" ] has multiple attributes with literal ID [ " + attribute_name + L" ]", this->ObjectStorage->GetCurrentTraceback());
					return attribute.Base;
				}

				throw std::runtime_error("You shouldn't be here");
			}
			else if (extra_node_name == "?FUNCTION_CALL")
			{
				const MyGeneralObject& function_object = expression_body_result.GetData();
				const std::wstring function_name = *function_object.GetCalculatedNames().begin();
				std::vector<MyFunctionDef*> functions, strict, matched;
				std::map<const MyFunctionDef*, size_t> matched_parameters_count;

				if (function_object.IsFunction()) functions = function_object.GetFunctions();
				else if (function_object.IsVariable())
				{
					throw std::runtime_error("Not implemented");
				}

				const MyGrammarParseTree::MyTreeNode* template_arguments_node = expression_extra->Find(MyGrammarParser::GetNode("?TEMPLATE_ARGUMENTS"), 0);
				std::vector<MyGeneralObject> template_arguments;

				if (template_arguments_node->FullyMatched && template_arguments_node->Matched > 0)
				{
					const std::vector<const MyGrammarParseTree::MyTreeNode*>& nodes = template_arguments_node->FindAll(MyGrammarParser::GetNode("?TEMPLATE_ARGUMENT"), 1);

					for (size_t i = 0; i < nodes.size(); ++i)
					{
						const MyGrammarParseTree::MyTreeNode* child = nodes.at(i);
						if (!child->FullyMatched) continue;
						const std::vector<MyGrammarParseTree::MyTreeNode*>& matching_children = Stream(child->Children).Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched > 0 && child->Matched; }).Collect();
						bool matched = false;

						for (const MyGrammarParseTree::MyTreeNode* matching_child : matching_children)
						{
							const BooleanResult<MyGeneralObject>& template_argument_result = this->Compile(instructions, matching_child, line_number, program_line, meta, nullptr, cond);
							if (!template_argument_result) continue;
							const MyGeneralObject& template_argument = template_argument_result.GetData();

							if (template_argument.IsVariable())
							{
								MyStoredObject* variable = template_argument.GetVariable();
								if (!variable->IsCompiletimeConstant()) continue;
								template_arguments.push_back(variable->GetCompiletimeConstant().value());
								matched = true;
								break;
							}
							else if (!template_argument.IsPrimitiveConstant() && !template_argument.IsClass() && !template_argument.IsType()) continue;

							template_arguments.push_back(template_argument);
							matched = true;
							break;
						}

						if (!matched) return MyCompileError::ArgumentError(L"Template argument at index [ " + std::to_wstring(i) + L" ] is not a class-type or compile-time constant", this->ObjectStorage->GetCurrentTraceback());
					}
				}

				const MyGrammarParseTree::MyTreeNode* arguments_node = expression_extra->Find(MyGrammarParser::GetNode("?ARGUMENT_LIST"), 0);
				const BooleanResult<MyCallableArguments>& attr_arguments_result = this->CreateCallableArgumentsFromNode(instructions, arguments_node, line_number, program_line, meta, cond);
				if (!attr_arguments_result) return attr_arguments_result.GetError();
				const MyCallableArguments& attr_arguments = attr_arguments_result.GetData();
				MyFunctionDef* target = nullptr;
				const MyLayerScope& layer = this->ObjectStorage->GetTopLayerScope();
				celestial_function_priority_t smallest_matched_priority = -1;
				size_t largest_matched_count = 0;

				for (size_t i = 0; i < functions.size(); ++i)
				{
					MyFunctionDef* function = functions.at(i);
					const MyCallableParameters& params = function->GetParameters();
					bool constraint_matched = true;
					bool template_matched = true;
					const std::vector<MyGenericType>& template_types = function->GetFunctionTemplateTypes();
					std::map<std::wstring, MyGeneralObject> template_arguments_map;
					if (template_arguments.size() > template_types.size()) continue;

					for (size_t i = 0; i < template_types.size(); ++i)
					{
						const MyGenericType& template_type = template_types.at(i);
						const MyGeneralObject& template_argument = (i < template_arguments.size()) ? template_arguments.at(i) : template_type.GetDefaultValue();

						if (template_argument.IsEmpty() || !template_argument.GetCalculatedType().IsImplicitlyConvertibleTo(template_type.GetGenericType(), meta, this->ObjectStorage))
						{
							template_matched = false;
							break;
						}

						template_arguments_map[template_type.GetGenericName()] = template_argument;
					}

					if (!template_matched) continue;

					for (const MyGenericConstraint& constraint : function->GetFunctionConstraints())
					{
						if (!this->EvaluateGenericConstraint(constraint, &layer, function, template_arguments_map))
						{
							constraint_matched = false;
							break;
						}
					}

					bool is_strict;
					size_t successfull;

					if (!constraint_matched || !params.CanBeCalledWithArguments(attr_arguments, meta, this->ObjectStorage, &is_strict, &successfull)) continue;
					else if (is_strict) strict.push_back(function);
					else
					{
						matched.push_back(function);
						smallest_matched_priority = min(smallest_matched_priority, function->GetPriority());
						matched_parameters_count[function] = successfull;
						largest_matched_count = max(largest_matched_count, successfull);
						std::wcout << function->GetParameters().ToString() << ' ' << successfull << '\n';
					}
				}

				if (strict.size() == 1) target = strict.front();
				else if (strict.size() > 0) return MyCompileError::CorruptError(L"Multiple strict matches found for function [ " + function_name + L" ]", this->ObjectStorage->GetCurrentTraceback());
				else if (matched.size() > 0)
				{
					const std::vector<MyFunctionDef*>::iterator& end = std::remove_if(matched.begin(), matched.end(), [&](const MyFunctionDef* function) { return function->GetPriority() != smallest_matched_priority || matched_parameters_count.at(function) != largest_matched_count; });
					if (end != matched.end()) matched.erase(end);
					if (matched.size() > 1) return MyCompileError::AmbiguousError(L"Multiple matches found for function [ " + function_name + L" ]", this->ObjectStorage->GetCurrentTraceback());
					else target = matched.front();
				}
				else return MyCompileError::ObjectNotFoundError(L"No matching functions found to call - [ " + function_name + L" ]", this->ObjectStorage->GetCurrentTraceback());

				const BooleanResult<MyCallableArguments>& converted_arguments_result = target->GetParameters().ToConvertedCallableArguments(instructions, cond, target->GetFunctionName(), attr_arguments, meta, this->ObjectStorage, nullptr);
				if (!converted_arguments_result) return converted_arguments_result.GetError();
				return target->Call(instructions, converted_arguments_result.GetData(), this->ObjectStorage);
			}
			else if (extra_node_name == "?OPERATOR_SUBSCRIPT")
			{
				const MyGrammarParseTree::MyTreeNode* array_size_node = expression_extra->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0);
				const BooleanResult<MyGeneralObject>& array_size_result = this->Compile(instructions, array_size_node, line_number, program_line, meta, nullptr, cond);
				if (!array_size_result) return array_size_result.GetError();
				const MyGeneralObject& array_size_object = array_size_result.GetData();
				if (!array_size_object.IsStorable()) return MyCompileError::TypeException(L"Array index must be a storable value", this->ObjectStorage->GetCurrentTraceback());
				MyStoredObject* array_size_variable = this->ObjectStorage->CreateTemporary(MyTypeDef::CreatePrimitive(this->ObjectStorage, MyTypeDef::MyPrimitiveType::LONG, { MyTypeQualifiers::Qualifiers::UNSIGNED }).GetData(), { MyAccessQualifiers::Qualifiers::PUBLIC, MyAccessQualifiers::Qualifiers::PUBLIC }, cond, instructions);
				const BooleanResult<MyGeneralObject>& array_assign_result = array_size_variable->ImplicitAssignFrom(instructions, cond, array_size_object, meta, this->ObjectStorage);
				if (!array_assign_result) return array_assign_result.GetError();

				const MyGeneralObject& array = expression_body_result.GetData();
				const MyTypeDef& array_type = array.GetCalculatedType();
				const MyClassDef* array_cls = array_type.GetClassDef();

				const MyGrammarParseTree::MyTreeNode* subscript_set_node = expression_extra->Find(MyGrammarParser::GetNode("?OPERATOR_SUBSCRIPT_SET"), 0);
				bool is_set = subscript_set_node->FullyMatched && subscript_set_node->Match > 0;

				if (is_set && array_type.IsArray())
				{
					const MyGrammarParseTree::MyTreeNode* element_value_node = subscript_set_node->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0);
					const BooleanResult<MyGeneralObject>& element_value_result = this->Compile(instructions, element_value_node, line_number, program_line, meta, nullptr, cond);
					if (!element_value_result) return element_value_result.GetError();
					const MyGeneralObject& element_value = element_value_result.GetData();

					if (array_type.IsArray())
					{
						const MyTypeDef& array_base = array_type.GetArrayBase();
						MyStoredObject* value = this->ObjectStorage->CreateTemporary(array_base, { MyAccessQualifiers::Qualifiers::PUBLIC, MyAccessQualifiers::Qualifiers::PUBLIC }, cond, instructions);
						const BooleanResult<MyGeneralObject>& value_assign_result = value->ImplicitAssignFrom(instructions, cond, element_value, meta, this->ObjectStorage);
						if (!value_assign_result) return value_assign_result.GetError();
						//MyBytecodeEncoder::EncodeARRS(instructions, cond, array.GetVariable(), value, array_size_variable, array_base.GetSize());
						return { value };
					}
					else if (array_cls != nullptr)
					{
						for (const MyFunctionDef* operator_func : array_cls->GetOperators())
						{
							if (operator_func->GetFunctionName() == L"operator[]")
							{

							}
							else if (operator_func->GetFunctionName() == L"operator[<")
							{

							}
						}
					}
				}
				else if (!is_set && array_type.IsArray())
				{
					const MyTypeDef& array_base = array_type.GetArrayBase();
					MyStoredObject* element = this->ObjectStorage->CreateTemporary(array_base, { MyAccessQualifiers::Qualifiers::PUBLIC, MyAccessQualifiers::Qualifiers::PUBLIC }, cond, instructions);
					//MyBytecodeEncoder::EncodeARRG(instructions, cond, array.GetVariable(), element, array_size_variable, array_base.GetSize());
					return { element };
				}
				else if (!is_set && array_cls != nullptr)
				{
					for (const MyFunctionDef* operator_func : array_cls->GetOperators())
					{
						if (operator_func->GetFunctionName() == L"operator[]")
						{

						}
						else if (operator_func->GetFunctionName() == L"operator[>")
						{

						}
					}
				}
				
				return MyCompileError::TypeException(L"Object of type [ " + array_type.ToString() + L" ] cannot be indexed", this->ObjectStorage->GetCurrentTraceback());

			}
			else std::cout << "EXPRESSION: " << extra_node_name << '\n';
		}
	}
	else if (node_name == "?EXPRESSION_BODY")
	{
		const MyGrammarParseTree::MyTreeNode* expression_body = Stream(node->Children).Filter([](const MyGrammarParseTree::MyTreeNode* child) { return child->FullyMatched && child->Matched; }).FirstOrDefault(nullptr);
		if (expression_body == nullptr) throw std::runtime_error("Grammar tree token was NULL");
		const std::string& body_node_name = expression_body->Master->GetName();
		
		if (body_node_name == "?SUB_EXPRESSION")
		{
			const MyGrammarParseTree::MyTreeNode* sub_expression = expression_body->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0);
			return this->Compile(instructions, sub_expression, line_number, program_line, meta, target, cond);
		}
		if (body_node_name == "?SUB_NEW")
		{
			const MyGrammarParseTree::MyTreeNode* typename_node = expression_body->Find(MyGrammarParser::GetNode("?TYPENAME"), 0);
			const BooleanResult<MyTypeDef>& type_def_result = MyTypeDef::CreateFromNode(typename_node, meta, this->ObjectStorage);
			if (!type_def_result) return type_def_result.GetError();
			MyTypeDef type_def = type_def_result.GetData();

			MyCallableArguments arguments;
			const MyGrammarParseTree::MyTreeNode* arguments_node = expression_body->Find(MyGrammarParser::GetNode("?OPTIONAL_ARGUMENT_LIST"), 0);
			
			if (arguments_node->FullyMatched && arguments_node->Matched > 0)
			{
				const BooleanResult<MyCallableArguments>& attr_arguments_result = this->CreateCallableArgumentsFromNode(instructions, arguments_node->Find(MyGrammarParser::GetNode("?ARGUMENT_LIST"), 0), line_number, program_line, meta, cond);
				if (!attr_arguments_result) return attr_arguments_result.GetError();
				arguments = attr_arguments_result.GetData();
			}

			const MyGrammarParseTree::MyTreeNode* array_alloc_node = expression_body->Find(MyGrammarParser::GetNode("?ALLOC_BRACKETS"), 0);
			bool is_array = array_alloc_node->FullyMatched && array_alloc_node->Matched > 0;

			if (is_array)
			{
				const MyGrammarParseTree::MyTreeNode* array_size_node = array_alloc_node->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0);
				const BooleanResult<MyGeneralObject>& array_size_result = this->Compile(instructions, array_size_node, line_number, program_line, meta, nullptr, cond);
				if (!array_size_result) return array_size_result.GetError();
				const MyGeneralObject& array_size_object = array_size_result.GetData();
				if (!array_size_object.IsPrimitiveConstant() || !MyTypeDef::IsIntegral(array_size_object.GetCalculatedType().GetPrimitiveType())) return MyCompileError::TypeException(L"Array size must be an unsigned integer value", this->ObjectStorage->GetCurrentTraceback());
				uint64_t array_size = array_size_object.GetPrimitiveConstant().GetAs<uint64_t>();
				type_def = type_def.CreatePointer();
			}
			else
			{
				//MyStoredObject* variable = this->ObjectStorage->Store()
			}

			std::cout << -1 << '\n';
			return MyCompileError::NotImplementedException(L"New objects not implemented", this->ObjectStorage->GetCurrentTraceback());
		}
		else if (body_node_name == "IDENTIFIER")
		{
			const std::wstring& name = expression_body->Tokens.front().Lexeme;
			MyTypeDef::MyPrimitiveType primitive_type = MyTypeDef::Parse(name);
			if (primitive_type != MyTypeDef::MyPrimitiveType::NONE) return MyTypeDef::CreatePrimitive(this->ObjectStorage, primitive_type, 0).AsResult<MyGeneralObject>();
			const MyGeneralObject& object = this->ObjectStorage->GetObjectByName(name);
			if (object.IsEmpty()) return CompileError::ObjectNotFoundError::ObjectNotFoundError(name, this->ObjectStorage->GetCurrentTraceback());
			return { object };
		}
		else if (body_node_name == "?LITERAL" || body_node_name == "?INTEGRAL_LITERAL")
		{
			const MyGrammarParseTree::MyTreeNode* child;
			BooleanResult<MyPrimitiveConstant> primitive_constant = MyCompileError::Success();
			
			if ((child = expression_body->Find(MyGrammarParser::GetNode("BOOLEAN_LITERAL_TRUE"))) != nullptr && child->FullyMatched)
				primitive_constant = MyPrimitiveConstant::CreateBool(this->ObjectStorage, true);
			else if ((child = expression_body->Find(MyGrammarParser::GetNode("BOOLEAN_LITERAL_FALSE"))) != nullptr && child->FullyMatched)
				primitive_constant = MyPrimitiveConstant::CreateBool(this->ObjectStorage, false);
			else if ((child = expression_body->Find(MyGrammarParser::GetNode("NULL_LITERAL_NULL"))) != nullptr && child->FullyMatched)
				primitive_constant = MyPrimitiveConstant::CreateInt(this->ObjectStorage, 0, MyTypeQualifiers::Qualifiers::UNSIGNED);
			else if ((child = expression_body->Find(MyGrammarParser::GetNode("NULL_LITERAL_NULLPTR"))) != nullptr && child->FullyMatched)
				primitive_constant = MyPrimitiveConstant::CreateBool(this->ObjectStorage, 0, MyTypeQualifiers::Qualifiers::UNSIGNED);

			else if ((child = expression_body->Find(MyGrammarParser::GetNode("INTEGER2_LITERAL"))) != nullptr && child->FullyMatched)
			{
				uint64_t result = 0;
				std::wstring converter;
				const std::wstring& value = child->Tokens.front().Lexeme.substr(2);

				for (wchar_t chr : value)
				{
					if (!converter.empty() || !std::isxdigit(chr)) converter.push_back(chr);
					else if (chr != L'0' && chr != L'1') return MyCompileError::SyntaxError(L"Invalid character [ " + std::wstring(1, chr) + L" ] in base 2 integer literal", this->ObjectStorage->GetCurrentTraceback());
					else result = result << 1 | (chr == L'1');
				}

				const BooleanResult<MyTypeDef>& type_result = MyTypeDef::CreateFromLiteralConverter(converter, MyTypeDef::MyPrimitiveType::INT, this->ObjectStorage);
				if (!type_result) return type_result.GetError();
				const MyTypeDef& type_def = type_result.GetData();

				switch (type_def.GetPrimitiveType())
				{
					case MyTypeDef::MyPrimitiveType::FLOAT:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<float>(result), type_def.GetTypeQualifiers());
						break;
					case MyTypeDef::MyPrimitiveType::DOUBLE:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<double>(result), type_def.GetTypeQualifiers());
						break;
					case MyTypeDef::MyPrimitiveType::QUADRUPLE:
						primitive_constant = MyCompileError::CorruptError(L"Quadruple (float-128) is not implemented", this->ObjectStorage->GetCurrentTraceback());
						break;
					default:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), result, type_def.GetTypeQualifiers());
						break;
				}
			}
			else if ((child = expression_body->Find(MyGrammarParser::GetNode("INTEGER8_LITERAL"))) != nullptr && child->FullyMatched)
			{
				uint64_t result = 0;
				std::wstring converter;
				const std::wstring& value = child->Tokens.front().Lexeme.substr(2);
				std::set<wchar_t> digits({ L'0', L'1', L'2', L'3', L'4', L'5', L'6', L'7' });

				for (wchar_t chr : value)
				{
					const std::set<wchar_t>::iterator& iter = digits.find(chr);
					if (!converter.empty() || iter == digits.end()) converter.push_back(chr);
					else result = result * 8 + std::distance(digits.begin(), iter);
				}

				const BooleanResult<MyTypeDef>& type_result = MyTypeDef::CreateFromLiteralConverter(converter, MyTypeDef::MyPrimitiveType::INT, this->ObjectStorage);
				if (!type_result) return type_result.GetError();
				const MyTypeDef& type_def = type_result.GetData();

				switch (type_def.GetPrimitiveType())
				{
					case MyTypeDef::MyPrimitiveType::FLOAT:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<float>(result), type_def.GetTypeQualifiers());
						break;
					case MyTypeDef::MyPrimitiveType::DOUBLE:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<double>(result), type_def.GetTypeQualifiers());
						break;
					case MyTypeDef::MyPrimitiveType::QUADRUPLE:
						primitive_constant = MyCompileError::CorruptError(L"Quadruple (float-128) is not implemented", this->ObjectStorage->GetCurrentTraceback());
						//return MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<float>(result), type_def.GetTypeQualifiers()).AsResult<MyGeneralObject>();
						break;
					default:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), result, type_def.GetTypeQualifiers());
				}
			}
			else if ((child = expression_body->Find(MyGrammarParser::GetNode("INTEGER10_LITERAL"))) != nullptr && child->FullyMatched)
			{
				uint64_t result = 0;
				std::wstring converter;
				const std::wstring& value = child->Tokens.front().Lexeme;
				std::set<wchar_t> digits({ L'0', L'1', L'2', L'3', L'4', L'5', L'6', L'7', L'8', L'9' });

				for (wchar_t chr : value)
				{
					const std::set<wchar_t>::iterator& iter = digits.find(chr);
					if (!converter.empty() || iter == digits.end()) converter.push_back(chr);
					else result = result * 10 + std::distance(digits.begin(), iter);
				}

				const BooleanResult<MyTypeDef>& type_result = MyTypeDef::CreateFromLiteralConverter(converter, MyTypeDef::MyPrimitiveType::INT, this->ObjectStorage);
				if (!type_result) return type_result.GetError();
				const MyTypeDef& type_def = type_result.GetData();

				switch (type_def.GetPrimitiveType())
				{
					case MyTypeDef::MyPrimitiveType::FLOAT:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<float>(result), type_def.GetTypeQualifiers());
						break;
					case MyTypeDef::MyPrimitiveType::DOUBLE:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<double>(result), type_def.GetTypeQualifiers());
						break;
					case MyTypeDef::MyPrimitiveType::QUADRUPLE:
						primitive_constant = MyCompileError::CorruptError(L"Quadruple (float-128) is not implemented", this->ObjectStorage->GetCurrentTraceback());
						//return MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<float>(result), type_def.GetTypeQualifiers()).AsResult<MyGeneralObject>();
						break;
					default:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), result, type_def.GetTypeQualifiers());
				}
			}
			else if ((child = expression_body->Find(MyGrammarParser::GetNode("INTEGER16_LITERAL"))) != nullptr && child->FullyMatched)
			{
				uint64_t result = 0;
				std::wstring converter;
				const std::wstring& value = child->Tokens.front().Lexeme.substr(2);
				std::set<wchar_t> digits({ L'0', L'1', L'2', L'3', L'4', L'5', L'6', L'7', L'8', L'9', L'A', L'B', L'C', L'D', L'E', L'F' });

				for (wchar_t chr : value)
				{
					chr = std::towupper(chr);
					const std::set<wchar_t>::iterator& iter = digits.find(chr);
					if (!converter.empty() || iter == digits.end()) converter.push_back(chr);
					else result = result * 16 + std::distance(digits.begin(), iter);
				}

				const BooleanResult<MyTypeDef>& type_result = MyTypeDef::CreateFromLiteralConverter(converter, MyTypeDef::MyPrimitiveType::INT, this->ObjectStorage);
				if (!type_result) return type_result.GetError();
				const MyTypeDef& type_def = type_result.GetData();

				switch (type_def.GetPrimitiveType())
				{
					case MyTypeDef::MyPrimitiveType::FLOAT:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<float>(result), type_def.GetTypeQualifiers());
						break;
					case MyTypeDef::MyPrimitiveType::DOUBLE:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<double>(result), type_def.GetTypeQualifiers());
						break;
					case MyTypeDef::MyPrimitiveType::QUADRUPLE:
						primitive_constant = MyCompileError::CorruptError(L"Quadruple (float-128) is not implemented", this->ObjectStorage->GetCurrentTraceback());
						//return MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<float>(result), type_def.GetTypeQualifiers()).AsResult<MyGeneralObject>();
						break;
					default:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), result, type_def.GetTypeQualifiers());
				}
			}
			else if ((child = expression_body->Find(MyGrammarParser::GetNode("FLOAT_LITERAL"))) != nullptr && child->FullyMatched)
			{
				int64_t base_whole_i = 0;
				uint64_t base_part_i = 0;
				int64_t exp_whole_i = 0;
				uint64_t exp_part_i = 0;
				const auto& [base_whole, base_part, exp_whole, exp_part, converter] = Lexer::ParseFloatingPointValue(child->Tokens.front().Lexeme);
				std::set<wchar_t> digits({ L'0', L'1', L'2', L'3', L'4', L'5', L'6', L'7', L'8', L'9' });

				for (size_t i = 0; i < base_whole.size(); ++i)
				{
					wchar_t chr = base_whole[i];
					const std::set<wchar_t>::iterator& iter = digits.find(chr);
					if (i == 0 && chr == L'-') continue;
					else if (iter == digits.end()) return MyCompileError::SyntaxError(L"Invalid character [ " + std::wstring(1, chr) + L" ] in base 10 floating-point literal", this->ObjectStorage->GetCurrentTraceback());
					else base_whole_i = base_whole_i * 10 + std::distance(digits.begin(), iter);
				}

				for (wchar_t chr : base_part)
				{
					const std::set<wchar_t>::iterator& iter = digits.find(chr);
					if (iter == digits.end()) return MyCompileError::SyntaxError(L"Invalid character [ " + std::wstring(1, chr) + L" ] in base 10 floating-point literal", this->ObjectStorage->GetCurrentTraceback());
					else base_part_i = base_part_i * 10 + std::distance(digits.begin(), iter);
				}

				for (size_t i = 0; i < exp_whole.size(); ++i)
				{
					wchar_t chr = exp_whole[i];
					const std::set<wchar_t>::iterator& iter = digits.find(chr);
					if (i == 0 && chr == L'-') continue;
					else if (iter == digits.end()) return MyCompileError::SyntaxError(L"Invalid character [ " + std::wstring(1, chr) + L" ] in base 10 floating-point literal", this->ObjectStorage->GetCurrentTraceback());
					else exp_whole_i = exp_whole_i * 10 + std::distance(digits.begin(), iter);
				}

				for (wchar_t chr : exp_part)
				{
					const std::set<wchar_t>::iterator& iter = digits.find(chr);
					if (iter == digits.end()) return MyCompileError::SyntaxError(L"Invalid character [ " + std::wstring(1, chr) + L" ] in base 10 floating-point literal", this->ObjectStorage->GetCurrentTraceback());
					else exp_part_i = exp_part_i * 10 + std::distance(digits.begin(), iter);
				}

				double base = base_whole_i + (base_part_i / pow(10, base_part.length()));
				double exp = exp_whole_i + (exp_part_i / pow(10, exp_part.length()));
				double result = pow(base, exp);
				const BooleanResult<MyTypeDef>& type_result = MyTypeDef::CreateFromLiteralConverter(converter, MyTypeDef::MyPrimitiveType::DOUBLE, this->ObjectStorage);
				if (!type_result) return type_result.GetError();
				const MyTypeDef& type_def = type_result.GetData();

				switch (type_def.GetPrimitiveType())
				{
					case MyTypeDef::MyPrimitiveType::FLOAT:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<float>(result), type_def.GetTypeQualifiers());
						break;
					case MyTypeDef::MyPrimitiveType::DOUBLE:
						primitive_constant = MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<double>(result), type_def.GetTypeQualifiers());
						break;
					case MyTypeDef::MyPrimitiveType::QUADRUPLE:
						primitive_constant = MyCompileError::CorruptError(L"Quadruple (float-128) is not implemented", this->ObjectStorage->GetCurrentTraceback());
						//return MyPrimitiveConstant::CreateFromPrimitive(this->ObjectStorage, type_def.GetPrimitiveType(), static_cast<float>(result), type_def.GetTypeQualifiers()).AsResult<MyGeneralObject>();
						break;
					default:
						throw std::runtime_error("You shouldn't be here");
				}
			}
			else if ((child = expression_body->Find(MyGrammarParser::GetNode("CHAR_LITERAL"))) != nullptr && child->FullyMatched)
			{
				const std::wstring& lexeme = child->Tokens.front().Lexeme;
				size_t size = lexeme.size();
				if (size > 3) return MyCompileError::SyntaxError(L"Character literal must be at most one character in length", this->ObjectStorage->GetCurrentTraceback());
				char value = (size == 2) ? 0 : lexeme[1];
				primitive_constant = MyPrimitiveConstant::CreateChar(this->ObjectStorage, value);
			}
			else if ((child = expression_body->Find(MyGrammarParser::GetNode("STRING_LITERAL"))) != nullptr && child->FullyMatched)
			{
				return MyCompileError::NotImplementedException(L"Strings not yet implemented", this->ObjectStorage->GetCurrentTraceback());
			}
			else throw std::runtime_error("You shouldn't be here");
			
			MyPrimitiveConstant constant;
			if (!primitive_constant) return primitive_constant.GetError();
			else if (target == nullptr) return { primitive_constant.GetData() };
			else if (!(constant = primitive_constant.GetData()).GetType().IsImplicitlyConvertibleTo(target->GetType(), meta, this->ObjectStorage)) return { constant };
			else return target->ImplicitAssignFrom(instructions, cond, constant, meta, this->ObjectStorage);
		}
		else if (body_node_name == "?OPERATOR_CALL")
		{
			return MyCompileError::NotImplementedException(L"Operator calls not yet implemented", this->ObjectStorage->GetCurrentTraceback());
		}
		else if (body_node_name == "?PREFIX_OPERATOR")
		{
			const std::wstring& kw_operator = expression_body->Find(MyGrammarParser::GetNode("OPERATOR"), 0)->Tokens[0].Lexeme;
			const MyGrammarParseTree::MyTreeNode* sub_expression = expression_body->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0);
			const BooleanResult<MyGeneralObject>& sub_expression_result = this->Compile(instructions, sub_expression, line_number, program_line, meta, target, cond);
			if (!sub_expression_result) return sub_expression_result.GetError();
			
			if (kw_operator == L"&")
			{
				const MyGeneralObject& object = sub_expression_result.GetData();
				if (!object.IsStorable()) return MyCompileError::TypeException(L"Cannot get address of non-storable type [ " + object.GetCalculatedType().ToString() + L" ]", this->ObjectStorage->GetCurrentTraceback());
				else if (!object.IsVariable()) return MyCompileError::TypeException(L"Cannot get address of temporary value", this->ObjectStorage->GetCurrentTraceback());
				const MyTypeDef& pointer_type = object.GetVariable()->GetType().CreatePointer();

				if (target != nullptr && pointer_type.IsSameType(target->GetType()))
				{
					MyBytecodeEncoder::CreatePointer(instructions, cond, target, object.GetVariable());
					return { target };
				}
				else if (target != nullptr && pointer_type.IsImplicitlyConvertibleTo(target->GetType(), meta, this->ObjectStorage))
				{
					MyStoredObject* pointer = this->ObjectStorage->CreateTemporary(pointer_type, {}, cond, instructions);
					MyBytecodeEncoder::CreatePointer(instructions, cond, pointer, object.GetVariable());
					return target->ImplicitAssignFrom(instructions, cond, pointer, meta, this->ObjectStorage);
				}
				else
				{
					MyStoredObject* pointer = this->ObjectStorage->CreateTemporary(pointer_type, {}, cond, instructions);
					MyBytecodeEncoder::CreatePointer(instructions, cond, pointer, object.GetVariable());
					return { pointer };
				}
			}
			else return MyCompileError::NotImplementedException(L"Prefix operator [ " + kw_operator + L" ] not yet implemented", this->ObjectStorage->GetCurrentTraceback());
		}
		else if (body_node_name == "?STATIC_CAST")
		{
			const BooleanResult<MyTypeDef>& typedef_result = MyTypeDef::CreateFromNode(expression_body->Find(MyGrammarParser::GetNode("?TYPENAME"), 0), meta, this->ObjectStorage);
			if (!typedef_result) return typedef_result.GetError();
			const MyTypeDef cast_target_type = typedef_result.GetData();

			const BooleanResult<MyGeneralObject>& cast_source_result = this->Compile(instructions, expression_body->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0), line_number, program_line, meta, nullptr, cond);
			if (!cast_source_result) return cast_source_result.GetError();
			const MyGeneralObject& cast_source = cast_source_result.GetData();
			const MyTypeDef& cast_source_type = cast_source.GetCalculatedType();

			if (cast_source_type.IsSameType(cast_target_type)) return cast_source;
			else if (cast_source.IsPrimitiveConstant())
			{
				const MyPrimitiveConstant& primitive = cast_source.GetPrimitiveConstant();
				const MyClassDef* target_class = cast_target_type.GetClassDef();
				MyEnumDef* enum_def = cast_target_type.GetEnumDef();

				if (enum_def == nullptr && cast_target_type.IsPrimitive()) return primitive.AsType(this->ObjectStorage, cast_target_type.GetPrimitiveType(), cast_target_type.GetTypeQualifiers()).AsResult<MyGeneralObject>();
				else if (cast_target_type.IsReference()) return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
				else if (target_class != nullptr && target != nullptr && target->GetType().GetClassDef() == target_class) return target->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
				else if (target_class != nullptr)
				{
					const std::unordered_set<MyTypeDef>& available_target_types = target_class->GetDefaultCastFromTypes(this->ObjectStorage);

					for (const MyTypeDef& available_type : available_target_types)
					{
						if (cast_source_type.IsImplicitlyConvertibleTo(available_type, meta, this->ObjectStorage))
						{
							MyStoredObject* cast = this->ObjectStorage->CreateTemporary(available_type, { MyAccessQualifiers::Qualifiers::PUBLIC, MyAccessQualifiers::Qualifiers::PRIVATE }, cond, instructions);
							return cast->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
						}
					}

					return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
				}
				else if (enum_def != nullptr && target != nullptr && target->GetType().GetEnumDef() == enum_def) return target->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
				else if (enum_def != nullptr) return { MyEnumConstant(primitive, enum_def) };
				else return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
			}
			else if (cast_source.IsEnumConstant())
			{
				const MyEnumConstant& primitive = cast_source.GetEnumConstant();
				const MyClassDef* target_class = cast_target_type.GetClassDef();
				MyEnumDef* enum_def = cast_target_type.GetEnumDef();

				if (cast_target_type.IsPrimitive()) return primitive.AsType(this->ObjectStorage, cast_target_type.GetPrimitiveType(), cast_target_type.GetTypeQualifiers()).AsResult<MyGeneralObject>();
				else if (cast_target_type.IsReference()) return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
				else if (target_class != nullptr && target != nullptr && target->GetType().GetClassDef() == target_class) return target->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
				else if (target_class != nullptr)
				{
					const std::unordered_set<MyTypeDef>& available_target_types = target_class->GetDefaultCastFromTypes(this->ObjectStorage);

					for (const MyTypeDef& available_type : available_target_types)
					{
						if (cast_source_type.IsImplicitlyConvertibleTo(available_type, meta, this->ObjectStorage))
						{
							MyStoredObject* cast = this->ObjectStorage->CreateTemporary(available_type, { MyAccessQualifiers::Qualifiers::PUBLIC, MyAccessQualifiers::Qualifiers::PRIVATE }, cond, instructions);
							return cast->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
						}
					}

					return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
				}
				else if (enum_def != nullptr && target != nullptr && target->GetType().GetEnumDef() == enum_def) return target->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
				else if (enum_def != nullptr) return { MyEnumConstant(primitive, enum_def) };
				else return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
			}
			else if (cast_source.IsVariable())
			{
				MyStoredObject* stored_object = cast_source.GetVariable();
				const MyClassDef* target_class = cast_target_type.GetClassDef();
				MyEnumDef* enum_def = cast_target_type.GetEnumDef();

				if (target != nullptr && ((target->GetType().IsPrimitive() && cast_target_type.IsPrimitive()) || (target->GetType().IsPointer() && cast_target_type.IsPointer())))
				{
					MyBytecodeEncoder::CopyVariable(instructions, cond, target, stored_object);
					return { target };
				}

				MyStoredObject* cast_target = (target != nullptr && target->GetType().IsSameType(cast_target_type)) ? target : this->ObjectStorage->CreateTemporary(cast_target_type, { MyAccessQualifiers::Qualifiers::PUBLIC, MyAccessQualifiers::Qualifiers::PRIVATE }, cond, instructions);
				return cast_target->ExplicitAssignFrom(instructions, cond, stored_object, meta, this->ObjectStorage);
			}
			else if (cast_source.IsFunction())
			{
				throw std::runtime_error("Not implemented");
			}
			else return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
		}
		else if (body_node_name == "?REINTERPRET_CAST")
		{
			const BooleanResult<MyTypeDef>& typedef_result = MyTypeDef::CreateFromNode(expression_body->Find(MyGrammarParser::GetNode("?TYPENAME"), 0), meta, this->ObjectStorage);
			if (!typedef_result) return typedef_result.GetError();
			const MyTypeDef cast_target_type = typedef_result.GetData();

			const BooleanResult<MyGeneralObject>& cast_source_result = this->Compile(instructions, expression_body->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0), line_number, program_line, meta, nullptr, cond);
			if (!cast_source_result) return cast_source_result.GetError();
			const MyGeneralObject& cast_source = cast_source_result.GetData();
			const MyTypeDef& cast_source_type = cast_source.GetCalculatedType();
			
			if (cast_source_type.IsSameType(cast_target_type)) return cast_source;
			else if (cast_source.IsPrimitiveConstant())
			{
				const MyPrimitiveConstant& primitive = cast_source.GetPrimitiveConstant();
				const MyClassDef* target_class = cast_target_type.GetClassDef();
				MyEnumDef* enum_def = cast_target_type.GetEnumDef();
				
				if (enum_def == nullptr && cast_target_type.IsPrimitive()) return primitive.AsType(this->ObjectStorage, cast_target_type.GetPrimitiveType(), cast_target_type.GetTypeQualifiers()).AsResult<MyGeneralObject>();
				else if (cast_target_type.IsPointer() && target != nullptr && cast_target_type.IsExplicitlyConvertibleTo(target->GetType(), meta, this->ObjectStorage)) return target->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
				else if (cast_target_type.IsPointer())
				{
					MyStoredObject* variable = this->ObjectStorage->CreateTemporary(cast_target_type, {}, cond, instructions);
					MyBytecodeEncoder::SetVariable(instructions, cond, variable, primitive);
					return { variable };
				}
				else if (cast_target_type.IsReference()) return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
				else if (target_class != nullptr && target != nullptr && target->GetType().GetClassDef() == target_class) return target->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
				else if (target_class != nullptr)
				{
					const std::unordered_set<MyTypeDef>& available_target_types = target_class->GetDefaultCastFromTypes(this->ObjectStorage);

					for (const MyTypeDef& available_type : available_target_types)
					{
						if (cast_source_type.IsImplicitlyConvertibleTo(available_type, meta, this->ObjectStorage))
						{
							MyStoredObject* cast = this->ObjectStorage->CreateTemporary(available_type, { MyAccessQualifiers::Qualifiers::PUBLIC, MyAccessQualifiers::Qualifiers::PRIVATE }, cond, instructions);
							return cast->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
						}
					}

					return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
				}
				else if (enum_def != nullptr && target != nullptr && target->GetType().GetEnumDef() == enum_def) return target->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
				else if (enum_def != nullptr) return { MyEnumConstant(primitive, enum_def) };
				else return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
			}
			else if (cast_source.IsEnumConstant())
			{
				const MyEnumConstant& primitive = cast_source.GetEnumConstant();
				const MyClassDef* target_class = cast_target_type.GetClassDef();
				MyEnumDef* enum_def = cast_target_type.GetEnumDef();

				if (cast_target_type.IsPrimitive() || cast_target_type.IsPointer()) return primitive.AsType(this->ObjectStorage, cast_target_type.GetPrimitiveType(), cast_target_type.GetTypeQualifiers()).AsResult<MyGeneralObject>();
				else if (cast_target_type.IsReference()) return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
				else if (target_class != nullptr && target != nullptr && target->GetType().GetClassDef() == target_class) return target->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
				else if (target_class != nullptr)
				{
					const std::unordered_set<MyTypeDef>& available_target_types = target_class->GetDefaultCastFromTypes(this->ObjectStorage);

					for (const MyTypeDef& available_type : available_target_types)
					{
						if (cast_source_type.IsImplicitlyConvertibleTo(available_type, meta, this->ObjectStorage))
						{
							MyStoredObject* cast = this->ObjectStorage->CreateTemporary(available_type, { MyAccessQualifiers::Qualifiers::PUBLIC, MyAccessQualifiers::Qualifiers::PRIVATE }, cond, instructions);
							return cast->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
						}
					}

					return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
				}
				else if (enum_def != nullptr && target != nullptr && target->GetType().GetEnumDef() == enum_def) return target->ExplicitAssignFrom(instructions, cond, primitive, meta, this->ObjectStorage);
				else if (enum_def != nullptr) return { MyEnumConstant(primitive, enum_def) };
				else return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
			}
			else if (cast_source.IsVariable())
			{
				MyStoredObject* stored_object = cast_source.GetVariable();
				const MyClassDef* target_class = cast_target_type.GetClassDef();
				MyEnumDef* enum_def = cast_target_type.GetEnumDef();

				if (target != nullptr && (target->GetType().IsPrimitive() || target->GetType().IsPointer()) && (cast_target_type.IsPrimitive() || cast_target_type.IsPointer()))
				{
					MyBytecodeEncoder::CopyVariable(instructions, cond, target, stored_object);
					return { target };
				}

				MyStoredObject* cast_target = (target != nullptr && target->GetType().IsSameType(cast_target_type)) ? target : this->ObjectStorage->CreateTemporary(cast_target_type, { MyAccessQualifiers::Qualifiers::PUBLIC, MyAccessQualifiers::Qualifiers::PRIVATE }, cond, instructions);
				return cast_target->ExplicitAssignFrom(instructions, cond, stored_object, meta, this->ObjectStorage);
			}
			else if (cast_source.IsFunction())
			{
				throw std::runtime_error("Not implemented");
			}
			else return CompileError::TypeCastError::CastError(cast_source_type.ToString(), cast_target_type.ToString(), this->ObjectStorage->GetCurrentTraceback());
		}
		else if (body_node_name == "?DYNAMIC_CAST")
		{
			const BooleanResult<MyTypeDef>& typedef_result = MyTypeDef::CreateFromNode(expression_body->Find(MyGrammarParser::GetNode("?TYPENAME"), 0), meta, this->ObjectStorage);
			if (!typedef_result) return typedef_result.GetError();
			const MyTypeDef cast_target_type = typedef_result.GetData();
			const MyClassDef* target_class = cast_target_type.GetClassDef();
			if (target_class == nullptr) return MyCompileError::TypeException(L"Dynamic cast target type [ " + cast_target_type.ToString() + L" ] is not a class type", this->ObjectStorage->GetCurrentTraceback());

			const BooleanResult<MyGeneralObject>& cast_source_result = this->Compile(instructions, expression_body->Find(MyGrammarParser::GetNode("?EXPRESSION"), 0), line_number, program_line, meta, nullptr, cond);
			if (!cast_source_result) return cast_source_result.GetError();
			const MyGeneralObject& cast_source = cast_source_result.GetData();
			const MyTypeDef& cast_source_type = cast_source.GetCalculatedType();
			const MyClassDef* source_class = cast_source_type.GetClassDef();
			if (source_class == nullptr) return MyCompileError::TypeException(L"Dynamic cast source type [ " + cast_source_type.ToString() + L" ] is not a class type", this->ObjectStorage->GetCurrentTraceback());
			
			const MyClassDef* target_variable_class;

			if (target_class == source_class) return cast_source_result;
			else if (target != nullptr && (target_variable_class = target->GetType().GetClassDef()) != nullptr && target_variable_class->IsBaseClassOf(source_class, meta, this->ObjectStorage))
			{
				target->ExplicitAssignFrom(instructions, cond, cast_source, meta, this->ObjectStorage);
				return { target };
			}
			else
			{
				MyStoredObject* cast_target = this->ObjectStorage->CreateTemporary(cast_target_type, { MyAccessQualifiers::Qualifiers::PUBLIC, MyAccessQualifiers::Qualifiers::PRIVATE }, cond, instructions);
				return cast_target->ExplicitAssignFrom(instructions, cond, cast_source.GetVariable(), meta, this->ObjectStorage);
			}
		}
		else std::cout << "EXPRESSION_BODY: " << body_node_name << '\n';
	}
	else return MyCompileError::Success();
}