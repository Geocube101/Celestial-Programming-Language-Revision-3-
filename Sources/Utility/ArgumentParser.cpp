#include "../../Headers/Utility/ArgumentParser.h"

#include <iostream>

#include "../../Headers/Utility/StandardUtil.h"

CommandLineArguments::CommandLineArguments() {}

void CommandLineArguments::Populate(const std::map<std::string, std::vector<std::string>>& argument_map)
{
	this->ArgumentMap = argument_map;
}

bool CommandLineArguments::HasArgument(const std::string& name) const
{
	return this->ArgumentMap.contains(name);
}

const std::vector<std::string>& CommandLineArguments::GetArgument(const std::string& name) const
{
	return this->ArgumentMap.at(name);
}

std::vector<std::string> CommandLineArguments::GetArgumentOrDefault(const std::string& name, const std::string& default_) const
{
	return (this->HasArgument(name)) ? this->GetArgument(name) : std::vector<std::string>({ default_ });
}
const std::vector<std::string>& CommandLineArguments::GetArgumentOrDefault(const std::string& name, const std::vector<std::string>& default_) const
{
	return (this->HasArgument(name)) ? this->GetArgument(name) : default_;
}

ArgumentParser::PositionalArgument::PositionalArgument(const std::string& name, const std::wstring& description) : Name(name), Description(description) {}

bool ArgumentParser::PositionalArgument::operator== (const PositionalArgument& other) const
{
	return this->Name == other.Name;
}

ArgumentParser::OptionalArgument::OptionalArgument(const std::string& name, const std::wstring& description, size_t nargs, const std::string& default_, const std::vector<std::string>& names) : Name(name), Description(description), Nargs(nargs), Default(default_), Names(names) {}

bool ArgumentParser::OptionalArgument::operator== (const OptionalArgument& other) const
{
	return this->Name == other.Name;
}

ArgumentParser::OptionalFlag::OptionalFlag(const std::string& name, const std::wstring& description, const std::vector<std::string>& names) : Name(name), Description(description), Names(names) {}

bool ArgumentParser::OptionalFlag::operator== (const OptionalArgument& other) const
{
	return this->Name == other.Name;
}

ArgumentParser::ArgumentGroup::ArgumentGroup(ArgumentParser* parser, const std::wstring& description, bool mutually_exclusive) : Parser(parser), Description(description), MutuallyExclusive(mutually_exclusive) {}

void ArgumentParser::ArgumentGroup::AddOptionalArgument(const std::string& name, const std::wstring& description, size_t nargs, const std::string& default_)
{
	if (this->Parser->HasArgument(name)) throw std::runtime_error("Duplicate argument name");
	else if (!name.starts_with("-")) throw std::runtime_error("Name not optional");
	OptionalArgument argument({ name, description, nargs, default_, {} });
	this->OptionalArguments.insert({ name, argument });
}

ArgumentParser::ArgumentParser(const std::string& executable, const std::wstring& description) : Executable(executable), Description(description)
{
	this->Groups.emplace_back(this, L"", false);
	this->AddOptionalArgument("--help", L"Displays argument help", 0, "", "-h");
}

void ArgumentParser::AddArgument(const std::string& name, const std::wstring& description)
{
	if (this->HasArgument(name)) throw std::runtime_error("Duplicate argument name");
	else if (name.starts_with("-")) throw std::runtime_error("Name optional");
	this->PositionalArguments.emplace_back(name, description);
}

void ArgumentParser::AddOptionalArgument(const std::string& name, const std::wstring& description, size_t nargs, const std::string& default_)
{
	this->Groups.front().AddOptionalArgument(name, description, nargs, default_);
}

void ArgumentParser::Parse(CommandLineArguments* output, const std::vector<std::string>& args) const
{
	if (std::find(args.begin(), args.end(), "--help") != args.end() || std::find(args.begin(), args.end(), "-h") != args.end())
	{
		std::wcout << this->GetHelp();
		std::exit(1);
	}

	size_t i, j;
	size_t positional_index = 0;
	std::map<std::string, std::vector<std::string>> argument_map;

	for (i = 0, j = args.size(); i < j; ++i)
	{
		const std::string& arg = args[i];

		if (arg.starts_with("-"))
		{
			const ArgumentGroup* src_group = nullptr;
			const OptionalArgument* argument_base = nullptr;
			const OptionalFlag* flag_base = nullptr;

			for (const ArgumentGroup& group : this->Groups)
			{
				for (auto& [_name, _arg] : group.OptionalArguments)
				{
					if (_arg.Name == arg || std::find(_arg.Names.begin(), _arg.Names.end(), arg) != _arg.Names.end())
					{
						src_group = &group;
						argument_base = &_arg;
						break;
					}
				}

				for (auto& [_name, _arg] : group.Flags)
				{
					if (_arg.Name == arg || std::find(_arg.Names.begin(), _arg.Names.end(), arg) != _arg.Names.end())
					{
						src_group = &group;
						flag_base = &_arg;
						break;
					}
				}
			}

			if (src_group == nullptr || (argument_base == nullptr && flag_base == nullptr))
			{
				std::wcout << std::format(L"\033[38;2;255;0;0mUnrecognized argument or flag - [ {} ]\n\033[0m\n{}\n", std::wstring(arg.begin(), arg.end()), this->GetHelp());
				std::exit(1);
			}
			else if (src_group->MutuallyExclusive)
			{
				for (auto& [_arg, _values] : argument_map)
				{
					if (_arg != arg && (src_group->OptionalArguments.contains(_arg) || src_group->Flags.contains(_arg)))
					{
						std::wcout << std::format(L"\033[38;2;255;0;0mCannot apply argument [ {} ] alongside argument [ {} ]\n\033[0m\n{}\n", std::wstring(arg.begin(), arg.end()), std::wstring(_arg.begin(), _arg.end()), this->GetHelp());
						std::exit(1);
					}
				}
			}

			if (argument_base != nullptr)
			{
				std::vector<std::string>& values = argument_map[argument_base->Name];

				if (argument_base->Nargs == 0xFFFF)
				{
					while (!args[++i].starts_with("-")) values.push_back(args[i]);
					--i;
				}
				else
				{
					for (size_t a = 1; a <= argument_base->Nargs; ++a, ++i)
					{
						if (i + a >= args.size() || args[i + a].starts_with("-"))
						{
							std::wcout << std::format(L"\033[38;2;255;0;0mArgument [ {} ] expects {:d} value(s), got {:d}\n\033[0m\n{}\n", std::wstring(arg.begin(), arg.end()), argument_base->Nargs, a - 1, this->GetHelp());
							std::exit(1);
						}

						values.push_back(args[i + a]);
					}
				}
			}
			else if (flag_base != nullptr)
			{
				std::vector<std::string>& values = argument_map[flag_base->Name];
				values.push_back(args[i]);
			}
		}
		else if (positional_index >= this->PositionalArguments.size())
		{
			std::wcout << std::format(L"\033[38;2;255;0;0mUnexpected argument - [ {} ]\n\033[0m\n{}\n", std::wstring(arg.begin(), arg.end()), this->GetHelp());
			std::exit(1);
		}
		else argument_map[this->PositionalArguments[positional_index++].Name] = { arg };
	}

	if (positional_index < this->PositionalArguments.size())
	{
		const std::string& arg = this->PositionalArguments[positional_index].Name;
		std::wcout << std::format(L"\033[38;2;255;0;mMissing argument - [ {} ]\n\033[0m\n{}\n", std::wstring(arg.begin(), arg.end()), this->GetHelp());
		std::exit(1);
	}

	if (output != nullptr) output->Populate(argument_map);
}

bool ArgumentParser::HasArgument(const std::string& name) const
{
	for (const PositionalArgument& argument : this->PositionalArguments) if (argument.Name == name) return true;
	for (const ArgumentGroup& group : this->Groups) if (group.OptionalArguments.contains(name)) return true;
	return false;
}

ArgumentParser::ArgumentGroup& ArgumentParser::AddArgumentGroup()
{
	this->Groups.emplace_back(this, L"", false);
	return this->Groups.back();
}
ArgumentParser::ArgumentGroup& ArgumentParser::AddArgumentGroup(const std::wstring& description, bool mutually_exclusive)
{
	this->Groups.emplace_back(this, description, mutually_exclusive);
	return this->Groups.back();
}

std::wstring ArgumentParser::GetHelp() const
{
	std::wstringstream sstream;
	sstream << std::format(L"Program \"{}\"\n", std::wstring(this->Executable.begin(), this->Executable.end()));
	if (!this->Description.empty()) sstream << std::format(L" - {}\n", this->Description);
	sstream << "\nPositional Arguments:\n";
	for (const PositionalArgument& argument : this->PositionalArguments) sstream << std::format(L"  {} - {}\n", std::wstring(argument.Name.begin(), argument.Name.end()), argument.Description);
	sstream << "\nOptional Arguments:\n";

	for (const ArgumentGroup& group : this->Groups)
	{
		if (&group == &this->Groups.front()) sstream << " ... Default group:\n";

		for (auto& [name, argument] : group.OptionalArguments)
		{
			sstream << " ...     " << std::wstring(name.begin(), name.end());
			for (const std::string& extra_name : argument.Names) sstream << ", " << std::wstring(extra_name.begin(), extra_name.end());
			if (argument.Description.empty()) sstream << " - \033[38;5;243mNo Description\033[0m";
			else sstream << std::format(L" - {}", argument.Description);

			switch (argument.Nargs)
			{
				case 0xFFFF:
					sstream << " (*)\n";
					break;
				case 0:
					sstream << " (FLAG)\n";
					break;
				case 1:
					sstream << '\n';
					break;
				default:
					sstream << std::format(L" ({:d})\n", argument.Nargs);
			}
		}
	}

	return sstream.str();
}