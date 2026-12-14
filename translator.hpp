#pragma once
#include <string_view>
#include <string>
#include <vector>
#include <unordered_map>
#include <cctype>
#include <iostream>
#include <algorithm>

namespace translator {
	enum class TokenType {
		add, // include

		int8, // integers
		int16,
		int32,
		int64,
		uint8,
		uint16,
		uint32,
		uint64,

		char_t, // char
		bool_t,// bool

		string, // std::string
		getline,

		vector, // vector functions
		vec_assign,
		clear,
		begin,
		end,

		kw_input, // IO
		kw_output,

		identifier,
		lparen,
		rparen,
		lbrace,
		rbrace,
		semicolon,
		assign,
		plus,
		minus,
		shift_left,
		shift_right,
		dot,
		comma,
		arrow_left,
		arrow_right,
		string_lit,
		slash,
		back_slash,
		kw_return
	};

	struct Token {
		TokenType type;
		std::string value;
	};

	static const std::unordered_map<std::string_view, TokenType> keywords = {
		{"add", TokenType::add},
		{"return", TokenType::kw_return},

		{"int8", TokenType::int8},
		{"int16", TokenType::int16},
		{"int32", TokenType::int32},
		{"int64", TokenType::int64},
		{"uint8", TokenType::uint8},
		{"uint16", TokenType::uint16},
		{"uint32", TokenType::uint32},
		{"uint64", TokenType::uint64},
		{"char", TokenType::char_t},
		{"bool", TokenType::bool_t},

		{"string", TokenType::string},
		{"getline", TokenType::getline},

		{"vector", TokenType::vector},
		{"assign", TokenType::vec_assign},
		{"begin", TokenType::begin},
		{"end", TokenType::end},

		{"clear", TokenType::clear},

		{"input", TokenType::kw_input},
		{"output", TokenType::kw_output},

		{"(", TokenType::lparen},
		{")", TokenType::rparen},
		{"{", TokenType::lbrace},
		{"}", TokenType::rbrace},
		{";", TokenType::semicolon},
		{"=", TokenType::assign},
		{"+", TokenType::plus},
		{"-", TokenType::minus},
		{"<<", TokenType::shift_left},
		{">>", TokenType::shift_right},
		{".", TokenType::dot},
		{",", TokenType::comma},
		{"<", TokenType::arrow_left},
		{">", TokenType::arrow_right},
		{"/", TokenType::slash},
		{"\\", TokenType::back_slash}
	};

	static const std::vector<TokenType> functions = {
		TokenType::getline,
		TokenType::vec_assign,
		TokenType::clear,
		TokenType::begin,
		TokenType::end
	};

	static const std::unordered_map<TokenType, std::string_view> translated_kw = {
		{TokenType::add, "#include"},
		{TokenType::kw_return, "return"},
		{TokenType::int8, "std::int8_t"},
		{TokenType::int16, "std::int16_t"},
		{TokenType::int32, "std::int32_t"},
		{TokenType::int64, "std::int64_t"},
		{TokenType::uint8, "std::uint8_t"},
		{TokenType::uint16, "std::uint16_t"},
		{TokenType::uint32, "std::uint32_t"},
		{TokenType::uint64, "std::uint64_t"},
		{TokenType::char_t, "char"},
		{TokenType::bool_t, "bool"},

		{TokenType::string, "std::string"},
		{TokenType::getline, "std::getline"},

		{TokenType::vector, "std::vector"},
		{TokenType::vec_assign, "assign"},
		{TokenType::clear, "clear"},
		{TokenType::begin, "begin"},
		{TokenType::end, "end"},

		{TokenType::kw_input, "std::cin"},
		{TokenType::kw_output, "std::cout"},

		{TokenType::lparen, "("},
		{TokenType::rparen, ")"},
		{TokenType::lbrace, "{"},
		{TokenType::rbrace, "}"},
		{TokenType::semicolon, ";"},
		{TokenType::assign, "="},
		{TokenType::plus, "+"},
		{TokenType::minus, "-"},
		{TokenType::shift_left, "<<"},
		{TokenType::shift_right, ">>"},
		{TokenType::dot, "."},
		{TokenType::comma, ","},
		{TokenType::arrow_left, "<"},
		{TokenType::arrow_right, ">"},
		{TokenType::slash, "/"},
	};
	std::vector<Token> tokenize(std::string_view source) {
		std::vector<Token> tokens;
		std::string current;

		for (size_t i = 0; i < source.size(); i++) {
			char c = source[i];
			bool is_word_char = std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '#';

			switch (source[i]) {
				case '{':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::lbrace, "{" });

					break;
				case '}':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::rbrace, "}" });

					break;
				case '(':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::lparen, "(" });

					break;
				case ')':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::rparen, ")" });

					break;
				case '>':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					if (i + 1 < source.size() && source[i + 1] == '>') {
						tokens.push_back({ TokenType::shift_right, ">>" });
						i++;
					} else {
						tokens.push_back({ TokenType::arrow_right, ">" });
					}

					break;
				case '<':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					if (i + 1 < source.size() && source[i + 1] == '<') {
						tokens.push_back({ TokenType::shift_left, "<<" });
						i++;
					} else {
						tokens.push_back({ TokenType::arrow_left, "<" });
					}

					break;
				case '+':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::plus, "+" });

					break;
				case '-':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::minus, "-" });

					break;
				case '=':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::assign, "=" });

					break;
				case '"': {
						if (!current.empty()) {
							auto it = keywords.find(current);
							TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;
							tokens.push_back({ type, current });
							current.clear();
						}

						std::string lit = "\"";
						bool closed = false;
						i++;

						while (i < source.size()) {
							if (source[i] == '\\' && i + 1 < source.size()) {
								lit += source[i];
								lit += source[i + 1];
								i += 2;
							} else if (source[i] == '"') {
								lit += '"';
								closed = true;
								break;
							} else {
								lit += source[i];
								i++;
							}
						}

						if (!closed) {
							std::cerr << "Compilation Error: unclosed string literal\n";
							return {};
						}

						tokens.push_back({ TokenType::string_lit, lit });
						break;
					}
				case '/':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::slash, "/" });

					break;
				case '\\':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::back_slash, "\\" });

					break;
				case ';':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::semicolon, ";" });

					break;
				case '.':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::dot, "." });

					break;
				case ',':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}

					tokens.push_back({ TokenType::comma, "," });

					break;
				case '\n':
				case ' ':
				case '\t':
					if (!current.empty()) {
						auto it = keywords.find(current);
						TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;


						tokens.push_back({ type, current });
						current.clear();
					}
					break;
				default:
					if (is_word_char) {
						current += c;
					} else {
						std::cerr << "Compilation Error: unexpected characer\n";
						return {};
					}

			}
		}
		if (!current.empty()) {
			auto it = keywords.find(current);
			TokenType type = (it != keywords.end()) ? it->second : TokenType::identifier;
			tokens.push_back({ type, current });
		}

		return tokens;
	}

	std::string translate(std::vector<Token> tokens) {
		std::string headers;
		std::string code;

		for (size_t i = 0; i < tokens.size(); i++) {
			if (tokens[i].type == TokenType::add || tokens[i].value == "#include") {
				if (i + 3 < tokens.size() &&
					tokens[i + 1].type == TokenType::arrow_left &&
					tokens[i + 2].type == TokenType::identifier &&
					tokens[i + 3].type == TokenType::arrow_right) {

					headers += "#include <" + tokens[i + 2].value + ">\n";
					i += 3;
					continue;
				} else {
					std::cerr << "Compilation error:\n\tInvalid #include syntax.\n";
					return "null";
				}
			}

			size_t j;
			auto it = translated_kw.find(tokens[i].type);
			bool if_switch = false;

			switch (tokens[i].type) {
				case TokenType::dot:
					code += ".";
					if_switch = true;
					break;
				case TokenType::comma:
					code += ", ";
					if_switch = true;
					break;
				default:
					if_switch = false;
			}

			if (if_switch) {
				continue;
			}

			if (it != translated_kw.end()) {
				auto isfunction = std::find(functions.begin(), functions.end(), tokens[i].type);
				if (isfunction != functions.end()) {
					if (i + 1 < tokens.size() && tokens[i + 1].type == TokenType::lparen) {
						if (!code.empty() && code.back() == ' ' && code.size() >= 2 && code[code.size() - 2] == '.') {
							code.pop_back();
						}
						code += it->second;
					} else {
						std::cerr << "Compilation error:\n\tExpected '(' after function.\n";
						return "null";
					}
				} else {
					code += it->second;
					code += " ";
				}
			} else if (tokens[i].type == TokenType::identifier || tokens[i].type == TokenType::string_lit) {
				code += tokens[i].value;
				code += " ";
			}
		}
		return headers + "\nint main() {\n" + code + "\n}\n";
	}
}