#pragma once

#include <filesystem>
#include <map>
#include <vector>
#include <stack>

#include "Grammar.h"
#include "Storage/ObjectStorage.h"
#include "CompileError.h"
#include "Util/MetaData.h"
#include "Objects/ModuleObject.h"
#include "../Linktime/RoutingTable.h"

class MyCompiler
{
private:
	MyObjectStorage* ObjectStorage = nullptr;
	std::filesystem::path Filepath;
	std::wstring ModuleName;
	std::unordered_map<std::filesystem::path, MyModuleObject>* Modules = nullptr;
	std::stack<std::filesystem::path>* ModuleStack = nullptr;

	static std::set<std::wstring> ParseIdentifierNode(const MyGrammarParseTree::MyTreeNode* node, bool* is_multi = nullptr, bool* is_reference = nullptr);

	bool EvaluateGenericConstraint(const MyGenericConstraint& constraint, const MyLayerScope* layer, const MyGeneralObject& src, const std::map<std::wstring, MyGeneralObject>& template_arguments_map);

	MyCompileError CompileWrapper(celestial_instruction_stack& instructions, const std::vector<std::pair<std::wstring, std::string>>& lexeme_tokens, const MyGrammarParser::MyGrammarResult& grammar_result);

	BooleanResult<MyGeneralObject> Compile(celestial_instruction_stack& instructions, const MyGrammarParseTree::MyTreeNode* node, size_t line_number, const std::wstring& program_line, const MyMetaData& meta, MyStoredObject* target = nullptr, ConditionFlags cond = ConditionFlags::ALWAYS);

	BooleanResult<MyCallableArguments> CreateCallableArgumentsFromNode(celestial_instruction_stack& instructions, const MyGrammarParseTree::MyTreeNode* node, size_t line_number, const std::wstring& program_line, const MyMetaData& meta, ConditionFlags cond);

	MyCompiler(const std::filesystem::path& filepath, const std::wstring& module_name, MyCompiler& source);
public:
	MyCompiler(const std::filesystem::path& filepath);
	~MyCompiler() noexcept;

	MyCompileError Compile(celestial_instruction_stack& instructions, MyRoutingTable* routing_table);
};