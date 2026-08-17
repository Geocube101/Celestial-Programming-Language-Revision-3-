#pragma once

#include <string>
#include <vector>
#include <map>
#include <stdexcept>

class CommandLineArguments
{
private:
	std::map<std::string, std::vector<std::string>> ArgumentMap;
public:
	CommandLineArguments();

	void Populate(const std::map<std::string, std::vector<std::string>>& argument_map);

	bool HasArgument(const std::string& name) const;

	const std::vector<std::string>& GetArgument(const std::string& name) const;

	std::vector<std::string> GetArgumentOrDefault(const std::string& name, const std::string& default_) const;
	const std::vector<std::string>& GetArgumentOrDefault(const std::string& name, const std::vector<std::string>& default_) const;
};

class ArgumentParser
{
private:
	struct PositionalArgument
	{
		std::string Name;
		std::wstring Description;

		bool operator== (const PositionalArgument& other) const;

		PositionalArgument(const std::string& name, const std::wstring& description);
	};

	struct OptionalArgument
	{
		size_t Nargs = 1;
		std::string Default;
		std::string Name;
		std::wstring Description;
		std::vector<std::string> Names;

		OptionalArgument(const std::string& name, const std::wstring& description, size_t nargs, const std::string& default_, const std::vector<std::string>& names);

		bool operator== (const OptionalArgument& other) const;
	};

	struct OptionalFlag
	{
		std::string Name;
		std::wstring Description;
		std::vector<std::string> Names;

		OptionalFlag(const std::string& name, const std::wstring& description, const std::vector<std::string>& names);

		bool operator== (const OptionalArgument& other) const;
	};

	struct ArgumentGroup
	{
		bool MutuallyExclusive = false;
		ArgumentParser* Parser;
		std::wstring Description;
		std::map<std::string, OptionalArgument> OptionalArguments;
		std::map<std::string, OptionalFlag> Flags;

		ArgumentGroup(ArgumentParser* parser, const std::wstring& description, bool mutually_exclusive);

		template <typename ...Names>
			requires(std::convertible_to<Names..., std::string>)
		void AddOptionalArgument(const std::string& name, const std::wstring& description = L"", size_t nargs = 1, const std::string& default_ = "", Names... names)
		{
			if (this->Parser->HasArgument(name)) throw std::runtime_error("Duplicate argument name");
			else if (!name.starts_with("-")) throw std::runtime_error("Name not optional");
			std::vector<std::string> extra_names({ names... });
			OptionalArgument argument({ name, description, nargs, default_, extra_names });
			this->OptionalArguments.insert({ name, argument });
		}

		template <typename ...Names>
			requires(std::convertible_to<Names..., std::string>)
		void AddFlag(const std::string& name, const std::wstring& description = L"", Names... names)
		{
			if (this->Parser->HasArgument(name)) throw std::runtime_error("Duplicate argument name");
			else if (!name.starts_with("-")) throw std::runtime_error("Name not optional");
			std::vector<std::string> extra_names({ names... });
			OptionalFlag flag({ name, description, extra_names });
			this->Flags.insert({ name, flag });
		}

		void AddOptionalArgument(const std::string& name, const std::wstring& description = L"", size_t nargs = 1, const std::string& default_ = "");
	};

	std::string Executable;
	std::wstring Description;
	std::vector<PositionalArgument> PositionalArguments;
	std::vector<ArgumentGroup> Groups;

	bool HasArgument(const std::string& name) const;
public:
	ArgumentParser(const std::string& executable, const std::wstring& description = L"");

	void AddArgument(const std::string& name, const std::wstring& description = L"");

	template <typename ...Names>
		requires(std::convertible_to<Names..., std::string>)
	void AddOptionalArgument(const std::string& name, const std::wstring& description = L"", size_t nargs = 1, const std::string& default_ = "", Names... names)
	{
		this->Groups.front().AddOptionalArgument(name, description, nargs, default_, names...);
	}

	void AddOptionalArgument(const std::string& name, const std::wstring& description = L"", size_t nargs = 1, const std::string& default_ = "");

	template <typename ...Names>
		requires(std::convertible_to<Names..., std::string>)
	void AddFlag(const std::string& name, const std::wstring& description = L"", Names... names)
	{
		this->Groups.front().AddFlag(name, description, names...);
	}

	void Parse(CommandLineArguments* output, const std::vector<std::string>& args) const;

	ArgumentGroup& AddArgumentGroup();
	ArgumentGroup& AddArgumentGroup(const std::wstring& description, bool mutually_exclusive = false);

	std::wstring GetHelp() const;
};