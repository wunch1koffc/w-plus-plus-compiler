#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <string>
#include <algorithm>
#include <vector>
#include <fstream>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <stdexcept>
#include <cctype>
#include <cstdio>

#ifdef _WIN32
constexpr const char* OS_NAME = "windows";
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#elif defined(__linux__)
constexpr const char* OS_NAME = "linux";
#include <fcntl.h>
#include <unistd.h>
#else
constexpr const char* OS_NAME = "unknown";
#endif

constexpr const char* WPP_VERSION = "1.0.0";

namespace wpp {

enum class TokenType {
    Identifier, Number, String, Char, Operator, Punctuation, EndOfFile
};

struct Token {
    TokenType type;
    std::string value;
    int line;
};

class Lexer {
    std::string src;
    size_t pos = 0;
    int line = 1;

public:
    Lexer(std::string source) : src(std::move(source)) {}

    std::vector<Token> tokenize() {
        std::vector<Token> tokens;
        while (pos < src.size()) {
            char c = src[pos];

            if (c == '\n') {
                line++;
                pos++;
                continue;
            }
            if (c == ' ' || c == '\t' || c == '\r') {
                pos++;
                continue;
            }
            if (c == '/' && pos + 1 < src.size() && src[pos + 1] == '/') {
                while (pos < src.size() && src[pos] != '\n') pos++;
                continue;
            }
            if (c == '/' && pos + 1 < src.size() && src[pos + 1] == '*') {
                int startLine = line;
                pos += 2;
                while (pos + 1 < src.size() && !(src[pos] == '*' && src[pos + 1] == '/')) {
                    if (src[pos] == '\n') line++;
                    pos++;
                }
                if (pos + 1 >= src.size()) {
                    throw std::runtime_error("Line " + std::to_string(startLine) + ": unterminated block comment");
                }
                pos += 2;
                continue;
            }
            if (c == '"') {
                std::string str = "\"";
                int startLine = line;
                pos++;
                while (pos < src.size() && src[pos] != '"') {
                    if (src[pos] == '\n') line++;
                    if (src[pos] == '\\' && pos + 1 < src.size()) {
                        str += src[pos++];
                    }
                    str += src[pos++];
                }
                if (pos >= src.size()) {
                    throw std::runtime_error("Line " + std::to_string(startLine) + ": unterminated string literal");
                }
                str += '"';
                pos++;
                tokens.push_back({TokenType::String, str, startLine});
                continue;
            }
            if (c == '\'') {
                std::string ch = "'";
                int startLine = line;
                pos++;
                if (pos < src.size() && src[pos] == '\\' && pos + 1 < src.size()) {
                    ch += src[pos++];
                }
                if (pos < src.size()) {
                    ch += src[pos++];
                }
                if (pos >= src.size() || src[pos] != '\'') {
                    throw std::runtime_error("Line " + std::to_string(startLine) + ": invalid character literal");
                }
                ch += '\'';
                pos++;
                tokens.push_back({TokenType::Char, ch, startLine});
                continue;
            }
            if (isdigit(static_cast<unsigned char>(c))) {
                std::string num;
                while (pos < src.size() && (isdigit(static_cast<unsigned char>(src[pos])) || src[pos] == '.' || src[pos] == 'f')) {
                    num += src[pos++];
                }
                tokens.push_back({TokenType::Number, num, line});
                continue;
            }
            if (isalpha(static_cast<unsigned char>(c)) || c == '_') {
                std::string id;
                while (pos < src.size() && (isalnum(static_cast<unsigned char>(src[pos])) || src[pos] == '_')) {
                    id += src[pos++];
                }
                tokens.push_back({TokenType::Identifier, id, line});
                continue;
            }
            if (pos + 1 < src.size()) {
                std::string two = src.substr(pos, 2);
                if (two == "==" || two == "!=" || two == "<=" || two == ">=" ||
                    two == "&&" || two == "||" || two == "++" || two == "--" ||
                    two == "+=" || two == "-=" || two == "*=" || two == "/=" ||
                    two == "->" || two == "::" || two == "<<" || two == ">>") {
                    tokens.push_back({TokenType::Operator, two, line});
                    pos += 2;
                    continue;
                }
            }
            std::string single(1, c);
            TokenType type = (std::string("+-*/%=&|!<>.").find(c) != std::string::npos)
                             ? TokenType::Operator : TokenType::Punctuation;
            tokens.push_back({type, single, line});
            pos++;
        }
        tokens.push_back({TokenType::EndOfFile, "", line});
        return tokens;
    }
};

class SymbolTable {
    std::vector<std::unordered_map<std::string, std::string>> scopes;
    std::unordered_set<std::string> customTypes;

public:
    SymbolTable() {
        enterScope();
    }

    void enterScope() {
        scopes.emplace_back();
    }

    void exitScope() {
        if (scopes.size() > 1) scopes.pop_back();
    }

    void registerType(const std::string& typeName) {
        customTypes.insert(typeName);
    }

    bool isCustomType(const std::string& typeName) const {
        return customTypes.count(typeName) > 0;
    }

    void declare(const std::string& name, const std::string& type, int line) {
        if (scopes.back().count(name)) {
            throw std::runtime_error("Semantic error [line " + std::to_string(line) + "]: redeclaration of '" + name + "'");
        }
        scopes.back()[name] = type;
    }
};

struct ASTNode {
    virtual ~ASTNode() = default;
    virtual std::string generateCpp(int indent = 0) const = 0;

protected:
    static std::string tabs(int indent) {
        return std::string(indent, '\t');
    }
};

struct StatementNode : public ASTNode {
    std::string code;
    StatementNode(std::string c) : code(std::move(c)) {}
    std::string generateCpp(int indent = 0) const override {
        return tabs(indent) + code;
    }
};

struct BlockNode : public ASTNode {
    std::string header;
    std::vector<std::unique_ptr<ASTNode>> statements;

    BlockNode(std::string h) : header(std::move(h)) {}

    std::string generateCpp(int indent = 0) const override {
        std::string res = tabs(indent) + header + " {\n";
        for (const auto& stmt : statements) {
            res += stmt->generateCpp(indent + 1) + "\n";
        }
        res += tabs(indent) + "}";
        return res;
    }
};

struct StructNode : public ASTNode {
    std::string name;
    std::vector<std::unique_ptr<ASTNode>> fields;

    StructNode(std::string n) : name(std::move(n)) {}

    std::string generateCpp(int indent = 0) const override {
        std::string res = tabs(indent) + "struct " + name + " {\n";
        for (const auto& field : fields) {
            res += field->generateCpp(indent + 1) + "\n";
        }
        res += tabs(indent) + "};\n";
        return res;
    }
};

struct FunctionNode : public ASTNode {
    std::string signature;
    std::vector<std::unique_ptr<ASTNode>> body;

    std::string generateCpp(int indent = 0) const override {
        std::string res = tabs(indent) + signature + " {\n";
        for (const auto& stmt : body) {
            res += stmt->generateCpp(indent + 1) + "\n";
        }
        res += tabs(indent) + "}\n";
        return res;
    }
};

struct ProgramNode {
    std::string headers;
    std::vector<std::unique_ptr<StructNode>> structs;
    std::vector<std::unique_ptr<FunctionNode>> functions;
    std::vector<std::unique_ptr<ASTNode>> mainBody;
};

class Parser {
    std::vector<Token> tokens;
    size_t pos = 0;
    SymbolTable symbols;

    std::unordered_map<std::string, std::string> typeAndKeywords = {
        {"int8", "int8_t"}, {"int16", "int16_t"}, {"int32", "int"}, {"int64", "long long"},
        {"uint8", "uint8_t"}, {"uint16", "uint16_t"}, {"uint32", "unsigned int"}, {"uint64", "unsigned long long"},
        {"float32", "float"}, {"double32", "float"}, {"float64", "double"}, {"double64", "double"},
        {"string", "std::string"}, {"bool", "bool"}, {"char", "char"}, {"void", "void"},
        {"auto", "auto"}, {"const", "const"},
        {"success", "0"}, {"failure", "1"}, {"null", "nullptr"},
        {"and", "&&"}, {"or", "||"}, {"not", "!"},
        {"vector", "std::vector"}, {"map", "std::unordered_map"}, {"pair", "std::pair"}
    };

    std::unordered_set<std::string> baseTypes = {
        "int8", "int16", "int32", "int64",
        "uint8", "uint16", "uint32", "uint64",
        "float32", "double32", "float64", "double64",
        "string", "bool", "char", "auto", "vector", "map", "pair"
    };

    const Token& peek(size_t offset = 0) const {
        if (pos + offset < tokens.size()) return tokens[pos + offset];
        return tokens.back();
    }

    Token consume() {
        return tokens[pos++];
    }

    bool match(const std::string& val) {
        if (peek().value == val) {
            consume();
            return true;
        }
        return false;
    }

    void expect(const std::string& val, const std::string& errMsg) {
        if (!match(val)) {
            throw std::runtime_error("Syntax error [line " + std::to_string(peek().line) + "]: " + errMsg + " (found '" + peek().value + "')");
        }
    }

    bool isTypeToken(const std::string& val) const {
        return baseTypes.count(val) > 0 || symbols.isCustomType(val);
    }

    std::string mapToken(const Token& t) {
        if (typeAndKeywords.count(t.value)) return typeAndKeywords[t.value];
        return t.value;
    }

    std::vector<std::string> parseArgumentList() {
        std::vector<std::string> args;
        if (peek().value == ")") return args;
        while (peek().type != TokenType::EndOfFile) {
            args.push_back(parseExpression({",", ")"}));
            if (!match(",")) break;
        }
        return args;
    }

    std::string parseExpression(const std::vector<std::string>& stopTokens) {
        std::string expr;
        int parenDepth = 0;
        int bracketDepth = 0;
        int angleDepth = 0;

        while (peek().type != TokenType::EndOfFile) {
            if (parenDepth == 0 && bracketDepth == 0 && angleDepth == 0) {
                if (std::find(stopTokens.begin(), stopTokens.end(), peek().value) != stopTokens.end()) {
                    break;
                }
            }

            if (peek().value == "len" && peek(1).value == "(") {
                consume();
                consume();
                std::string arg = parseExpression({")"});
                expect(")", "expected ')' after len argument");
                expr += "(" + arg + ").size()";
                continue;
            }
            if (peek().value == "addr" && peek(1).value == "(") {
                consume();
                consume();
                std::string arg = parseExpression({")"});
                expect(")", "expected ')' after addr argument");
                expr += "(void*)&(" + arg + ")";
                continue;
            }
            if (peek().value == "to_string" && peek(1).value == "(") {
                consume();
                consume();
                std::string arg = parseExpression({")"});
                expect(")", "expected ')' after to_string argument");
                expr += "std::to_string(" + arg + ")";
                continue;
            }
            if (peek().value == "to_int" && peek(1).value == "(") {
                consume();
                consume();
                std::string arg = parseExpression({")"});
                expect(")", "expected ')' after to_int argument");
                expr += "std::stoi(" + arg + ")";
                continue;
            }
            if (peek().value == "to_float" && peek(1).value == "(") {
                consume();
                consume();
                std::string arg = parseExpression({")"});
                expect(")", "expected ')' after to_float argument");
                expr += "std::stod(" + arg + ")";
                continue;
            }

            Token t = consume();
            if (t.value == "(") parenDepth++;
            else if (t.value == ")") parenDepth--;
            else if (t.value == "[") bracketDepth++;
            else if (t.value == "]") bracketDepth--;
            else if (t.value == "<" && (expr.find("vector") != std::string::npos || expr.find("map") != std::string::npos || expr.find("pair") != std::string::npos)) angleDepth++;
            else if (t.value == ">" && angleDepth > 0) angleDepth--;

            std::string mapped = mapToken(t);
            if (!expr.empty() && expr.back() != '(' && expr.back() != '[' && expr.back() != '.' &&
                t.value != ")" && t.value != "]" && t.value != "," && t.value != "." && t.value != ";" && t.value != "(" && t.value != "[") {
                if (expr.back() != ' ') expr += " ";
            }
            expr += mapped;
        }
        return expr;
    }

    std::unique_ptr<ASTNode> parseStatement() {
        if (peek().value == "output" || peek().value == "print") {
            bool isOutput = (consume().value == "output");
            expect("(", "expected '(' after output/print");
            auto args = parseArgumentList();
            expect(")", "expected ')'");
            match(";");
            std::string code = "std::cout";
            if (args.empty()) {
                code += " << \"\"";
            } else {
                for (const auto& arg : args) {
                    code += " << " + arg;
                }
            }
            if (isOutput) code += " << \"\\n\"";
            code += ";";
            return std::make_unique<StatementNode>(code);
        }
        if (peek().value == "input") {
            consume();
            expect("(", "expected '(' after input");
            auto args = parseArgumentList();
            expect(")", "expected ')'");
            match(";");
            std::string code = "std::cin";
            for (const auto& arg : args) {
                code += " >> " + arg;
            }
            code += ";";
            return std::make_unique<StatementNode>(code);
        }
        if (peek().value == "getline") {
            consume();
            expect("(", "expected '(' after getline");
            std::string expr = parseExpression({")"});
            expect(")", "expected ')'");
            match(";");
            return std::make_unique<StatementNode>("std::getline(std::cin, " + expr + ");");
        }
        if (peek().value == "push") {
            consume();
            expect("(", "expected '(' after push");
            std::string vec = parseExpression({","});
            expect(",", "expected ',' between container and value in push");
            std::string val = parseExpression({")"});
            expect(")", "expected ')' after push arguments");
            match(";");
            return std::make_unique<StatementNode>(vec + ".push_back(" + val + ");");
        }
        if (peek().value == "pop") {
            consume();
            expect("(", "expected '(' after pop");
            std::string vec = parseExpression({")"});
            expect(")", "expected ')' after pop argument");
            match(";");
            return std::make_unique<StatementNode>(vec + ".pop_back();");
        }
        if (peek().value == "sleep") {
            consume();
            expect("(", "expected '(' after sleep");
            std::string ms = parseExpression({")"});
            expect(")", "expected ')' after sleep argument");
            match(";");
            return std::make_unique<StatementNode>("std::this_thread::sleep_for(std::chrono::milliseconds(" + ms + "));");
        }
        if (peek().value == "break" || peek().value == "continue") {
            std::string kw = consume().value;
            expect(";", "expected ';' after " + kw);
            return std::make_unique<StatementNode>(kw + ";");
        }
        if (peek().value == "foreach") {
            int lineNum = peek().line;
            consume();
            expect("(", "expected '(' after foreach");
            std::string itemType = "auto";
            if (isTypeToken(peek().value)) {
                itemType = mapToken(consume());
            }
            Token varTok = consume();
            if (varTok.type != TokenType::Identifier) {
                throw std::runtime_error("Syntax error [line " + std::to_string(varTok.line) + "]: expected variable name in foreach");
            }
            expect("in", "expected 'in' inside foreach");
            std::string container = parseExpression({")"});
            expect(")", "expected ')' after foreach container");
            expect("{", "expected '{' to open foreach block");

            auto block = std::make_unique<BlockNode>("for (" + itemType + " " + varTok.value + " : " + container + ")");
            symbols.enterScope();
            symbols.declare(varTok.value, itemType, lineNum);
            while (peek().type != TokenType::EndOfFile && peek().value != "}") {
                block->statements.push_back(parseStatement());
            }
            symbols.exitScope();
            expect("}", "expected '}' to close foreach block");
            return block;
        }
        if (peek().value == "if" || peek().value == "while" || peek().value == "for" || peek().value == "else") {
            std::string header;
            while (peek().type != TokenType::EndOfFile && peek().value != "{") {
                if (!header.empty() && header.back() != '(' && peek().value != ")" && peek().value != ";") {
                    header += " ";
                }
                header += mapToken(consume());
            }
            expect("{", "expected '{' to open block");
            auto block = std::make_unique<BlockNode>(header);
            symbols.enterScope();
            while (peek().type != TokenType::EndOfFile && peek().value != "}") {
                block->statements.push_back(parseStatement());
            }
            symbols.exitScope();
            expect("}", "expected '}' to close block");
            return block;
        }

        if (isTypeToken(peek().value)) {
            int declLine = peek().line;
            std::string typeStr = parseType();
            while (peek().value == "*" || peek().value == "&") {
                typeStr += consume().value;
            }
            Token nameTok = consume();
            if (nameTok.type != TokenType::Identifier) {
                throw std::runtime_error("Syntax error [line " + std::to_string(nameTok.line) + "]: expected variable identifier");
            }
            symbols.declare(nameTok.value, typeStr, declLine);

            std::string rest;
            if (peek().value != ";") {
                rest = " " + parseExpression({";"});
            }
            expect(";", "expected ';' at the end of declaration");
            return std::make_unique<StatementNode>(typeStr + " " + nameTok.value + rest + ";");
        }

        std::string stmt = parseExpression({";", "}"});
        expect(";", "expected ';' at the end of statement");
        return std::make_unique<StatementNode>(stmt + ";");
    }

    std::string parseType() {
        std::string t = mapToken(consume());
        if (peek().value == "<") {
            t += consume().value;
            int depth = 1;
            while (peek().type != TokenType::EndOfFile && depth > 0) {
                if (peek().value == "<") depth++;
                else if (peek().value == ">") depth--;
                t += mapToken(consume());
                if (peek().value == ",") t += consume().value + " ";
            }
        }
        return t;
    }

    std::unique_ptr<StructNode> parseStruct() {
        consume();
        Token nameTok = consume();
        if (nameTok.type != TokenType::Identifier) {
            throw std::runtime_error("Syntax error [line " + std::to_string(nameTok.line) + "]: expected struct name");
        }
        symbols.registerType(nameTok.value);
        expect("{", "expected '{' in struct declaration");
        auto st = std::make_unique<StructNode>(nameTok.value);
        symbols.enterScope();
        while (peek().type != TokenType::EndOfFile && peek().value != "}") {
            st->fields.push_back(parseStatement());
        }
        symbols.exitScope();
        expect("}", "expected '}' at the end of struct");
        match(";");
        return st;
    }

    std::unique_ptr<FunctionNode> parseFunction() {
        consume();
        auto fn = std::make_unique<FunctionNode>();
        symbols.enterScope();

        while (peek().type != TokenType::EndOfFile && peek().value != "(") {
            if (!fn->signature.empty()) fn->signature += " ";
            fn->signature += mapToken(consume());
        }
        expect("(", "expected '(' in function signature");
        fn->signature += "(";

        bool firstParam = true;
        while (peek().type != TokenType::EndOfFile && peek().value != ")") {
            if (!firstParam) {
                expect(",", "expected ',' between parameters");
                fn->signature += ", ";
            }
            firstParam = false;
            int paramLine = peek().line;
            std::string pType = parseType();
            while (peek().value == "*" || peek().value == "&") {
                pType += consume().value;
            }
            Token pName = consume();
            symbols.declare(pName.value, pType, paramLine);
            fn->signature += pType + " " + pName.value;
        }
        expect(")", "expected ')' in function signature");
        fn->signature += ")";

        expect("{", "expected '{' in function declaration");
        while (peek().type != TokenType::EndOfFile && peek().value != "}") {
            fn->body.push_back(parseStatement());
        }
        expect("}", "expected '}' at the end of function");
        symbols.exitScope();
        return fn;
    }

public:
    Parser(std::vector<Token> toks) : tokens(std::move(toks)) {}

    ProgramNode parseProgram() {
        ProgramNode prog;
        prog.headers = "#include <iostream>\n#include <string>\n#include <cstdint>\n";
        prog.headers += "#ifdef _WIN32\n#include <windows.h>\n#endif\n";

        while (peek().type != TokenType::EndOfFile) {
            if (peek().value == "add") {
                consume();
                Token mod = consume();
                if (mod.value == "math") prog.headers += "#include <algorithm>\n#include <cmath>\n";
                else if (mod.value == "vector") prog.headers += "#include <vector>\n";
                else if (mod.value == "map") prog.headers += "#include <unordered_map>\n";
                else if (mod.value == "time") prog.headers += "#include <thread>\n#include <chrono>\n";
                else if (mod.value == "random") prog.headers += "#include <cstdlib>\n#include <ctime>\n";
                else if (mod.value == "file") prog.headers += "#include <fstream>\n";
                else throw std::runtime_error("Unknown module at line " + std::to_string(mod.line) + ": " + mod.value);
                match(";");
            }
            else if (peek().value == "struct") {
                prog.structs.push_back(parseStruct());
            }
            else if (peek().value == "func") {
                prog.functions.push_back(parseFunction());
            }
            else {
                prog.mainBody.push_back(parseStatement());
            }
        }
        return prog;
    }
};

}

void printHelp() {
    std::cout << "W++ Compiler v" << WPP_VERSION << "\n"
              << "Usage: wpp <input.wpp> [options]\n\n"
              << "Options:\n"
              << "  -o <file>     Specify output executable name\n"
              << "  --emit-cpp    Keep generated out.cpp intermediate file\n"
              << "  --run         Run the compiled executable immediately\n"
              << "  --version     Show compiler version\n"
              << "  --help        Show this help message\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printHelp();
        return 1;
    }

    std::string inputFile;
    std::string outExe = (std::string(OS_NAME) == "windows" ? "program.exe" : "program");
    bool emitCpp = false;
    bool runAfter = false;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--version" || arg == "-v") {
            std::cout << "W++ Compiler v" << WPP_VERSION << "\n";
            return 0;
        }
        else if (arg == "--help" || arg == "-h") {
            printHelp();
            return 0;
        }
        else if (arg == "--emit-cpp") {
            emitCpp = true;
        }
        else if (arg == "--run") {
            runAfter = true;
        }
        else if (arg == "-o" && i + 1 < argc) {
            outExe = argv[++i];
        }
        else if (inputFile.empty()) {
            inputFile = arg;
        }
        else {
            outExe = arg;
        }
    }

    if (inputFile.empty()) {
        std::cerr << "Error: No input file specified.\n";
        return 1;
    }

    std::string code;

    if (std::string(OS_NAME) == "windows") {
#ifdef _WIN32
        int fd = _open(inputFile.c_str(), _O_RDONLY | _O_BINARY);
        if (fd == -1) { std::cerr << "Failed to open file: " << inputFile << "\n"; return 1; }
        long size = _filelength(fd);
        if (size > 0) {
            code.resize(size);
            int bytesRead = _read(fd, &code[0], size);
            if (bytesRead > 0) code.resize(bytesRead);
        }
        _close(fd);
#endif
    }
    else if (std::string(OS_NAME) == "linux") {
#ifdef __linux__
        int fd = open(inputFile.c_str(), O_RDONLY);
        if (fd == -1) { std::cerr << "Failed to open file: " << inputFile << "\n"; return 1; }
        off_t size = lseek(fd, 0, SEEK_END);
        lseek(fd, 0, SEEK_SET);
        if (size > 0) {
            code.resize(size);
            ssize_t bytesRead = read(fd, &code[0], size);
            if (bytesRead > 0) code.resize(bytesRead);
        }
        close(fd);
#endif
    }
    else {
        std::cerr << "Unknown OS!\n";
        return 1;
    }

    if (code.size() >= 3 &&
        static_cast<unsigned char>(code[0]) == 0xEF &&
        static_cast<unsigned char>(code[1]) == 0xBB &&
        static_cast<unsigned char>(code[2]) == 0xBF) {
        code.erase(0, 3);
    }

    try {
        wpp::Lexer lexer(code);
        auto tokens = lexer.tokenize();

        wpp::Parser parser(std::move(tokens));
        wpp::ProgramNode ast = parser.parseProgram();

        std::string cppCode = ast.headers + "\n";
        for (const auto& st : ast.structs) {
            cppCode += st->generateCpp(0) + "\n";
        }
        for (const auto& fn : ast.functions) {
            cppCode += fn->generateCpp(0) + "\n";
        }

        cppCode += "int main() {\n";
        cppCode += "#ifdef _WIN32\n\tSetConsoleOutputCP(65001);\n\tSetConsoleCP(65001);\n#endif\n";
        for (const auto& stmt : ast.mainBody) {
            cppCode += stmt->generateCpp(1) + "\n";
        }
        cppCode += "}\n";

        std::ofstream out("out.cpp");
        out << cppCode;
        out.close();

        int compileStatus = 0;
        if (std::string(OS_NAME) == "windows") {
            std::string cmd = "cl.exe /nologo /O2 /utf-8 /EHsc out.cpp /Fe:" + outExe;
            compileStatus = system(cmd.c_str());
            if (!emitCpp) std::remove("out.obj");
        }
        else if (std::string(OS_NAME) == "linux") {
            std::string cmd = "g++ -O2 out.cpp -o " + outExe;
            compileStatus = system(cmd.c_str());
        }

        if (!emitCpp) {
            std::remove("out.cpp");
        }

        if (compileStatus != 0) {
            std::cerr << "[W++ Backend Error] C++ compilation failed.\n";
            return compileStatus;
        }

        if (runAfter) {
            std::string runCmd = (std::string(OS_NAME) == "windows") ? outExe : ("./" + outExe);
            return system(runCmd.c_str());
        }
    }
    catch (const std::exception& e) {
        std::cerr << "[W++ Compiler Error] " << e.what() << "\n";
        return 1;
    }

    return 0;
}
