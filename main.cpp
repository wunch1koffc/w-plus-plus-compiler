#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <string>
#include <algorithm>
#include <vector>
#include <fstream>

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
    std::string cppCode = "#include <iostream>\nint main() {\n";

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

        if (c == ' ' || c == '\n' || c == '\t' || c == '\r') {
            if (!word.empty()) {
                tokens.push_back(word);
                word.clear();
            }
        }
        else if (c == '=' || c == '+' || c == '-' || c == ';' || c == '(' || c == ')') {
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

    bool inOutput = false;
    for (size_t i = 0; i < tokens.size(); i++) {
        if (tokens[i] == "output") {
            cppCode += "\tstd::cout << ";
            inOutput = true;
        }
        else if (inOutput && tokens[i] == "(") {
            continue;
        }
        else if (inOutput && tokens[i] == ")") {
            cppCode += " << \"\\n\"";
            inOutput = false;
        }
        else if (tokens[i] == "int64") {
            cppCode += "long long ";
        }
        else if (tokens[i] == "int32") {
            cppCode += "int ";
        }
        else if (tokens[i] == "failure") {
            cppCode += "1";
        }
        else if (tokens[i] == "success") {
            cppCode += "0";
        }
        else if (tokens[i] == ";") {
            cppCode += ";\n";
        }
        else {
            cppCode += tokens[i] + " ";
        }
    }

    cppCode += "\n}";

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