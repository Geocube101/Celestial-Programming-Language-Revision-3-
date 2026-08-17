#pragma once

#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

/// <summary>
/// Class responsible for tokenizing the input program string
/// </summary>
namespace Tokenizer
{
	/// <summary>
	/// A list of all prefixable operators
	/// </summary>
	const std::set<std::wstring> PREFIX_OPERATORS({
		L"*", L"&",
		L"~",
		L"!",
		L"+", L"-",
		L"++", L"--",
	});

	/// <summary>
	/// A list of all postfixable operators
	/// </summary>
	const std::set<std::wstring> POSTFIX_OPERATORS({
		L"!",
		L"~",
		L"++", L"--",
	});

	/// <summary>
	/// A list of binary operators
	/// </summary>
	const std::set<std::wstring> BINARY_OPERATORS({
		L"=",
		L"**=", L"*=", L"/=", L"+=", L"-=",
		L"&=", L"|=", L"^=",
		L"<<=", L">>=",
		L"**", L"*", L"/", L"+", L"-",
		L"&", L"|", L"^",
		L"<<", L">>",
		L"&&", L"||",
		L"==", L"!=", L"<=>", L"===",
		L".", L"::",
		L"<", L"<=", L">", L">=",
		L"?",
		L"??", L"??=",
		L"->",
	});

	/// <summary>
	/// A list of all keyword
	/// </summary>
	const std::set<std::wstring> KEYWORDS({
		L"break",
		L"celasm",
		L"class",
		L"constraint",
		L"delete",
		L"destroy",
		L"do",
		L"else",
		L"enum",
		L"false",
		L"for",
		L"forward",
		L"hold",
		L"if",
		L"import",
		L"lock",
		L"mutate",
		L"namespace",
		L"new",
		L"null",
		L"nullptr",
		L"operator",
		L"return",
		L"true",
		L"typedef",
		L"until",
		L"void",
		L"while",
		L"yield",
	});

	/// <summary>
	/// A list of all type qualifiers
	/// </summary>
	const std::set<std::wstring> TYPE_QUALIFIERS({
		L"atomic",
		L"autoref",
		L"concurrent",
		L"const",
		L"constexpr",
		L"explicit",
		L"immute",
		L"partial",
		L"prefix",
		L"postfix",
		L"readonly",
		L"signed",
		L"static",
		L"unsigned",
		L"positive",
		L"negative",
		L"virtual",
	});

	/// <summary>
	/// A list of all access qualifiers
	/// </summary>
	const std::set<std::wstring> ACCESS_QUALIFIERS({
		L"public",
		L"protected",
		L"private",
		L"filed",
		L"packaged"
	});

	/// <summary>
	/// A list of all class qualifiers
	/// </summary>
	const std::set<std::wstring> CLASS_QUALIFIERS({
		L"container",
		L"dynamic",
		L"iterator",
		L"static",
		L"template"
	});

	/// <summary>
	/// A list of all punctuation Tokens
	/// </summary>
	const std::set<std::wstring> PUNCUATION({
		L",",
		L":"
	});

	/// <summary>
	/// Checks if the specified lexeme is an operator
	/// </summary>
	/// <param name="token">The lexeme to check</param>
	/// <returns>True if an operator lexeme</returns>
	bool IsOperator(const std::wstring& token);

	/// <summary>
	/// Tokenizes the input file stream to a list of lexemes and Tokens
	/// </summary>
	/// <param name="file">The input file to tokenize</param>
	/// <returns>A list if lexeme token pairs</returns>
	std::vector<std::pair<std::wstring, std::string>> Tokenize(std::wistream& stream);
}

namespace Lexer
{
	std::tuple<std::wstring, std::wstring, std::wstring, std::wstring, std::wstring> ParseFloatingPointValue(const std::wstring& value);
}