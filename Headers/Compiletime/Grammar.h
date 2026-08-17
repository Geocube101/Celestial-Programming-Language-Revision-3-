#pragma once

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <unordered_set>
#include <set>
#include <span>
#include <string>
#include <vector>

class MyGrammarNode;

struct MyToken
{
	std::wstring Lexeme;
	std::string Token;

public:
	MyToken(const std::wstring& lexeme, const std::string& token);

	bool operator== (const MyToken& other) const;

	friend std::wostream& operator<< (std::wostream& os, const MyToken& token);
};

class MyGrammarParseTree
{
public:
	struct MyTreeNode
	{
		const MyGrammarNode* Master;
		const MyTreeNode* Parent;
		bool Matched = false;
		bool FullyMatched = false;
		size_t Match = 0;
		std::vector<MyToken> Tokens;
		std::vector<MyTreeNode*> Children;

		MyTreeNode(const MyGrammarNode* master, const MyTreeNode* parent);
		MyTreeNode(const MyGrammarNode* master, const MyTreeNode* parent, bool matched, bool fully_matched, size_t match, const std::vector<MyToken>& tokens);

		void Print(std::ostream& os, size_t indent) const;
		void Print(std::wostream& os, size_t indent) const;
		void PrintSuccessfull(std::ostream& os, size_t indent) const;
		void PrintSuccessfull(std::wostream& os, size_t indent) const;

		void Endpoints(std::vector<MyTreeNode*>& terminals);

		std::pair<bool, size_t> Results() const;

		const MyTreeNode* TopmostParent() const;

		const MyTreeNode* Find(const MyGrammarNode* grammar_node) const;
		const MyTreeNode* Find(const MyGrammarNode* grammar_node, size_t depth) const;

		template <typename T>
			requires std::is_base_of_v<MyGrammarNode, T>
		const MyTreeNode* FindOfType() const
		{
			for (MyTreeNode* child : this->Children) if (dynamic_cast<const T*>(child->Master) != nullptr) return child;

			for (MyTreeNode* child : this->Children)
			{
				const MyGrammarParseTree::MyTreeNode* found = child->FindOfType<T>();
				if (found != nullptr) return found;
			}

			return nullptr;
		}
		template <typename T>
			requires std::is_base_of_v<MyGrammarNode, T>
		const MyTreeNode* FindOfType(size_t depth) const
		{
			for (MyTreeNode* child : this->Children) if (dynamic_cast<const T*>(child->Master) != nullptr) return child;

			if (depth > 0)
			{
				for (MyTreeNode* child : this->Children)
				{
					const MyGrammarParseTree::MyTreeNode* found = child->FindOfType<T>(depth - 1);
					if (found != nullptr) return found;
				}
			}

			return nullptr;
		}

		std::vector<const MyTreeNode*> FindAll(const MyGrammarNode* grammar_node) const;
		std::vector<const MyTreeNode*> FindAll(const MyGrammarNode* grammar_node, size_t depth) const;

		template <typename T>
			requires std::is_base_of_v<MyGrammarNode, T>
		std::vector<const MyTreeNode*> FindAllOfType() const
		{
			std::vector<const MyGrammarParseTree::MyTreeNode*> found;
			for (const MyTreeNode* child : this->Children) if (dynamic_cast<const T*>(child->Master) != nullptr) found.push_back(child);

			for (const MyTreeNode* child : this->Children)
			{
				const std::vector<const MyGrammarParseTree::MyTreeNode*>& results = child->FindAllOfType<T>();
				found.insert(found.end(), results.begin(), results.end());
			}

			return found;
		}
		template <typename T>
			requires std::is_base_of_v<MyGrammarNode, T>
		std::vector<const MyTreeNode*> FindAllOfType(size_t depth) const
		{
			std::vector<const MyGrammarParseTree::MyTreeNode*> found;
			for (MyTreeNode* child : this->Children) if (dynamic_cast<const T*>(child->Master) != nullptr) found.push_back(child);

			if (depth > 0)
			{
				for (MyTreeNode* child : this->Children)
				{
					const std::vector<const MyGrammarParseTree::MyTreeNode*>& results = child->FindAllOfType<T>(depth - 1);
					found.insert(found.end(), results.begin(), results.end());
				}
			}

			return found;
		}

		std::vector<const MyTreeNode*> ParentStack() const;

		MyTreeNode* Finalize(bool matched, bool fully_matched, size_t match, const std::vector<MyToken>& tokens);

		std::vector<const MyTreeNode*> DeepestFullyMatchedNodes() const;
		std::vector<const MyTreeNode*> GetLongestSuccessfullBranch() const;
		std::vector<const MyTreeNode*> GetLongestTerminalBranch() const;

		std::vector<const MyTreeNode*> DeepestFullyMatchedNodes(size_t& depth) const;
		std::vector<const MyTreeNode*> GetLongestSuccessfullBranch(size_t& length) const;
		std::vector<const MyTreeNode*> GetLongestTerminalBranch(size_t& length) const;

		friend std::ostream& operator<< (std::ostream& os, const MyGrammarParseTree::MyTreeNode& node);
	};
private:
	std::set<MyTreeNode*, std::less<>> AllNodes;
public:
	MyTreeNode* Root = nullptr;

	MyGrammarParseTree();
	MyGrammarParseTree(const MyGrammarParseTree&) = delete;
	MyGrammarParseTree(MyGrammarParseTree&& src) noexcept;
	~MyGrammarParseTree();

	void Append(MyTreeNode* parent, MyGrammarParseTree& tree);

	void Remove(const MyTreeNode** child);

	void Clear();

	MyTreeNode* Clone(const MyTreeNode* node);

	MyTreeNode* AddNode(MyTreeNode* parent, const MyGrammarNode* node);

	std::vector<const MyTreeNode*> DeepestFullyMatchedNodes() const;

	std::vector<MyTreeNode*> Endpoints() const;

	std::vector<const MyTreeNode*> GetLongestSuccessfullBranch() const;
	std::vector<const MyTreeNode*> GetLongestTerminalBranch() const;

	friend std::ostream& operator<< (std::ostream& os, const MyGrammarParseTree& node);
};

class MyGrammarNode
{
private:
	const std::string Name;
protected:
	const bool Required;
	const int8_t Priority = 0;
public:
	MyGrammarNode(const std::string& name, bool required = true, int8_t priority = 0);

	virtual void GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const;

	virtual void GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const;

	virtual void GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const;

	void GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes) const;

	void GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes) const;

	void GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, size_t index) const;

	bool IsRequired() const;

	int8_t GetPriority() const;

	virtual MyGrammarParseTree::MyTreeNode* Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const;

	virtual const MyGrammarNode* FirstNode() const;

	const std::string& GetName() const;
};

class MyTerminalGrammarNode : public MyGrammarNode
{
private:
	const MyToken Value;
public:
	MyTerminalGrammarNode(const std::string& name, const std::wstring& lexeme, const std::string& token, bool required = true, int8_t priority = 0);

	virtual void GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const override;

	virtual void GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const override;

	virtual void GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const override;

	virtual MyGrammarParseTree::MyTreeNode* Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const override;

	const MyToken& GetToken() const;
};

class MySingleGrammarNode : public MyGrammarNode
{
private:
	const std::string Node;
public:
	MySingleGrammarNode(const std::string& name, const std::string& node, bool required = true, int8_t priority = 0);

	virtual void GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const override;

	virtual void GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const override;

	virtual void GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const override;

	MyGrammarParseTree::MyTreeNode* Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const override;

	virtual const MyGrammarNode* FirstNode() const override;
};

class MyRepeatedGrammarNode : public MyGrammarNode
{
private:
	const std::string Node;
	const size_t LeastMatchCount;
public:
	MyRepeatedGrammarNode(const std::string& name, const std::string& node, size_t least_match_count = 1, int8_t priority = 0);

	virtual void GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const override;

	virtual void GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const override;

	virtual void GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const override;

	MyGrammarParseTree::MyTreeNode* Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const override;

	virtual const MyGrammarNode* FirstNode() const override;
};

class MyDelimitedGrammarNode : public MyGrammarNode
{
private:
	const std::string Node;
	const std::string Delimiter;
	const size_t LeastMatchCount;
public:
	MyDelimitedGrammarNode(const std::string& name, const std::string& node, const std::string& delimiter, size_t least_match_count = 1, int8_t priority = 0);

	virtual void GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const override;

	virtual void GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const override;

	virtual void GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const override;

	MyGrammarParseTree::MyTreeNode* Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const override;

	virtual const MyGrammarNode* FirstNode() const override;
};

class MyCompoundGrammarNode : public MyGrammarNode
{
protected:
	const std::vector<std::string> Nodes;
public:
	MyCompoundGrammarNode(const std::string& name, const std::vector<std::string>& nodes, bool required = true, int8_t priority = 0);

	virtual void GetTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const override;

	virtual void GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const override;

	virtual void GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const override;

	virtual const MyGrammarNode* FirstNode() const override;

	const std::vector<const MyGrammarNode*> GetChildren() const;
};

class MyBranchGrammarNode : public MyCompoundGrammarNode
{
public:
	MyBranchGrammarNode(const std::string& name, const std::vector<std::string>& nodes, bool required = true, int8_t priority = 0);

	virtual void GetFirstTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped) const override;

	virtual void GetNthTerminals(std::unordered_set<const MyGrammarNode*>& nodes, std::unordered_set<const MyGrammarNode*>& mapped, size_t index) const override;

	MyGrammarParseTree::MyTreeNode* Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const override;
};

class MySequencedGrammarNode : public MyCompoundGrammarNode
{
private:
	bool MatchAll;
	size_t PairCheck;
public:
	MySequencedGrammarNode(const std::string& name, const std::vector<std::string>& nodes, bool required = true, bool match_all = true, size_t pair_check = 0, int8_t priority = 0);

	MyGrammarParseTree::MyTreeNode* Match(const std::vector<MyToken>& tokens, size_t offset, MyGrammarParseTree* path, MyGrammarParseTree::MyTreeNode* parent, std::vector<const MyGrammarNode*>& stack) const override;
};

class MyGrammarParser
{
private:
	template <typename T, typename ...Args>
	static T* NewNode(const std::string& name, Args... arguments)
	{
		if (MyGrammarParser::Nodes.contains(name))
		{
			std::cerr << "DUPLICATE_NODE_NAME_" << name;
			throw std::runtime_error("Duplicate Node Name");
		}

		T* new_node = new T(name, arguments...);
		MyGrammarParser::Nodes[name] = new_node;
		return new_node;
	}
public:
	static std::map<std::string, MyGrammarNode*> Nodes;

	struct MyGrammarResult
	{
		bool Success;
		size_t Matched;
		MyGrammarParseTree TokenTree;
	};

	static void Load();

	static void Unload();

	static MyGrammarNode* GetNode(const std::string& name);

	template <typename T>
		requires std::is_base_of_v<MyGrammarNode, T>
	static T* GetNode(const std::string& name)
	{
		if (!MyGrammarParser::Nodes.contains(name))
		{
			std::cerr << "NO_SUCH_NODE_" << name << '\n';
			throw std::runtime_error("No such node");
		}
		T* node = dynamic_cast<T*>(MyGrammarParser::Nodes.at(name));
		if (node == nullptr) throw std::runtime_error("Invalid conversion");
		return node;
	}

	static std::wstring ReconstructString(const std::vector<std::pair<std::wstring, std::string>>& lexeme_tokens);
	static std::wstring ReconstructString(const std::vector<MyToken>& tokens);

	static MyGrammarResult Match(const std::vector<std::pair<std::wstring, std::string>>& lexeme_tokens);
};