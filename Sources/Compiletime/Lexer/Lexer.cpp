#include "../../../Headers/Compiletime/Lexer/Lexer.h"

#include <algorithm>
#include <cwctype>

#include "../../../Headers/Utility/StandardUtil.h"

/* Tokenizer */
std::vector<std::pair<std::wstring, std::string>> Tokenizer::Tokenize(std::wistream& stream)
{
	std::string symbols("`~!@#$%^&*-=+\\|/?:,<.>()[]{}");
	std::string ind_symbols("~!@*,.()[]{}");
	std::vector<std::wstring> lexemes;
	std::wstring lexeme;
	wchar_t w;
	wchar_t lw;
	wchar_t nw;
	wchar_t isstring = 0;
	bool multicomment = false;
	bool comment = false;

	while ((w = stream.get()) != 0xFFFF)
	{
		bool is_w_symbol = std::find(symbols.begin(), symbols.end(), w) != symbols.end();
		bool is_lw_symbol = std::find(symbols.begin(), symbols.end(), lw) != symbols.end();
		bool is_w_ind_symbol = std::find(ind_symbols.begin(), ind_symbols.end(), w) != ind_symbols.end();
		nw = stream.peek();

		if (isstring == 0 && w == L'/' && nw == L'*') multicomment = true;
		else if (multicomment && w == L'/' && lw == L'*') multicomment = false;
		else if (isstring == 0 && w == L'/' && nw == L'/') comment = true;
		else if (comment && w == L'\n')
		{
			comment = false;
			lexemes.emplace_back(1, w);
		}
		else if (multicomment || comment);
		else if (w == L'\n')
		{
			if (!lexeme.empty()) lexemes.push_back(lexeme);
			lexemes.emplace_back(1, w);
			lexeme.clear();
		}
		else if (w == L';' && isstring == 0)
		{
			if (!lexeme.empty()) lexemes.push_back(lexeme);
			lexemes.emplace_back(1, w);
			lexeme.clear();
		}
		else if (isstring == 0 && std::isspace(w))
		{
			if (!lexeme.empty()) lexemes.push_back(lexeme);
			lexeme.clear();
		}
		else if (w == L'"' || w == L'\'')
		{
			if (w == isstring && lw != L'\\')
			{
				isstring = 0;
				lexeme.push_back(w);
				lexemes.push_back(lexeme);
				lexeme.clear();
			}
			else if (isstring == 0)
			{
				isstring = w;
				if (!lexeme.empty()) lexemes.push_back(lexeme);
				lexeme.clear();
				lexeme.push_back(w);
			}
			else lexeme.push_back(w);
		}
		else if (isstring != 0) lexeme.push_back(w);
		else if (!lexeme.empty() && std::iswdigit(lexeme.front()) && (w == L'.' || w == L'e')) lexeme.push_back(w);
		else if (!lexeme.empty() && std::iswdigit(lexeme.front()) && std::iswdigit(w)) lexeme.push_back(w);
		else if (is_w_ind_symbol)
		{
			if (!lexeme.empty()) lexemes.push_back(lexeme);
			lexemes.emplace_back(1, w);
			lexeme.clear();
		}
		else if (is_w_symbol && !is_lw_symbol)
		{
			if (!lexeme.empty()) lexemes.push_back(lexeme);
			lexeme.clear();
			lexeme.push_back(w);
		}
		else if (!is_w_symbol && is_lw_symbol)
		{
			if (!lexeme.empty()) lexemes.push_back(lexeme);
			lexeme.clear();
			lexeme.push_back(w);
		}
		else lexeme.push_back(w);

		lw = w;
	}

	if (!lexeme.empty()) lexemes.push_back(lexeme);
	lexeme.clear();
	std::vector<std::pair<std::wstring, std::string>> lexeme_tokens;

	for (size_t i = 0; i < lexemes.size(); ++i)
	{
		const std::wstring& lexeme = lexemes[i];

		if (lexeme == L"\n") lexeme_tokens.emplace_back(lexeme, "NEWLINE");
		else if (lexeme == L";") lexeme_tokens.emplace_back(lexeme, "ENDLINE");
		else if (lexeme == L"(") lexeme_tokens.emplace_back(lexeme, "OPEN_PARENTHESIS");
		else if (lexeme == L")") lexeme_tokens.emplace_back(lexeme, "CLOSE_PARENTHESIS");
		else if (lexeme == L"[") lexeme_tokens.emplace_back(lexeme, "OPEN_SQUARE");
		else if (lexeme == L"]") lexeme_tokens.emplace_back(lexeme, "CLOSE_SQUARE");
		else if (lexeme == L"{") lexeme_tokens.emplace_back(lexeme, "OPEN_CURLY");
		else if (lexeme == L"}") lexeme_tokens.emplace_back(lexeme, "CLOSE_CURLY");
		else if (lexeme.front() == '"' && lexeme.back() == '"') lexeme_tokens.emplace_back(lexeme, "STRING_LITERAL");
		else if (lexeme.front() == '\'' && lexeme.back() == '\'') lexeme_tokens.emplace_back(lexeme, "CHAR_LITERAL");
		else if (lexeme.starts_with(L"0b") || lexeme.starts_with(L"0B")) lexeme_tokens.emplace_back(lexeme, "INTEGER2_LITERAL");
		else if (lexeme.starts_with(L"0o") || lexeme.starts_with(L"0O")) lexeme_tokens.emplace_back(lexeme, "INTEGER8_LITERAL");
		else if (lexeme.starts_with(L"0x") || lexeme.starts_with(L"0X")) lexeme_tokens.emplace_back(lexeme, "INTEGER16_LITERAL");
		else if (std::isdigit(lexeme.front()) && (std::find(lexeme.begin(), lexeme.end(), '.') != lexeme.end() || std::find(lexeme.begin(), lexeme.end(), 'e') != lexeme.end() || std::find(lexeme.begin(), lexeme.end(), 'E') != lexeme.end())) lexeme_tokens.emplace_back(lexeme, "FLOAT_LITERAL");
		else if (std::isdigit(lexeme.front())) lexeme_tokens.emplace_back(lexeme, "INTEGER10_LITERAL");
		else if (KEYWORDS.contains(lexeme)) lexeme_tokens.emplace_back(lexeme, "KEYWORD");
		else if (TYPE_QUALIFIERS.contains(lexeme)) lexeme_tokens.emplace_back(lexeme, "TYPE_QUALIFIER");
		else if (ACCESS_QUALIFIERS.contains(lexeme)) lexeme_tokens.emplace_back(lexeme, "ACCESS_QUALIFIER");
		else if (CLASS_QUALIFIERS.contains(lexeme)) lexeme_tokens.emplace_back(lexeme, "CLASS_QUALIFIER");
		else if (PUNCUATION.contains(lexeme)) lexeme_tokens.emplace_back(lexeme, "PUNCUATION");
		else if (lexeme == L"::" || lexeme == L".") lexeme_tokens.emplace_back(lexeme, "ATTR_OPERATOR");
		else if (IsOperator(lexeme)) lexeme_tokens.emplace_back(lexeme, "OPERATOR");
		else if (lexeme == L"<>")
		{
			lexeme_tokens.emplace_back(lexeme.substr(0, 1), "OPERATOR");
			lexeme_tokens.emplace_back(lexeme.substr(1, 1), "OPERATOR");
		}
		else lexeme_tokens.emplace_back(lexeme, "IDENTIFIER");
	}
	
	if (lexeme_tokens.empty() || (lexeme_tokens.back().second != "ENDLINE" && lexeme_tokens.back().second != "NEWLINE")) lexeme_tokens.push_back({ L"\n", "NEWLINE"});
	return lexeme_tokens;
}

bool Tokenizer::IsOperator(const std::wstring& token)
{
	return BINARY_OPERATORS.contains(token) || PREFIX_OPERATORS.contains(token) || POSTFIX_OPERATORS.contains(token);
}

/* Lexer */
std::tuple<std::wstring, std::wstring, std::wstring, std::wstring, std::wstring> Lexer::ParseFloatingPointValue(const std::wstring& str)
{
	std::wstring base;
	std::wstring decm;
	std::wstring exp_base;
	std::wstring exp_decm;
	std::wstring converter;

	if (str.length() == 0) throw std::invalid_argument("Not a decimal");
	else
	{
		for (wchar_t c : str)
		{
			if (exp_decm.length() > 0 && isdigit(c)) exp_decm += c;
			else if (exp_base.length() > 0 && isdigit(c)) exp_base += c;
			else if (decm.length() > 0 && isdigit(c)) decm += c;
			else if (isdigit(c) && converter.length() > 0) throw std::invalid_argument("Not a decimal");

			else if (c == '.' && exp_decm.length() > 0) throw std::invalid_argument("Not a decimal");
			else if (c == '.' && decm.length() > 0 && exp_base.length() == 0) throw std::invalid_argument("Not a decimal");

			else if (c == 'e' && exp_base.length() > 0) throw std::invalid_argument("Not a decimal");
			else if (c == 'e' && exp_decm.length() > 0) throw std::invalid_argument("Not a decimal");

			else if (c == '.' && exp_base.length() > 0) exp_decm += c;
			else if (c == '.') decm += c;
			else if (c == 'e') exp_base += c;

			else if (!isdigit(c)) converter += c;
			else base += c;
		}
	}

	return { base, (decm.length() > 0) ? decm.substr(1) : L"0", (exp_base.length() > 0) ? exp_base.substr(1) : L"1", (exp_decm.length() > 0) ? exp_decm.substr(1) : L"0", converter };
}