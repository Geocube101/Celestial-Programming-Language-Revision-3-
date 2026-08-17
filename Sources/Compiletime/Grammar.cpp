#include "../../Headers/Compiletime/Grammar.h"

#include <iostream>
#include <stack>
#include <string>
#include <queue>

#include "../../Headers/Utility/StandardUtil.h"
#include "../../Headers/Utility/Stream.h"

#define GRAMMAR_DBUG

/* MyToken */
MyToken::MyToken(const std::wstring& lexeme, const std::string& token) : Lexeme(lexeme), Token(token) {}

bool MyToken::operator== (const MyToken& other) const
{
	return (this->Token.empty() || other.Token.empty() || this->Token == other.Token) && (this->Lexeme.empty() || other.Lexeme.empty() || this->Lexeme == other.Lexeme);
}

std::wostream& operator<< (std::wostream& os, const MyToken& token)
{
	os << "TOKEN<" << std::wstring(token.Token.begin(), token.Token.end()) << ", " << token.Lexeme << ">";
	return os;
}

/* MyGrammarNode */
MyGrammarNode::MyGrammarNode(const std::string& name, bool required, int8_t priority) : Name(name), Required(required), Priority(priority) {}

void MyGrammarNode::GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes) const
{
	std::unordered_set<const MyGrammarNode*> mapped;
	this->GetTerminals(nodes, mapped);
}

void MyGrammarNode::GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes) const
{
	std::unordered_set<const MyGrammarNode*> mapped;
	this->GetFirstTerminals(nodes, mapped);
}

void MyGrammarNode::GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, size_t index) const
{
	std::unordered_set<const MyGrammarNode*> mapped;
	this->GetNthTerminals(nodes, mapped, index);
}

void MyGrammarNode::GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const {}

void MyGrammarNode::GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const {}

void MyGrammarNode::GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const {}

bool MyGrammarNode::IsRequired() const
{
	return this->Required;
}

int8_t MyGrammarNode::GetPriority() const
{
	return this->Priority;
}

MyGrammarParseTree::MyTreeNode* MyGrammarNode::Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const
{
	return nullptr;
}

const std::string& MyGrammarNode::GetName() const
{
	return this->Name;
}

const MyGrammarNode* MyGrammarNode::FirstNode() const
{
	return nullptr;
}

/* MyTerminalGrammarNode */
MyTerminalGrammarNode::MyTerminalGrammarNode(const std::string& name, const std::wstring& lexeme, const std::string& token, bool required, int8_t priority) : MyGrammarNode(name, required, priority), Value(lexeme, token) {}

void MyTerminalGrammarNode::GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const
{
	nodes.insert(this);
}

void MyTerminalGrammarNode::GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const
{
	nodes.insert(this);
}

void MyTerminalGrammarNode::GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const
{
	if (index > 0) return;
	nodes.insert(this);
	mapped.insert(this);
}

MyGrammarParseTree::MyTreeNode* MyTerminalGrammarNode::Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const
{
	MyGrammarNode::Match(tokens, offset, path, parent, stack);
	bool result = tokens.size() > offset && tokens.at(offset) == this->Value;
	bool matched = result || !this->Required;
	return path->AddNode(parent, this)->Finalize(matched, matched, result || !this->Required, { tokens.begin(), tokens.begin() + result });
}

const MyToken& MyTerminalGrammarNode::GetToken() const
{
	return this->Value;
}

/* MySingleGrammarNode */
MySingleGrammarNode::MySingleGrammarNode(const std::string& name, const std::string& node, bool required, int8_t priority) : MyGrammarNode(name, required, priority), Node(node) {}

void MySingleGrammarNode::GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const
{
	const MyGrammarNode* child = MyGrammarParser::GetNode(this->Node);
	if (!mapped.contains(child)) child->GetTerminals(nodes, mapped);
}

void MySingleGrammarNode::GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const
{
	const MyGrammarNode* child = MyGrammarParser::GetNode(this->Node);
	if (!mapped.contains(child)) child->GetFirstTerminals(nodes, mapped);
}

void MySingleGrammarNode::GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const
{
	const MyGrammarNode* child = MyGrammarParser::GetNode(this->Node);
	if (mapped.contains(child)) return;
	child->GetNthTerminals(nodes, mapped, index);
	mapped.insert(this);
}

MyGrammarParseTree::MyTreeNode* MySingleGrammarNode::Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const
{
	MyGrammarNode::Match(tokens, offset, path, parent, stack);
	const MyGrammarNode* node = MyGrammarParser::GetNode(this->Node);
	MyGrammarParseTree::MyTreeNode* this_node = path->AddNode(parent, this);
	stack.push_back(this);
	const auto [matched, match] = node->Match(tokens, offset, path, this_node, stack)->Results();
	stack.pop_back();
	return this_node->Finalize(matched || !this->Required, matched, match, {tokens.begin(), tokens.begin() + match});
}

const MyGrammarNode* MySingleGrammarNode::FirstNode() const
{
	return MyGrammarParser::GetNode(this->Node);
}

/* MyRepeatedGrammarNode */
MyRepeatedGrammarNode::MyRepeatedGrammarNode(const std::string& name, const std::string& node, size_t least_match_count, int8_t priority) : MyGrammarNode(name, least_match_count > 0, priority), Node(node), LeastMatchCount(least_match_count) {}

void MyRepeatedGrammarNode::GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const
{
	const MyGrammarNode* child = MyGrammarParser::GetNode(this->Node);
	if (!mapped.contains(child)) child->GetTerminals(nodes, mapped);
}

void MyRepeatedGrammarNode::GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const
{
	const MyGrammarNode* child = MyGrammarParser::GetNode(this->Node);
	if (!mapped.contains(child)) child->GetFirstTerminals(nodes, mapped);
}

void MyRepeatedGrammarNode::GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const
{
	const MyGrammarNode* child = MyGrammarParser::GetNode(this->Node);
	if (!mapped.contains(child)) child->GetFirstTerminals(nodes, mapped);
}

MyGrammarParseTree::MyTreeNode* MyRepeatedGrammarNode::Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const
{
	MyGrammarNode::Match(tokens, offset, path, parent, stack);
	const MyGrammarNode* node = MyGrammarParser::GetNode(this->Node);
	size_t count = offset;
	size_t match_count = 0;
	MyGrammarParseTree::MyTreeNode* this_node = path->AddNode(parent, this);
	stack.push_back(this);

	do
	{
		const auto& [matched, match] = node->Match({tokens.begin() + count, tokens.end()}, 0, path, this_node, stack)->Results();
		if (!matched || match == 0) break;
		++match_count;
		count += match;
	} while (count < tokens.size());

	count -= offset;
	stack.pop_back();
	return this_node->Finalize(!this->Required || match_count >= this->LeastMatchCount, match_count >= this->LeastMatchCount, count, {tokens.begin(), tokens.begin() + count});
}

const MyGrammarNode* MyRepeatedGrammarNode::FirstNode() const
{
	return MyGrammarParser::GetNode(this->Node);
}

/* MyDelimitedGrammarNode */
MyDelimitedGrammarNode::MyDelimitedGrammarNode(const std::string& name, const std::string& node, const std::string& delimiter, size_t least_match_count, int8_t priority) : MyGrammarNode(name, least_match_count > 0, priority), Node(node), Delimiter(delimiter), LeastMatchCount(least_match_count) {}

void MyDelimitedGrammarNode::GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const
{
	const MyGrammarNode* child = MyGrammarParser::GetNode(this->Node);
	if (!mapped.contains(child)) child->GetTerminals(nodes, mapped);
}

void MyDelimitedGrammarNode::GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const
{
	const MyGrammarNode* child = MyGrammarParser::GetNode(this->Node);
	if (!mapped.contains(child)) child->GetFirstTerminals(nodes, mapped);
}

void MyDelimitedGrammarNode::GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const
{
	const MyGrammarNode* child = MyGrammarParser::GetNode(this->Node);
	if (!mapped.contains(child)) child->GetFirstTerminals(nodes, mapped);
}

MyGrammarParseTree::MyTreeNode* MyDelimitedGrammarNode::Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const
{
	MyGrammarNode::Match(tokens, offset, path, parent, stack);
	const MyGrammarNode* node = MyGrammarParser::GetNode(this->Node);
	const MyGrammarNode* delimiter = MyGrammarParser::GetNode(this->Delimiter);
	MyGrammarParseTree::MyTreeNode* delimiter_last_matched = nullptr;
	size_t count = offset;
	size_t match_count = 0;
	size_t last_delimiter_match = 0;
	MyGrammarParseTree::MyTreeNode* this_node = path->AddNode(parent, this);
	stack.push_back(this);

	do
	{
		auto [matched, match] = node->Match({ tokens.begin() + count, tokens.end() }, 0, path, this_node, stack)->Results();
		match_count += matched;
		if (!matched || match == 0) break;
		count += match;
		delimiter_last_matched = nullptr;
		MyGrammarParseTree::MyTreeNode* delimiter_node = delimiter->Match({ tokens.begin() + count, tokens.end() }, 0, path, this_node, stack);
		std::tie(matched, match) = delimiter_node->Results();
		if (!matched) break;
		count += match;
		last_delimiter_match = match;
		delimiter_last_matched = delimiter_node;
	} while (count < tokens.size());

	count -= offset;
	stack.pop_back();

	if (delimiter_last_matched != nullptr)
	{
		delimiter_last_matched->FullyMatched = false,
		count -= last_delimiter_match;
	}

	return this_node->Finalize(!this->Required || match_count >= this->LeastMatchCount, match_count >= this->LeastMatchCount, count, {tokens.begin(), tokens.begin() + count});
}

const MyGrammarNode* MyDelimitedGrammarNode::FirstNode() const
{
	return MyGrammarParser::GetNode(this->Node);
}

/* MyCompoundGrammarNode */
MyCompoundGrammarNode::MyCompoundGrammarNode(const std::string& name, const std::vector<std::string>& nodes, bool required, int8_t priority) : MyGrammarNode(name, required, priority), Nodes(nodes) {}

void MyCompoundGrammarNode::GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const
{
	if (mapped.contains(this)) return;
	mapped.insert(this);
	for (const std::string& node_name : this->Nodes) MyGrammarParser::GetNode(node_name)->GetTerminals(nodes, mapped);
}

void MyCompoundGrammarNode::GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const
{
	if (mapped.contains(this) || this->Nodes.empty()) return;
	mapped.insert(this);
	MyGrammarParser::GetNode(this->Nodes.front())->GetTerminals(nodes, mapped);
}

void MyCompoundGrammarNode::GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const
{
	if (mapped.contains(this)) return;
	MyGrammarParser::GetNode(this->Nodes.at(index))->GetNthTerminals(nodes, mapped, index);
	mapped.insert(this);
}

const MyGrammarNode* MyCompoundGrammarNode::FirstNode() const
{
	return (this->Nodes.empty()) ? nullptr : MyGrammarParser::GetNode(this->Nodes.front());
}

const std::vector<const MyGrammarNode*> MyCompoundGrammarNode::GetChildren() const
{
	std::vector<const MyGrammarNode*> children;
	for (const std::string& node_name : this->Nodes) children.push_back(MyGrammarParser::GetNode(node_name));
	return children;
}

/* MyBranchGrammarNode */
MyBranchGrammarNode::MyBranchGrammarNode(const std::string& name, const std::vector<std::string>& nodes, bool required, int8_t priority) : MyCompoundGrammarNode(name, nodes, required, priority) {}

void MyBranchGrammarNode::GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const
{
	if (mapped.contains(this)) return;
	mapped.insert(this);
	for (const std::string& node_name : this->Nodes) MyGrammarParser::GetNode(node_name)->GetFirstTerminals(nodes, mapped);
}

MyGrammarParseTree::MyTreeNode* MyBranchGrammarNode::Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const
{
	MyGrammarNode::Match(tokens, offset, path, parent, stack);
	if (tokens.empty()) return path->AddNode(parent, this)->Finalize(!this->Required, false, 0, tokens);
	MyTerminalGrammarNode const* single;
	std::vector<const MyTerminalGrammarNode*> singles;
	std::vector<const MyGrammarNode*> nodes;
	bool recursed = false;
	size_t longest = 0;
	int8_t highest_priority = 0;
	MyGrammarParseTree subtree;
	MyGrammarParseTree::MyTreeNode* this_node = subtree.AddNode(nullptr, this);
	MyGrammarParseTree::MyTreeNode* longest_matching = nullptr;
	this_node->Parent = parent;
	stack.push_back(this);

	for (const std::string& node_name : this->Nodes)
	{
		MyGrammarNode* node = MyGrammarParser::GetNode(node_name);
		if (node == this || node->FirstNode() == this) throw std::runtime_error("Recursive parse on BranchGrammarNode not allowed");
		else if ((single = dynamic_cast<MyTerminalGrammarNode*>(node)) != nullptr) singles.push_back(single);
		else nodes.push_back(node);
	}

	for (const MyTerminalGrammarNode* node : singles)
	{
		MyGrammarParseTree::MyTreeNode* result = node->Match(tokens, offset, &subtree, this_node, stack);
		const auto& [matched, match] = result->Results();
		int8_t priority = node->GetPriority();
		if (!matched || match <= longest || priority < highest_priority) continue;
		longest = match;
		longest_matching = result;
		highest_priority = priority;
	}

	for (const MyGrammarNode* node : nodes)
	{
		MyGrammarParseTree::MyTreeNode* result = node->Match(tokens, offset, &subtree, this_node, stack);
		const auto& [matched, match] = result->Results();
		int8_t priority = node->GetPriority() - this->GetPriority();
		if (!matched || match <= longest || priority < highest_priority) continue;
		longest = match;
		longest_matching = result;
		highest_priority = priority;
	}
	
	if (longest > 0)
	{
		const std::vector<const MyGrammarParseTree::MyTreeNode*>& longest_terminal = subtree.GetLongestTerminalBranch();
		
		if (!longest_terminal.empty())
		{
			size_t _longest = 0;
			MyGrammarParseTree::MyTreeNode* _longest_matching;
			const MyGrammarParseTree::MyTreeNode* longest_terminal_first = longest_terminal[1];
			std::unordered_set<const MyGrammarNode*> terminal1;
			longest_terminal_first->Master->GetFirstTerminals(terminal1);

			if (_longest > 0)
			{
				longest += _longest;
				MyGrammarParseTree::MyTreeNode* new_parent = subtree.AddNode(_longest_matching, this);
				new_parent->Children.push_back(subtree.Clone(longest_terminal_first));
				new_parent->Finalize(true, true, longest, { tokens.begin(), tokens.begin() + longest });
				_longest_matching->Children.insert(_longest_matching->Children.begin(), new_parent);
				_longest_matching->Children.pop_back();
				subtree.Remove(&longest_terminal_first);
				for (MyGrammarParseTree::MyTreeNode* child : this_node->Children) if (child != _longest_matching) child->Matched = false;
				recursed = true;
			}
		}
	}
	
	if (!recursed)
	{
		for (MyGrammarParseTree::MyTreeNode* child : this_node->Children)
		{
			child->Matched = child->Matched && (!child->Master->IsRequired() || (longest > 0 && child->Match >= longest)) && child->Master->GetPriority() >= highest_priority;
		}
	}
	
	stack.pop_back();
	path->Append(parent, subtree);
	if (longest == 0) return this_node->Finalize(!this->Required, false, 0, {});
	return this_node->Finalize(true, true, longest, { tokens.begin(), tokens.begin() + longest });
}

void MyBranchGrammarNode::GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const
{
	for (const std::string& child : this->Nodes)
	{
		MyGrammarParser::GetNode(child)->GetNthTerminals(nodes, mapped, index);
	}
}

/* MySequencedGrammarNode */
MySequencedGrammarNode::MySequencedGrammarNode(const std::string& name, const std::vector<std::string>& nodes, bool required, bool match_all, size_t pair_check, int8_t priority) : MyCompoundGrammarNode(name, nodes, required, priority), MatchAll(match_all), PairCheck(pair_check) {}

MyGrammarParseTree::MyTreeNode* MySequencedGrammarNode::Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const
{
	MyGrammarNode::Match(tokens, offset, path, parent, stack);
	size_t count = offset;
	MyGrammarParseTree::MyTreeNode* this_node = path->AddNode(parent, this);
	std::vector<MyToken>::const_iterator token_end = tokens.end();
	stack.push_back(this);
	
	if (this->PairCheck > 0)
	{
		wchar_t opener = 0;
		std::map<wchar_t, wchar_t> pairs = {
						{ L'(', L')' },
						{ L'[', L']' },
						{ L'{', L'}' },
						{ L'<', L'>' },
		};
		std::stack<wchar_t> control_chars;

		for (std::vector<MyToken>::const_iterator iter = tokens.begin() + offset; iter != tokens.end(); ++iter)
		{
			const std::wstring& lexeme = iter->Lexeme;
			if (lexeme.size() != 1) continue;
			wchar_t cc = lexeme.front();

			if (opener == 0 && pairs.contains(cc))
			{
				opener = cc;
				control_chars.push(pairs.at(cc));
			}
			else if (opener == 0) continue;
			else if (pairs.contains(cc)) control_chars.push(pairs.at(cc));
			else if (cc == control_chars.top()) control_chars.pop();
			
			if (opener != 0 && control_chars.empty())
			{
				token_end = iter;
				break;
			}
		}
	}
	
	for (size_t i = offset; i < this->Nodes.size(); ++i)
	{
		const std::string& node_name = this->Nodes[i];
		const MyGrammarNode* node = MyGrammarParser::GetNode(node_name);
		const MyGrammarParseTree::MyTreeNode* matched_node = node->Match({ tokens.begin() + count, (this->Nodes.size() - i > this->PairCheck) ? token_end : tokens.end()}, 0, path, this_node, stack);
		auto [matched, match] = matched_node->Results();

		if (!matched && this->MatchAll)
		{
			return this_node->Finalize(!this->Required, false, 0, {});
		}
		else if (!matched)
		{
			count -= offset;
			return this_node->Finalize(!this->Required, false, count, {tokens.begin(), tokens.begin() + count});
		}
		
		count += match;
	}

	count -= offset;
	stack.pop_back();
	bool matched = count > 0 || !this->Required;
	return this_node->Finalize(matched, count > 0, count, { tokens.cbegin(), tokens.cbegin() + count });
}

/* MyGrammarParserTree::MyTreeNode */
MyGrammarParseTree::MyTreeNode::MyTreeNode(const MyGrammarNode* master, const MyTreeNode* parent) : Master(master), Parent(parent) {}
MyGrammarParseTree::MyTreeNode::MyTreeNode(const MyGrammarNode* master, const MyTreeNode* parent, bool matched, bool fully_matched, size_t match, const std::vector<MyToken>& tokens) : Master(master), Parent(parent), Matched(matched), FullyMatched(fully_matched), Match(match), Tokens(tokens) {}

void MyGrammarParseTree::MyTreeNode::Print(std::ostream& os, size_t indent) const
{
	if (!this->Matched && this->Match == 0) os << "\033[38;2;255;0;0m";
	else if (!this->Matched) os << "\033[38;5;214m";
	os << std::string(indent, '|') << this->Master->GetName() << ' ' << std::hex << reinterpret_cast<uintptr_t>(this) << std::dec << " MATCHED=" << this->Matched << ", MATCH=" << this->Match << ", FULLY_MATCHED=" << this->FullyMatched << "\033[0m\n";
	for (const MyGrammarParseTree::MyTreeNode* child : this->Children) child->Print(os, indent + 1);
}
void MyGrammarParseTree::MyTreeNode::Print(std::wostream& os, size_t indent) const
{
	if (!this->Matched && this->Match == 0) os << "\033[38;2;255;0;0m";
	else if (!this->Matched) os << "\033[38;5;214m";
	os << std::wstring(indent, '|') << this->Master->GetName().c_str() << ' ' << std::hex << reinterpret_cast<uintptr_t>(this) << std::dec << " MATCHED=" << this->Matched << ", MATCH=" << this->Match << ", FULLY_MATCHED=" << this->FullyMatched << ", FIRST_TOKEN=" << Stream(this->Tokens).FirstOrDefault(MyToken(L"", "")).Lexeme << '\n';
	for (const MyGrammarParseTree::MyTreeNode* child : this->Children) child->Print(os, indent + 1);
}
void MyGrammarParseTree::MyTreeNode::PrintSuccessfull(std::ostream& os, size_t indent) const
{
	if (!this->Matched) return;
	os << std::string(indent, '|') << this->Master->GetName() << ' ' << std::hex << reinterpret_cast<uintptr_t>(this) << std::dec << " MATCHED=" << this->Matched << ", MATCH=" << this->Match << ", FULLY_MATCHED=" << this->FullyMatched << '\n';
	for (const MyGrammarParseTree::MyTreeNode* child : this->Children) child->PrintSuccessfull(os, indent + 1);
}
void MyGrammarParseTree::MyTreeNode::PrintSuccessfull(std::wostream& os, size_t indent) const
{
	if (!this->Matched) return;
	const std::wstring& first = Stream(this->Tokens).FirstOrDefault(MyToken(L"", "")).Lexeme;
	os << std::wstring(indent, '|') << this->Master->GetName().c_str() << ' ' << std::hex << reinterpret_cast<uintptr_t>(this) << std::dec << " MATCHED=" << this->Matched << ", MATCH=" << this->Match << ", FULLY_MATCHED=" << this->FullyMatched << ", FIRST_TOKEN=" << ((first == L"\n") ? L"<NEWLINE>" : first) << '\n';
	for (const MyGrammarParseTree::MyTreeNode* child : this->Children) child->PrintSuccessfull(os, indent + 1);
}

void MyGrammarParseTree::MyTreeNode::Endpoints(std::vector<MyTreeNode*>& terminals)
{
	if (dynamic_cast<const MySingleGrammarNode*>(this->Master) != nullptr) terminals.push_back(this);
	else for (MyTreeNode* child : this->Children) child->Endpoints(terminals);
}

std::pair<bool, size_t> MyGrammarParseTree::MyTreeNode::Results() const
{
	return { this->Matched, this->Match };
}

const MyGrammarParseTree::MyTreeNode* MyGrammarParseTree::MyTreeNode::TopmostParent() const
{
	const MyGrammarParseTree::MyTreeNode* current = this;
	while (current != nullptr) current = current->Parent;
	return current;
}

const MyGrammarParseTree::MyTreeNode* MyGrammarParseTree::MyTreeNode::Find(const MyGrammarNode* grammar_node) const
{
	for (MyTreeNode* child : this->Children) if (child->Master == grammar_node) return child;
	
	for (MyTreeNode* child : this->Children)
	{
		const MyGrammarParseTree::MyTreeNode* found = child->Find(grammar_node);
		if (found != nullptr) return found;
	}

	return nullptr;
}
const MyGrammarParseTree::MyTreeNode* MyGrammarParseTree::MyTreeNode::Find(const MyGrammarNode* grammar_node, size_t depth) const
{
	for (MyTreeNode* child : this->Children) if (child->Master == grammar_node) return child;

	if (depth > 0)
	{
		for (MyTreeNode* child : this->Children)
		{
			const MyGrammarParseTree::MyTreeNode* found = child->Find(grammar_node, depth - 1);
			if (found != nullptr) return found;
		}
	}

	return nullptr;
}

std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::MyTreeNode::FindAll(const MyGrammarNode* grammar_node) const
{
	std::vector<const MyGrammarParseTree::MyTreeNode*> found;
	for (MyTreeNode* child : this->Children) if (child->Master == grammar_node) found.push_back(child);

	for (MyTreeNode* child : this->Children)
	{
		const std::vector<const MyGrammarParseTree::MyTreeNode*>& results = child->FindAll(grammar_node);
		found.insert(found.end(), results.begin(), results.end());
	}

	return found;
}
std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::MyTreeNode::FindAll(const MyGrammarNode* grammar_node, size_t depth) const
{
	std::vector<const MyGrammarParseTree::MyTreeNode*> found;
	for (MyTreeNode* child : this->Children) if (child->Master == grammar_node) found.push_back(child);

	if (depth > 0)
	{
		for (MyTreeNode* child : this->Children)
		{
			const std::vector<const MyGrammarParseTree::MyTreeNode*>& results = child->FindAll(grammar_node, depth - 1);
			found.insert(found.end(), results.begin(), results.end());
		}
	}

	return found;
}

std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::MyTreeNode::ParentStack() const
{
	std::vector<const MyTreeNode*> stack;
	const MyGrammarParseTree::MyTreeNode* current = this;

	while (current != nullptr)
	{
		stack.push_back(current);
		current = current->Parent;
	}

	return stack;
}

MyGrammarParseTree::MyTreeNode* MyGrammarParseTree::MyTreeNode::Finalize(bool matched, bool fully_matched, size_t match, const std::vector<MyToken>& tokens)
{
	this->Matched = matched;
	this->FullyMatched = fully_matched;
	this->Match = match;
	this->Tokens = tokens;
	return this;
}

std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::MyTreeNode::DeepestFullyMatchedNodes() const
{
	size_t depth;
	return this->DeepestFullyMatchedNodes(depth);
}
std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::MyTreeNode::GetLongestSuccessfullBranch() const
{
	size_t depth;
	return this->GetLongestSuccessfullBranch(depth);
}
std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::MyTreeNode::GetLongestTerminalBranch() const
{
	size_t depth;
	return this->GetLongestTerminalBranch(depth);
}

std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::MyTreeNode::DeepestFullyMatchedNodes(size_t& depth) const
{
	size_t deepest = depth;
	std::vector<const MyTreeNode*> matched;
	if (this->FullyMatched && this->Match > 0) matched.push_back(this);
	
	for (const MyTreeNode* child : this->Children)
	{
		size_t new_depth = depth + 1;
		const std::vector<const MyTreeNode*>& matched_deep_chilren = child->DeepestFullyMatchedNodes(new_depth);

		if (matched_deep_chilren.empty() || new_depth < deepest) continue;
		else if (new_depth == deepest) matched.insert(matched.end(), matched_deep_chilren.begin(), matched_deep_chilren.end());
		else
		{
			deepest = new_depth;
			matched = matched_deep_chilren;
		}
	}

	depth = deepest;
	return matched;
}
std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::MyTreeNode::GetLongestSuccessfullBranch(size_t& length) const
{
	if (!this->Matched) return {};
	const bool is_branch = dynamic_cast<const MyBranchGrammarNode*>(this->Master) != nullptr;
	std::vector<const MyGrammarParseTree::MyTreeNode*> longest_branch;
	size_t longest = 0;
	int8_t highest_priority = 0;

	for (MyTreeNode* node : this->Children)
	{
		int8_t priority = node->Master->GetPriority();
		if (node->Matched && priority > highest_priority) highest_priority = priority;
	}
	
	for (MyTreeNode* node : this->Children)
	{
		size_t sub_length = 0;
		int8_t priority = node->Master->GetPriority();
		const std::vector<const MyGrammarParseTree::MyTreeNode*>& branch = node->GetLongestSuccessfullBranch(sub_length);
		
		if (is_branch && priority == highest_priority && branch.size() > longest_branch.size())
		{
			longest_branch = branch;
			longest = sub_length;
		}
		else if (!is_branch)
		{
			longest_branch.insert(longest_branch.end(), branch.begin(), branch.end());
			longest += sub_length;
		}
	}

	longest_branch.insert(longest_branch.begin(), this);
	length = longest;
	return longest_branch;
}
std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::MyTreeNode::GetLongestTerminalBranch(size_t& length) const
{
	if (!this->Matched)
	{
		length = 0;
		return {};
	}

	const bool is_branch = dynamic_cast<const MyBranchGrammarNode*>(this->Master) != nullptr;
	const bool is_terminal = dynamic_cast<const MyTerminalGrammarNode*>(this->Master) != nullptr;
	std::vector<const MyGrammarParseTree::MyTreeNode*> longest_branch;
	size_t longest = 0;
	int8_t highest_priority = 0;

	for (MyTreeNode* node : this->Children)
	{
		int8_t priority = node->Master->GetPriority();
		if (node->Matched && priority > highest_priority) highest_priority = priority;
	}

	for (MyTreeNode* node : this->Children)
	{
		size_t sub_length = 0;
		int8_t priority = node->Master->GetPriority();
		const std::vector<const MyGrammarParseTree::MyTreeNode*>& branch = node->GetLongestTerminalBranch(sub_length);

		if (is_branch && sub_length > 0 && priority == highest_priority && branch.size() < longest_branch.size())
		{
			longest_branch = branch;
			longest = sub_length;
		}
		else if (!is_branch && sub_length > 0)
		{
			longest_branch.insert(longest_branch.end(), branch.begin(), branch.end());
			longest += sub_length;
		}
	}
	
	if (!is_terminal && longest == 0) return {};
	longest_branch.insert(longest_branch.begin(), this);
	length = (is_terminal) ? max(longest, 1) : longest;
	return longest_branch;
}

std::ostream& operator<< (std::ostream& os, const MyGrammarParseTree::MyTreeNode& node)
{
	if (!node.Matched && node.Match == 0) os << "\033[38;2;255;0;0m";
	else if (!node.Matched) os << "\033[38;5;214m";
	os << node.Master->GetName() << " MATCHED=" << node.Matched << " MATCH=" << node.Match << '\n';
	for (const MyGrammarParseTree::MyTreeNode* child : node.Children) child->Print(os, 1);
	os << "\033[0m";
	return os;
}

/* MyGrammarParseTree */
MyGrammarParseTree::MyGrammarParseTree() {}
MyGrammarParseTree::MyGrammarParseTree(MyGrammarParseTree&& src) noexcept : AllNodes(src.AllNodes), Root(src.Root)
{
	src.AllNodes.clear();
	src.Root = nullptr;
}

MyGrammarParseTree::~MyGrammarParseTree()
{
	this->Clear();
}

void MyGrammarParseTree::Append(MyTreeNode* parent, MyGrammarParseTree& tree)
{
	if (parent == nullptr && this->Root == nullptr)
	{
		this->Root = tree.Root;
		this->AllNodes = tree.AllNodes;
	}
	else if (parent == nullptr)
	{
		tree.Root->Parent = this->Root;
		this->Root->Children.push_back(tree.Root);
		this->AllNodes.insert(tree.AllNodes.begin(), tree.AllNodes.end());
	}
	else if (!this->AllNodes.contains(parent)) throw std::runtime_error("No such stored parent");
	else
	{
		parent->Children.push_back(tree.Root);
		tree.Root->Parent = parent;
		this->AllNodes.insert(tree.AllNodes.begin(), tree.AllNodes.end());
	}

	tree.Root = nullptr;
	tree.AllNodes.clear();
}

void MyGrammarParseTree::Remove(const MyTreeNode** child_ptr)
{
	const MyTreeNode* child = *child_ptr;
	if (!this->AllNodes.contains(child)) return;

	if (child == this->Root)
	{
		for (MyTreeNode* node : this->AllNodes) delete node;
		this->AllNodes.clear();
		this->Root = nullptr;
		child_ptr = nullptr;
		return;
	}

	std::queue<const MyTreeNode*> queue;
	std::set<const MyTreeNode*> all_children;
	queue.push(child);

	while (!queue.empty())
	{
		const MyTreeNode* node = queue.front();
		queue.pop();
		all_children.insert(node);
		for (MyTreeNode* node_child : node->Children) queue.push(node_child);
	}

	for (const MyTreeNode* node : all_children)
	{
		this->AllNodes.erase(node);
		delete node;
	}

	for (MyTreeNode* node : this->AllNodes)
	{
		std::erase_if(node->Children, [&](MyTreeNode* c) { return c == child; });
	}

	child_ptr = nullptr;
}

void MyGrammarParseTree::Clear()
{
	for (const MyTreeNode* node : this->AllNodes) delete node;
	this->AllNodes.clear();
	this->Root = nullptr;
}

MyGrammarParseTree::MyTreeNode* MyGrammarParseTree::Clone(const MyTreeNode* node)
{
	if (!this->AllNodes.contains(node)) throw std::runtime_error("No such stored node");
	MyTreeNode* cloned = new MyTreeNode(node->Master, node->Parent);
	cloned->Matched = node->Matched;
	cloned->Match = node->Match;
	cloned->Tokens = node->Tokens;
	for (MyTreeNode* child : node->Children) cloned->Children.push_back(this->Clone(child));
	this->AllNodes.insert(cloned);
	return cloned;
}

MyGrammarParseTree::MyTreeNode* MyGrammarParseTree::AddNode(MyTreeNode* parent, const MyGrammarNode* node)
{
	MyTreeNode* new_node = new MyTreeNode(node, parent);
	if (parent == nullptr && this->Root == nullptr) this->Root = new_node;
	else if (parent == nullptr) throw std::runtime_error("NO_ROOT_NODE");
	else parent->Children.push_back(new_node);
	this->AllNodes.insert(new_node);
	return new_node;
}

std::vector<MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::Endpoints() const
{
	std::vector<MyTreeNode*> terminals;
	this->Root->Endpoints(terminals);
	return terminals;
}

std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::DeepestFullyMatchedNodes() const
{
	size_t depth;
	if (this->Root == nullptr) return {};
	else return this->Root->DeepestFullyMatchedNodes(depth);
}
std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::GetLongestSuccessfullBranch() const
{
	size_t length;
	if (this->Root == nullptr) return {};
	else return this->Root->GetLongestSuccessfullBranch(length);
}
std::vector<const MyGrammarParseTree::MyTreeNode*> MyGrammarParseTree::GetLongestTerminalBranch() const
{
	size_t length;
	if (this->Root == nullptr) return {};
	else return this->Root->GetLongestTerminalBranch(length);
}

std::ostream& operator<< (std::ostream& os, const MyGrammarParseTree& tree)
{
	os << *tree.Root;
	return os;
}

/* MyGrammarParser */
std::map<std::string, MyGrammarNode*> MyGrammarParser::Nodes;

void MyGrammarParser::Load()
{
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPEN_CURLY", L"{", "OPEN_CURLY");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("CLOSE_CURLY", L"}", "CLOSE_CURLY");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPEN_SQUARE", L"[", "OPEN_SQUARE");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("CLOSE_SQUARE", L"]", "CLOSE_SQUARE");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPEN_PARENTHESIS", L"(", "OPEN_PARENTHESIS");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("CLOSE_PARENTHESIS", L")", "CLOSE_PARENTHESIS");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("COMMA", L",", "PUNCUATION");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("COLON", L":", "PUNCUATION");

	MyGrammarParser::NewNode<MyTerminalGrammarNode>("IDENTIFIER", L"", "IDENTIFIER");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("ACCESS_QUALIFIER", L"", "ACCESS_QUALIFIER");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("CLASS_QUALIFIER", L"", "CLASS_QUALIFIER");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("TYPE_QUALIFIER", L"", "TYPE_QUALIFIER");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("VOID", L"void", "KEYWORD");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR", L"", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("ATTR_OPERATOR", L"", "ATTR_OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_OPERATOR", L"operator", "KEYWORD");

	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR=", L"=", "OPERATOR");

	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR**=", L"**=", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR*=", L"*=", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR/=", L"/=", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR+=", L"+=", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR-=", L"-=", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR&=", L"&=", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR|=", L"|=", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR^=", L"^=", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR<<=", L"<<=", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR>>=", L">>=", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR??=", L"??=", "OPERATOR");

	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR**", L"**", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR*", L"*", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR/", L"/", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR+", L"+", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR-", L"-", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR&", L"&", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR|", L"|", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR^", L"^", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR<<", L"<<", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR>>", L">>", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR??", L"??", "OPERATOR");

	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR.", L".", "ATTR_OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR::", L"::", "ATTR_OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR->", L"->", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR?", L"?", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR<", L"<", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR>", L">", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR~", L"~", "OPERATOR");
	MyGrammarParser::NewNode<MyTerminalGrammarNode>("OPERATOR_LAMBDA", L"=>", "");

	MyGrammarParser::NewNode<MyBranchGrammarNode>("?OPERATORS", std::vector<std::string>({
		MyGrammarParser::NewNode<MyBranchGrammarNode>("?ASSIGNMENT_OPERATORS", std::vector<std::string>({
			"OPERATOR=",
			"OPERATOR**=",
			"OPERATOR*=",
			"OPERATOR/=",
			"OPERATOR+=",
			"OPERATOR-=",
			"OPERATOR&=",
			"OPERATOR|=",
			"OPERATOR^=",
			"OPERATOR<<=",
			"OPERATOR>>=",
			"OPERATOR??=",
		}))->GetName(),
	}));

	MyGrammarParser::NewNode<MyBranchGrammarNode>("?LITERAL", std::vector<std::string>({
		MyGrammarParser::NewNode<MyTerminalGrammarNode>("STRING_LITERAL", L"", "STRING_LITERAL")->GetName(),
		MyGrammarParser::NewNode<MyBranchGrammarNode>("?NUMBER_LITERAL", std::vector<std::string>({
			MyGrammarParser::NewNode<MyBranchGrammarNode>("?INTEGRAL_LITERAL", std::vector<std::string>({
				MyGrammarParser::NewNode<MyBranchGrammarNode>("?BOOLEAN_LITERAL", std::vector<std::string>({
					MyGrammarParser::NewNode<MyTerminalGrammarNode>("BOOLEAN_LITERAL_TRUE", L"true", "KEYWORD")->GetName(),
					MyGrammarParser::NewNode<MyTerminalGrammarNode>("BOOLEAN_LITERAL_FALSE", L"false", "KEYWORD")->GetName(),
				}))->GetName(),
				MyGrammarParser::NewNode<MyBranchGrammarNode>("?NULL_LITERAL", std::vector<std::string>({
					MyGrammarParser::NewNode<MyTerminalGrammarNode>("NULL_LITERAL_NULL", L"null", "KEYWORD")->GetName(),
					MyGrammarParser::NewNode<MyTerminalGrammarNode>("NULL_LITERAL_NULLPTR", L"nullptr", "KEYWORD")->GetName(),
				}))->GetName(),
				MyGrammarParser::NewNode<MyTerminalGrammarNode>("CHAR_LITERAL", L"", "CHAR_LITERAL")->GetName(),
				MyGrammarParser::NewNode<MyTerminalGrammarNode>("INTEGER2_LITERAL", L"", "INTEGER2_LITERAL")->GetName(),
				MyGrammarParser::NewNode<MyTerminalGrammarNode>("INTEGER8_LITERAL", L"", "INTEGER8_LITERAL")->GetName(),
				MyGrammarParser::NewNode<MyTerminalGrammarNode>("INTEGER10_LITERAL", L"", "INTEGER10_LITERAL")->GetName(),
				MyGrammarParser::NewNode<MyTerminalGrammarNode>("INTEGER16_LITERAL", L"", "INTEGER16_LITERAL")->GetName(),
			}))->GetName(),
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("FLOAT_LITERAL", L"", "FLOAT_LITERAL")->GetName(),
		}))->GetName(),
	}));

	MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?PROGRAM", 
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?PROGRAM_LINES", std::vector<std::string>({
			"?OPTIONAL_BLANK",
			MyGrammarParser::NewNode<MyBranchGrammarNode>("?PROGRAM_LINE", std::vector<std::string>({
				"?STATEMENT",
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?EXPRESSION_LINE", std::vector<std::string>({
					"?EXPRESSION",
					"?EOL"
				}))->GetName(),
				"?SCOPE",
				"?EOL",
			}), false)->GetName(),
			"?BLANK",
		}), false, false)->GetName(),
	true);

	MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?BLANK", 
		MyGrammarParser::NewNode<MyBranchGrammarNode>("?EOL", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("NEWLINE", L"\n", "NEWLINE")->GetName(),
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("ENDLINE", L";", "ENDLINE")->GetName(),
		}))->GetName(),
	1);

	MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?OPTIONAL_BLANK",
		"?EOL",
	false);

	MyGrammarParser::NewNode<MySequencedGrammarNode>("?PARAMETER_LIST", std::vector<std::string>({
		"OPEN_PARENTHESIS",
		MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?_PARAMETER_LIST",
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?__PAREMETER_LIST", std::vector<std::string>({
				"?TYPENAME",
				"IDENTIFIER",
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?DEFAULT_PARAMETER", std::vector<std::string>({
					"OPERATOR=",
					"?EXPRESSION",
				}), false)->GetName(),
			}))->GetName(),
			"COMMA",
		false)->GetName(),
		"CLOSE_PARENTHESIS",
	}));

	MyGrammarParser::NewNode<MySequencedGrammarNode>("?ARGUMENT_LIST", std::vector<std::string>({
		"OPEN_PARENTHESIS",
		MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?_ARGUMENT_LIST",
			MyGrammarParser::NewNode<MyBranchGrammarNode>("?ARGUMENT", std::vector<std::string>({
				MyGrammarParser::NewNode<MySingleGrammarNode>("?POSITIONAL_ARGUMENT", "?EXPRESSION")->GetName(),
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?KEYWORD_ARGUMENT", std::vector<std::string>({
					"IDENTIFIER",
					"OPERATOR=",
					"?EXPRESSION"
				}))->GetName()
			}))->GetName(),
			"COMMA",
		0)->GetName(),
		"CLOSE_PARENTHESIS",
	}));

	MyGrammarParser::NewNode<MyBranchGrammarNode>("?BLOCK_SCOPE", std::vector<std::string>({
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?_BLOCK_SCOPE", std::vector<std::string>({
			"?OPTIONAL_BLANK",
			"?SCOPE",
		}))->GetName(),
		"?PROGRAM_LINE",
	}));

	MyGrammarParser::NewNode<MySequencedGrammarNode>("?TYPENAME", std::vector<std::string>({
		MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?TYPE_QUALIFIERS", "TYPE_QUALIFIER", false)->GetName(),
		MyGrammarParser::NewNode<MyBranchGrammarNode>("?RETURN_TYPE", std::vector<std::string>({
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?RETURN_IDENTIFIER", std::vector<std::string>({
				"IDENTIFIER",
				"?_ATTRIBUTE_GET_CHAIN",
				"IDENTIFIER",
			}))->GetName(),
			"IDENTIFIER",
			"VOID"
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?CONTAINER_TYPES", std::vector<std::string>({
			"OPERATOR<",
			MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?_CONTAINER_TYPES",
				MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?__CONTAINER_TYPES",
					"?TYPENAME",
					"COMMA",
				1)->GetName(),
				"ENDLINE",
			false)->GetName(),
			"OPERATOR>",
		}), false)->GetName(),
		MyGrammarParser::NewNode<MyBranchGrammarNode>("?POINTERNESS", std::vector<std::string>({
			MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?POINTERNESS_REFERENCE", "OPERATOR*", 1)->GetName(),
			"OPERATOR&",
		}), false)->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?ARRAYNESS", std::vector<std::string>({
			"OPEN_SQUARE",
			"CLOSE_SQUARE",
		}), false)->GetName(),
		MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?NULLITITY", "OPERATOR?", false)->GetName(),
	}));

	MyGrammarParser::NewNode<MyBranchGrammarNode>("?ACCESS_QUALIFIERS", std::vector<std::string>({
		"ACCESS_QUALIFIER",
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?__ACCESS_QUALIFIERS", std::vector<std::string>({
			"ACCESS_QUALIFIER",
			"OPERATOR|",
			"ACCESS_QUALIFIER",
		}))->GetName(),
	}), false)->GetName(),

	MyGrammarParser::NewNode<MyBranchGrammarNode>("?STATEMENT", std::vector<std::string>({
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?FUNCTION", std::vector<std::string>({
			"?HEADER_CONSTRAINTS",
			MyGrammarParser::NewNode<MySingleGrammarNode>("?OPTIONAL_ACCESS_QUALIFIER", "ACCESS_QUALIFIER", false)->GetName(),
			"?TYPENAME",
			"IDENTIFIER",
			"?CLASS_TEMPLATE",
			"?PARAMETER_LIST",
			MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?FUNCTION_QUALIFIERS", "TYPE_QUALIFIER", 0)->GetName(),
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?FUNCTION_PRIORITY", std::vector<std::string>({
				"COLON",
				"INTEGER10_LITERAL",
			}), false)->GetName(),
			"?OPTIONAL_BLANK",
			"?SCOPE",
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?DEFINITION", std::vector<std::string>({
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?_DEFINITION", std::vector<std::string>({
				"?ACCESS_QUALIFIERS",
				"?TYPENAME",
				MyGrammarParser::NewNode<MyBranchGrammarNode>("?_IDENTIFIER", std::vector<std::string>({
					"IDENTIFIER",
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?_ALIAS_IDENTIFIER", std::vector<std::string>({
						"OPEN_CURLY",
						MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?_ALIAS_IDENTIFIERS", "IDENTIFIER", "COMMA", 1)->GetName(),
						"CLOSE_CURLY"
					}))->GetName(),
					MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?_COPY_IDENTIFIER", "IDENTIFIER", "COMMA", 1)->GetName(),
				}), true)->GetName(),
				"OPERATOR=",
				"?EXPRESSION",
			}))->GetName(),
			"?EOL"
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?DECLARATION", std::vector<std::string>({
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?_DECLARATION", std::vector<std::string>({
				"?ACCESS_QUALIFIERS",
				"?TYPENAME",
				"?_IDENTIFIER",
			}))->GetName(),
			"?EOL"
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?ARRAY_DECLARATION", std::vector<std::string>({
			"?ACCESS_QUALIFIERS",
			"?TYPENAME",
			"OPEN_SQUARE",
			"?EXPRESSION",
			"CLOSE_SQUARE",
			"?_IDENTIFIER",
			"?EOL"
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_BREAK", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_BREAK", L"break", "KEYWORD")->GetName(),
			MyGrammarParser::NewNode<MySingleGrammarNode>("?KW_BREAK_N", "?EXPRESSION", false)->GetName(),
			"?EOL"
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_CLASS", std::vector<std::string>({
			"?ACCESS_QUALIFIERS",
			MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?CLASS_QUALIFIERS", "CLASS_QUALIFIER", 0)->GetName(),
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_CLASS", L"class", "KEYWORD")->GetName(),
			MyGrammarParser::NewNode<MyBranchGrammarNode>("?CLASS_NAME", std::vector<std::string>({
				"IDENTIFIER",
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASS_NAMES", std::vector<std::string>({
					"OPEN_SQUARE",
					MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?_CLASS_NAMES", "IDENTIFIER", "COMMA", true)->GetName(),
					"CLOSE_SQUARE",
				}))->GetName(),
			}))->GetName(),
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASS_TEMPLATE", std::vector<std::string>({
				"OPERATOR<",
				MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?CLASS_TEMPLATES",
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?_CLASS_TEMPLATE", std::vector<std::string>({
						MyGrammarParser::NewNode<MyBranchGrammarNode>("?__CLASS_TEMPLATE", std::vector<std::string>({
							MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASS_TYPENAME_TEMPLATE", std::vector<std::string>({
								"?TYPENAME",
								"IDENTIFIER"
							}))->GetName(),
							MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASS_CLASS_TEMPLATE", std::vector<std::string>({
								"KW_CLASS",
								"IDENTIFIER"
							}))->GetName()
						}))->GetName(),
						MyGrammarParser::NewNode<MySequencedGrammarNode>("?_CLASS_TEMPLATE_DEFAULT", std::vector<std::string>({
							"OPERATOR=",
							"?EXPRESSION",
						}), false)->GetName(),
					}))->GetName(),
					"COMMA",
				1)->GetName(),
				"OPERATOR>",
			}), false)->GetName(),
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASS_SUPERS", std::vector<std::string>({
				"OPEN_PARENTHESIS",
				MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?_CLASS_SUPERS", "IDENTIFIER", "COMMA", false)->GetName(),
				"CLOSE_PARENTHESIS",
			}), false)->GetName(),
			"?OPTIONAL_BLANK",
			"?CLASS_SCOPE",
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_ENUM", std::vector<std::string>({
			"?ACCESS_QUALIFIERS",
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_ENUM", L"enum", "KEYWORD")->GetName(),
			"IDENTIFIER",
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?ENUM_TYPE", std::vector<std::string>({
				"COLON",
				"?TYPENAME"
			}), false)->GetName(),
			"OPEN_CURLY",
			MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?ENUMS", 
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?ENUM", std::vector<std::string>({
					"IDENTIFIER",
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?ENUM_VALUE", std::vector<std::string>({
						"OPERATOR=",
						"?INTEGRAL_LITERAL"
					}), false)->GetName()
				}))->GetName(),
				"COMMA", 0)->GetName(),
			"CLOSE_CURLY",
			"?EOL"
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_DESTROY", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_DESTROY", L"destroy", "KEYWORD")->GetName(),
			"IDENTIFIER",
			MyGrammarParser::NewNode<MySingleGrammarNode>("?OPTIONAL_ARGUMENT_LIST", "?ARGUMENT_LIST", false)->GetName(),
			"?EOL"
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_DELETE", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_DELETE", L"delete", "KEYWORD")->GetName(),
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?NULL_ALLOC_BRACKETS", std::vector<std::string>({
				"OPEN_SQUARE",
				"CLOSE_SQUARE",
			}), false)->GetName(),
			"IDENTIFIER",
			"?OPTIONAL_ARGUMENT_LIST",
			"?EOL"
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_IMPORT", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_IMPORT", L"import", "KEYWORD")->GetName(),
			"?OPTIONAL_ACCESS_QUALIFIER",
			MyGrammarParser::NewNode<MyBranchGrammarNode>("?KW_IMPORT_TYPE", std::vector<std::string>({
				MyGrammarParser::NewNode<MyTerminalGrammarNode>("IMPORT_TYPE_STATIC", L"static", "TYPE_QUALIFIER")->GetName(),
				MyGrammarParser::NewNode<MyTerminalGrammarNode>("IMPORT_TYPE_DYNAMIC", L"dynamic", "CLASS_QUALIFIER")->GetName(),
			}), false)->GetName(),
			"STRING_LITERAL",
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?IMPORT_AS", std::vector<std::string>({
				"COLON",
				"IDENTIFIER"
			}), false)->GetName(),
			"?EOL"
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_LOCK", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_LOCK", L"lock", "KEYWORD")->GetName(),
			"?SUB_EXPRESSION",
			"?BLOCK_SCOPE",
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_NAMESPACE", std::vector<std::string>({
			"?ACCESS_QUALIFIERS",
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_NAMESPACE", L"namespace", "KEYWORD")->GetName(),
			"IDENTIFIER",
			"?OPTIONAL_BLANK",
			"?SCOPE",
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_RETURN", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_RETURN", L"return", "KEYWORD")->GetName(),
			MyGrammarParser::NewNode<MySingleGrammarNode>("?KW_RETURN_VALUE", "?EXPRESSION", false)->GetName(),
			"?EOL"
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_YIELD", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_YIELD", L"yield", "KEYWORD")->GetName(),
			MyGrammarParser::NewNode<MySingleGrammarNode>("?KW_YIELD_VALUE", "?EXPRESSION", false)->GetName(),
			"?EOL"
			}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_TYPEDEF", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_TYPEDEF", L"typedef", "KEYWORD")->GetName(),
			"?TYPENAME",
			"COLON",
			"IDENTIFIER",
			"?EOL"
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_IF", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_IF", L"if", "KEYWORD")->GetName(),
			"?SUB_EXPRESSION",
			"?BLOCK_SCOPE",
			"?OPTIONAL_BLANK",
			MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?KW_ELSEIF",
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?ELSEIF", std::vector<std::string>({
					"KW_ELSE",
					"KW_IF",
					"?SUB_EXPRESSION",
					"?BLOCK_SCOPE",
				}))->GetName(),
			false)->GetName(),
			"?OPTIONAL_BLANK",
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?KW_ELSE", std::vector<std::string>({
				MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_ELSE", L"else", "KEYWORD")->GetName(),
				"?BLOCK_SCOPE",
			}), false)->GetName(),
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?LOOP_WHILE", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_WHILE", L"while", "KEYWORD")->GetName(),
			"?SUB_EXPRESSION",
			"?BLOCK_SCOPE",
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?LOOP_UNTIL", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_UNTIL", L"until", "KEYWORD")->GetName(),
			"?SUB_EXPRESSION",
			"?BLOCK_SCOPE",
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?LOOP_DOWHILE", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_DO", L"do", "KEYWORD")->GetName(),
			"?BLOCK_SCOPE",
			"KW_WHILE",
			"?SUB_EXPRESSION",
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?LOOP_DOUNTIL", std::vector<std::string>({
			"KW_DO",
			"?BLOCK_SCOPE",
			"KW_UNTIL",
			"?SUB_EXPRESSION",
		}))->GetName(),
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?LOOP_FOR", std::vector<std::string>({
			MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_FOR", L"for", "KEYWORD")->GetName(),
			"OPEN_PARENTHESIS",
			MyGrammarParser::NewNode<MyBranchGrammarNode>("?FOR_TARGET", std::vector<std::string>({
				"IDENTIFIER",
				"?_DEFINITION",
				"?_DECLARATION",
			}))->GetName(),
			"ENDLINE",
			MyGrammarParser::NewNode<MySingleGrammarNode>("?FOR_COMPARER", "?EXPRESSION")->GetName(),
			"ENDLINE",
			MyGrammarParser::NewNode<MySingleGrammarNode>("?FOR_ITERATOR", "?EXPRESSION")->GetName(),
			"CLOSE_PARENTHESIS",
			"?BLOCK_SCOPE",
		}))->GetName(),
	}));
	
	MyGrammarParser::NewNode<MySequencedGrammarNode>("?EXPRESSION", std::vector<std::string>({
		MyGrammarParser::NewNode<MyBranchGrammarNode>("?EXPRESSION_BODY", std::vector<std::string>({
			"IDENTIFIER",
			"?LITERAL",
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?OPERATOR_CALL", std::vector<std::string>({
				"KW_OPERATOR",
				MyGrammarParser::NewNode<MyBranchGrammarNode>("?OPERATOR_CALL_TARGET", std::vector<std::string>({
					"OPERATOR",
					"IDENTIFIER",
					"?TYPENAME"
				}))->GetName(),
				"?ARGUMENT_LIST",
			}))->GetName(),
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?SUB_NEW", std::vector<std::string>({
				MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_NEW", L"new", "KEYWORD")->GetName(),
				"?TYPENAME",
				"?OPTIONAL_ARGUMENT_LIST",
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?ALLOC_BRACKETS", std::vector<std::string>({
					"OPEN_SQUARE",
					"?EXPRESSION",
					"CLOSE_SQUARE",
				}), false)->GetName(),
			}))->GetName(),
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?SUB_EXPRESSION", std::vector<std::string>({
				"OPEN_PARENTHESIS",
				"?EXPRESSION",
				"CLOSE_PARENTHESIS",
			}))->GetName(),
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?PREFIX_OPERATOR", std::vector<std::string>({
				"OPERATOR",
				"?EXPRESSION",
			}))->GetName(),
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?REINTERPRET_CAST", std::vector<std::string>({
				"OPEN_PARENTHESIS",
				"?TYPENAME",
				"CLOSE_PARENTHESIS",
				"?EXPRESSION",
			}), true, 0, 1)->GetName(),
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?STATIC_CAST", std::vector<std::string>({
				"OPEN_SQUARE",
				"?TYPENAME",
				"CLOSE_SQUARE",
				"?EXPRESSION",
			}))->GetName(),
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?DYNAMIC_CAST", std::vector<std::string>({
				"OPEN_CURLY",
				"?TYPENAME",
				"CLOSE_CURLY",
				"?EXPRESSION",
			}))->GetName(),
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?LAMBDA", std::vector<std::string>({
				"?PARAMETER_LIST",
				"OPERATOR_LAMBDA",
				"?BLOCK_SCOPE",
			}))->GetName(),
		}))->GetName(),
		MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?EXPRESSION_EXTRAS",
			MyGrammarParser::NewNode<MyBranchGrammarNode>("?EXPRESSION_EXTRA", std::vector<std::string>({
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?BINARY_OPERATOR", std::vector<std::string>({
					"OPERATOR",
					"?EXPRESSION",
				}))->GetName(),
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?ATTRIBUTE_GET_CHAIN", std::vector<std::string>({
					MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?_ATTRIBUTE_GET_CHAIN",
						"ATTR_OPERATOR",
						"IDENTIFIER",
					1)->GetName(),
					MyGrammarParser::NewNode<MyBranchGrammarNode>("?ATTRIBUTE", std::vector<std::string>({
						MyGrammarParser::NewNode<MySequencedGrammarNode>("?ATTRIBUTE_CALL", std::vector<std::string>({
							"IDENTIFIER",
							"?ARGUMENT_LIST"
						}))->GetName(),
						MyGrammarParser::NewNode<MySequencedGrammarNode>("?ATTRIBUTE_SUBSCRIPT", std::vector<std::string>({
							"IDENTIFIER",
							MyGrammarParser::NewNode<MySequencedGrammarNode>("?SUBSCRIPT", std::vector<std::string>({
								"OPEN_SQUARE",
								MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?MULTI_SUBSCRIPT",
									MyGrammarParser::NewNode<MyBranchGrammarNode>("?SUBSCRIPT_TARGET", std::vector<std::string>({
										"?EXPRESSION",
										MyGrammarParser::NewNode<MySequencedGrammarNode>("?SLICE_2", std::vector<std::string>({"?EXPRESSION", "COLON", "?EXPRESSION"}))->GetName(),
										MyGrammarParser::NewNode<MySequencedGrammarNode>("?SLICE_3", std::vector<std::string>({"?EXPRESSION", "COLON", "?EXPRESSION", "COLON", "?EXPRESSION"}))->GetName(),
									}))->GetName(),
								"COMMA")->GetName(),
								"CLOSE_SQUARE",
							}))->GetName(),
						}))->GetName(),
						"?OPERATOR_CALL",
						"IDENTIFIER"
					}))->GetName()
				}))->GetName(),
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?FUNCTION_CALL", std::vector<std::string>({
					"?TEMPLATE_ARGUMENTS",
					"?ARGUMENT_LIST",
				}))->GetName(),
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?OPERATOR_CPP_TERNARY", std::vector<std::string>({
					"OPERATOR?",
					"?EXPRESSION",
					"COLON",
					"?EXPRESSION",
				}))->GetName(),
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?OPERATOR_PYTHON_TERNARY", std::vector<std::string>({
					"KW_IF",
					"?EXPRESSION",
					"KW_ELSE",
					"?EXPRESSION",
				}))->GetName(),
				MyGrammarParser::NewNode<MySingleGrammarNode>("?POSTFIX_OPERATOR", "OPERATOR")->GetName(),
				MyGrammarParser::NewNode<MySequencedGrammarNode>("?OPERATOR_SUBSCRIPT", std::vector<std::string>({
					"OPEN_SQUARE",
					"?EXPRESSION",
					"CLOSE_SQUARE",
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?OPERATOR_SUBSCRIPT_SET", std::vector<std::string>({
						"?ASSIGNMENT_OPERATORS",
						"?EXPRESSION",
					}), false)->GetName(),
				}))->GetName(),
			}), false)->GetName(),			
		false)->GetName(),
	}));

	MyGrammarParser::NewNode<MySequencedGrammarNode>("?SCOPE", std::vector<std::string>({
		"OPEN_CURLY",
		MyGrammarParser::NewNode<MySingleGrammarNode>("?OPTIONAL_PROGRAM", "?PROGRAM", false)->GetName(),
		"CLOSE_CURLY",
	}));

	MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASS_SCOPE", std::vector<std::string>({
		"OPEN_CURLY",
		MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?CLASSDEF",
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASSDEF_LINES", std::vector<std::string>({
				"?OPTIONAL_BLANK",
				MyGrammarParser::NewNode<MyBranchGrammarNode>("?CLASSDEF_LINE", std::vector<std::string>({
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?MEMBER_DECLARATION", std::vector<std::string>({
						"?HEADER_CONSTRAINTS",
						"?DECLARATION",
					}))->GetName(),
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?MEMBER_DEFINITION", std::vector<std::string>({
						"?HEADER_CONSTRAINTS",
						"?DEFINITION",
					}))->GetName(),
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?METHOD_DEFINITION", std::vector<std::string>({
						"?HEADER_CONSTRAINTS",
						"?FUNCTION",
					}))->GetName(),
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?ACCESS_SEPARATOR", std::vector<std::string>({
						"ACCESS_QUALIFIER",
						"COLON",
						"?EOL"
					}))->GetName(),
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASS_CONSTRAINT", std::vector<std::string>({
						"KW_CLASS",
						"?CONSTRAINT",
					}))->GetName(),
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASS_CONSTRUCTOR", std::vector<std::string>({
						"?HEADER_CONSTRAINTS",
						"?OPTIONAL_ACCESS_QUALIFIER",
						"IDENTIFIER",
						"?PARAMETER_LIST",
						"?OPTIONAL_BLANK",
						"?SCOPE",
						"?EOL"
					}))->GetName(),
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASS_DESTRUCTOR", std::vector<std::string>({
						"?HEADER_CONSTRAINTS",
						"?OPTIONAL_ACCESS_QUALIFIER",
						"OPERATOR~",
						"IDENTIFIER",
						"?PARAMETER_LIST",
						"?OPTIONAL_BLANK",
						"?SCOPE",
						"?EOL"
					}))->GetName(),
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASS_OPERATOR", std::vector<std::string>({
						"?HEADER_CONSTRAINTS",
						"?OPTIONAL_ACCESS_QUALIFIER",
						"?TYPENAME",
						"KW_OPERATOR",
						MyGrammarParser::NewNode<MyBranchGrammarNode>("?OPERATOR_TARGET", std::vector<std::string>({
							"OPERATOR",
							"IDENTIFIER"
						}))->GetName(),
						"?PARAMETER_LIST",
						"?OPTIONAL_BLANK",
						"?SCOPE",
						"?EOL"
					}))->GetName(),
					MyGrammarParser::NewNode<MySequencedGrammarNode>("?CLASS_CASTOR", std::vector<std::string>({
						"?HEADER_CONSTRAINTS",
						"?OPTIONAL_ACCESS_QUALIFIER",
						"KW_OPERATOR",
						"?TYPENAME",
						"?PARAMETER_LIST",
						"?OPTIONAL_BLANK",
						"?SCOPE",
						"?EOL"
					}))->GetName(),
					"?KW_CLASS",
					"?KW_NAMESPACE",
					"?KW_TYPEDEF",
					"?EOL",
				}), false)->GetName(),
				"?BLANK",
			}), false)->GetName(),
		true)->GetName(),
		"CLOSE_CURLY",
	}));

	MyGrammarParser::NewNode<MyRepeatedGrammarNode>("?HEADER_CONSTRAINTS",
		MyGrammarParser::NewNode<MySequencedGrammarNode>("?HEADER_CONSTRAINT", std::vector<std::string>({
			MyGrammarParser::NewNode<MySequencedGrammarNode>("?CONSTRAINT", std::vector<std::string>({
				MyGrammarParser::NewNode<MyTerminalGrammarNode>("KW_CONSTRAINT", L"constraint", "KEYWORD")->GetName(),
				MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?CONSTRAINT_TYPENAMES", "IDENTIFIER", "COMMA", 1)->GetName(),
				"COLON",
				"?EXPRESSION"
			}))->GetName(),
			"?EOL"
			}))->GetName(),
		false
	);

	MyGrammarParser::NewNode<MySequencedGrammarNode>("?TEMPLATE_ARGUMENTS", std::vector<std::string>({
		"OPERATOR<",
		MyGrammarParser::NewNode<MyDelimitedGrammarNode>("?_TEMPLATE_ARGUMENTS",
			MyGrammarParser::NewNode<MyBranchGrammarNode>("?TEMPLATE_ARGUMENT", std::vector<std::string>({
				"?TYPENAME",
				"?EXPRESSION",
			}))->GetName(),
		"COMMA", false)->GetName(),
		"OPERATOR>"
	}), false, true);
}

void MyGrammarParser::Unload()
{
	for (auto& [_, node] : MyGrammarParser::Nodes) delete node;
	MyGrammarParser::Nodes.clear();
}

MyGrammarNode* MyGrammarParser::GetNode(const std::string& name)
{
	if (!MyGrammarParser::Nodes.contains(name))
	{
		std::cerr << "NO_SUCH_NODE_" << name << '\n';
		throw std::runtime_error("No such node");
	}
	return MyGrammarParser::Nodes.at(name);
}

std::wstring MyGrammarParser::ReconstructString(const std::vector<std::pair<std::wstring, std::string>>& lexeme_tokens)
{
	std::wstringstream sstream;
	size_t i, j;
	const std::pair<std::wstring, std::string>* last = nullptr;
	const std::pair<std::wstring, std::string>* next = nullptr;

	for (i = 0, j = lexeme_tokens.size(); i < j; ++i)
	{
		last = (i == 0) ? nullptr : &lexeme_tokens.at(i - 1);
		next = (i + 1 == j) ? nullptr : &lexeme_tokens.at(i + 1);
		const std::pair<std::wstring, std::string>& curr = lexeme_tokens.at(i);
		sstream << ' ' << curr.first;
	}

	const std::wstring& result = sstream.str();
	if (result.empty()) return result;
	return result.substr(1);
}
std::wstring MyGrammarParser::ReconstructString(const std::vector<MyToken>& tokens)
{
	std::vector<std::pair<std::wstring, std::string>> result;
	for (const MyToken& token : tokens) result.emplace_back(token.Lexeme, token.Token);
	return MyGrammarParser::ReconstructString(result);
}

MyGrammarParser::MyGrammarResult MyGrammarParser::Match(const std::vector<std::pair<std::wstring, std::string>>& lexeme_tokens)
{
	std::vector<MyToken> tokens;
	MyGrammarParseTree grammar_path;
	for (auto& [lexeme, token] : lexeme_tokens) tokens.push_back({ lexeme, token });
	MyGrammarNode* program = MyGrammarParser::GetNode("?PROGRAM");
	std::vector<const MyGrammarNode*> node_stack;
	const auto& [matched, match] = program->Match(tokens, 0, &grammar_path, nullptr, node_stack)->Results();
	//std::cout << grammar_path << '\n';
	return { .Success = matched && match == lexeme_tokens.size(), .Matched = match, .TokenTree = std::move(grammar_path) };
}