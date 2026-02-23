#include <iostream>
#include <fstream>
#include <sstream>
#include "lexer.hpp"
#include "parser.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: delang <file.de>" << std::endl;
        return 1;
    }

    std::ifstream file(argv[1]);
    if (!file.is_open()) {
        std::cerr << "Could not open file: " << argv[1] << std::endl;
        return 1;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(tokens);
    auto ast = parser.parse();

    std::string tempCpp = ".temp_output.cpp";
    std::ofstream outFile(tempCpp);
    outFile << ast->toCPP();
    outFile.close();

    std::string compileCmd = "clang++ " + tempCpp + " -o de_run";
    int compileResult = std::system(compileCmd.c_str());

    if (compileResult == 0) {
        std::system("./de_run");

        std::system("rm .temp_output.cpp de_run");
    } else {
        std::cerr << "\nDeLang Error: Clang failed to compile the transpiled code.\n";
    }

    return 0;
}