#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <string>
#include <algorithm>
#include <vector>
#include <fstream>
#include <unordered_map>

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

bool inOutput;

int main(int argc, char* argv[]) {
	if (argc < 2) {
		std::cout << "No input file.\n";

		return 1;
	}

	const char* file = argv[1];
    std::string code;


    if (std::string(OS_NAME) == "windows") {
#ifdef _WIN32
        int fd = _open(file, _O_RDONLY | _O_BINARY);
        if (fd == -1) {
            std::cerr << "Failed to open file: " << file << "\n";
            return 1;
        }

        long size = _filelength(fd);
        if (size > 0) {
            code.resize(size);
            int bytesRead = _read(fd, &code[0], size);
            if (bytesRead > 0) {
                code.resize(bytesRead);
            }
        }
        _close(fd);
#endif
    }
    else if (std::string(OS_NAME) == "linux") {
#ifdef __linux__
        int fd = open(file, O_RDONLY);
        if (fd == -1) {
            std::cerr << "Failed to open file: " << file << "\n";
            return 1;
        }

        off_t size = lseek(fd, 0, SEEK_END);
        lseek(fd, 0, SEEK_SET); 

        if (size > 0) {
            code.resize(size);
            ssize_t bytesRead = read(fd, &code[0], size);
            if (bytesRead > 0) {
                code.resize(bytesRead);
            }
        }
        close(fd);

#endif
    }
    else {
        std::cerr << "uknown OS!";
        return 1;
    }
    
    code.erase(std::remove(code.begin(), code.end(), '\r'), code.end());

    std::cout << "Read " << code.size() << " bytes:\n" << code << "\n";

    if (code.size() >= 3 &&
        static_cast<unsigned char>(code[0]) == 0xEF &&
        static_cast<unsigned char>(code[1]) == 0xBB &&
        static_cast<unsigned char>(code[2]) == 0xBF) {
        code.erase(0, 3);
    }

    std::vector<std::string> tokens;
    std::string word;

    std::string headers = "#include <iostream>\n";
    headers += "#ifdef _WIN32\n#include <windows.h>\n#endif\n";

    std::string functions = "";

    std::string body = "int main() {\n";
    body += "#ifdef _WIN32\n\tSetConsoleOutputCP(65001);\n\tSetConsoleCP(65001);\n#endif\n";


    bool inString = false;
    for (size_t i = 0; i < code.size(); i++) {
        char c = code[i];

        if (c == '"') {
            if (!inString && !word.empty()) {
                tokens.push_back(word);
                word.clear();
            }
            word += c;
            if (inString) {
                tokens.push_back(word);
                word.clear();
            }
            inString = !inString;
            continue;
        }

        if (inString) {
            word += c;
            continue;
        }

        if (i + 1 < code.size()) {
            std::string two = code.substr(i, 2);
            if (two == "==" || two == "!=" || two == "<=" || two == ">=" ||
                two == "&&" || two == "||" || two == "++" || two == "--" ||
                two == "+=" || two == "-=" || two == "*=" || two == "/=" ||
                two == "->" || two == "::") {
                if (!word.empty()) {
                    tokens.push_back(word);
                    word.clear();
                }
                tokens.push_back(two);
                i++;
                continue;
            }
        }

        if (c == ' ' || c == '\n' || c == '\t' || c == '\r') {
            if (!word.empty()) {
                tokens.push_back(word);
                word.clear();
            }
        }
        else if (c == '=' || c == '+' || c == '-' || c == '*' || c == '/' ||
            c == '%' || c == '&' || c == '|' || c == '!' || c == '<' ||
            c == '>' || c == '{' || c == '}' || c == '[' || c == ']' ||
            c == ',' || c == ';' || c == ':' || c == '(' || c == ')')
        {
            if (!word.empty()) {
                tokens.push_back(word);
                word.clear();
            }
            tokens.push_back(std::string(1, c));
        }
        else {
            word += c;
        }
    }
    if (!word.empty()) tokens.push_back(word);

    std::unordered_map<std::string, std::string> keywords = {
        {"int8", "int8_t"},
        {"int16", "int16_t"},
        {"int32", "int"},
        {"int64", "long long"},
        {"uint8", "uint8_t"},
        {"uint32", "unsigned int"},
        {"uint64", "unsigned long long"},
        {"float32", "float"},
        {"double32", "float"},
        {"float64", "double"},
        {"double64", "double"},
        {"string", "std::string"},
        {"bool", "bool"},
        {"char", "char"},
        {"void", "void"},
        {"success", "0"},
        {"failure", "1"},
        {"null", "nullptr"},
        {"and", "&&"},
        {"or", "||"},
        {"not", "!"},
        {"vector", "std::vector"},
        {"map", "std::unordered_map"},
        {"pair", "std::pair"},
        {"addr", "(void*)&"}
    };

    int ioState = 0;
    int parenDepth = 0;

    bool inFunc = false;
    int braceDepth = 0;

    for (size_t i = 0; i < tokens.size(); i++) {
        std::string& target = inFunc ? functions : body;

        if (tokens[i] == "add" && i + 1 < tokens.size()) {
            if (tokens[i + 1] == "math") {
                headers += "#include <algorithm>\n#include <cmath>\n";
            }
            else if (tokens[i + 1] == "vector") {
                headers += "#include <vector>\n";
            }
            else if (tokens[i + 1] == "map") {
                headers += "#include <unordered_map>\n";
            }
            else if (tokens[i + 1] == "time") {
                headers += "#include <thread>\n#include <chrono>\n";
            }
            else if (tokens[i + 1] == "random") {
                headers += "#include <cstdlib>\n";
            }
            i++;
            if (i + 1 < tokens.size() && tokens[i + 1] == ";") {
                i++;
            }

        else if (tokens[i] == "func") {
            inFunc = true;
            braceDepth = 0;
        }
        else if (inFunc && tokens[i] == "{") {
            braceDepth++;
            target += "{\n";
        }
        else if (inFunc && tokens[i] == "}") {
            braceDepth--;
            target += "}\n\n";
            if (braceDepth == 0) {
                inFunc = false;
            }
        }
        else if (tokens[i] == "output") {
            target += "\tstd::cout << ";
            ioState = 1;
            parenDepth = 0;
        }
        else if (tokens[i] == "input") {
            target += "\tstd::cin >> ";
            ioState = 2;
            parenDepth = 0;
        }
        else if (ioState != 0 && tokens[i] == "(") {
            if (parenDepth > 0) {
                target += "(";
            }
            parenDepth++;
        }
        else if (ioState != 0 && tokens[i] == ")") {
            parenDepth--;
            if (parenDepth == 0) {
                if (ioState == 1) target += " << \"\\n\"";
                ioState = 0;
            }
            else {
                target += ")";
            }
        }
        else if (tokens[i] == "getline" && i + 3 < tokens.size() && tokens[i + 1] == "(") {
            target += "std::getline(std::cin, " + tokens[i + 2] + ")";
            i += 3;
        }
        else if (tokens[i] == "len" && i + 3 < tokens.size() && tokens[i + 1] == "(") {
            target += tokens[i + 2] + ".size()";
            i += 3;
        }
        else if (tokens[i] == "push" && i + 5 < tokens.size() && tokens[i + 1] == "(" && tokens[i + 3] == ",") {
            target += tokens[i + 2] + ".push_back(" + tokens[i + 4] + ")";
            i += 5;
        }
        else if (tokens[i] == "sleep" && i + 3 < tokens.size() && tokens[i + 1] == "(") {
            target += "std::this_thread::sleep_for(std::chrono::milliseconds(" + tokens[i + 2] + "))";
            i += 3;
        }
        else if (keywords.count(tokens[i])) {
            target += keywords[tokens[i]] + " ";
        }
        else if (tokens[i] == ";") {
            target += ";\n";
        }
        else {
            target += tokens[i] + " ";
        }
    }



    body += "\n}";

    std::string cppCode = headers + "\n" + functions + body;

    std::ofstream out("out.cpp");
    out << cppCode;
    out.close();

    if (std::string(OS_NAME) == "windows") {
        system("cl.exe /nologo /EHsc out.cpp /Fe:program.exe");
    }
    else if (std::string(OS_NAME) == "linux") {
        system("g++ out.cpp -o program");
    }
}
