#include <iostream>
#include <cstdlib>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include "translator.hpp"


int main(int argc, char *argv[]) {
    if (argc < 2) {
        abort();
    }

    std::ifstream input_file(argv[1]);
    if (!input_file.is_open()) {
        std::cerr << "Error: Could not open file " << argv[1] << "\n";
        return 1;
    }

    std::stringstream buffer;
    buffer << input_file.rdbuf();
    std::string source_code = buffer.str();

    std::vector<translator::Token> tokens = translator::tokenize(source_code);
    std::string code = translator::translate(tokens);

    code.erase(std::remove(code.begin(), code.end(), '\r'), code.end());

    std::fstream file("out.cpp", std::ios::out | std::ios::binary);
    file << code;
    file.close();

#ifdef _WIN32
    std::system("powershell -ExecutionPolicy Bypass -File install.ps1");
#else
    std::system("chmod +x install.sh && ./install.sh");
#endif

    return 0;
}
