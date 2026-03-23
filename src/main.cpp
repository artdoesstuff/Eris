#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "lexer.hpp"
#include "parser.hpp"

static std::string findCompiler() {
    if (std::system("clang++ --version > /dev/null 2>&1") == 0) return "clang++";
    if (std::system("g++ --version > /dev/null 2>&1")     == 0) return "g++";
    return "";
}

// ============================================================
//  Scan generated C++ for // @delang_link <lib> pragmas.
//  These are emitted by raw{} blocks to request linker flags
//  without the DeLang program needing to know the host system.
//
//  Example inside a raw{} block:
//    // @delang_link X11
//    // @delang_link m
// ============================================================

static std::string trimRight(std::string s) {
    while (!s.empty() && (s.back()==' '||s.back()=='\t'||s.back()=='\r'||s.back()=='\n'))
        s.pop_back();
    return s;
}

static std::string extractLinkFlags(const std::string& cpp) {
    std::string flags;
    std::istringstream ss(cpp);
    std::string line;
    while (std::getline(ss, line)) {
        size_t pos = line.find("// @delang_link ");
        if (pos != std::string::npos) {
            std::string lib = trimRight(line.substr(pos + 16));
            if (!lib.empty()) flags += " -l" + lib;
        }
        pos = line.find("// @delang_cflag ");
        if (pos != std::string::npos) {
            std::string flag = trimRight(line.substr(pos + 17));
            if (!flag.empty()) flags += " " + flag;
        }
    }
    return flags;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: delang <file.de> [--emit] [--windows] [-o <output>]\n"
                  << "  --emit      Print generated C++ to stdout (no compile)\n"
                  << "  --windows   Target Windows (uses gwlib instead of glib)\n"
                  << "  -o <n>      Set output binary name (default: de_run)\n";
        return 1;
    }

    std::string sourceFile;
    std::string outputBinary = "de_run";
    bool        emitOnly     = false;

    bool targetWindows = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if      (arg == "--emit")           { emitOnly = true; }
        else if (arg == "--windows")        { targetWindows = true; }
        else if (arg == "-o" && i+1 < argc) { outputBinary = argv[++i]; }
        else                                { sourceFile = arg; }
    }

    // On Windows target, ensure the output binary has a .exe extension.
    if (targetWindows) {
        if (outputBinary.size() < 4 ||
            outputBinary.substr(outputBinary.size() - 4) != ".exe") {
            outputBinary += ".exe";
        }
    }

    if (sourceFile.empty()) {
        std::cerr << "Error: No source file specified.\n";
        return 1;
    }

    std::ifstream file(sourceFile);
    if (!file.is_open()) {
        std::cerr << "Could not open file: " << sourceFile << "\n";
        return 1;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();

    Lexer lexer(source);
    auto  tokens = lexer.tokenize();

    Parser parser(tokens, nullptr, nullptr, targetWindows);
    auto   ast  = parser.parse();

    std::string generatedCpp = ast->toCPP();

    if (emitOnly) {
        std::cout << generatedCpp;
        return 0;
    }

    std::string tempCpp = ".temp_output.cpp";
    std::ofstream outFile(tempCpp);
    outFile << generatedCpp;
    outFile.close();

    std::string cxx;
    if (targetWindows) {
        // Cross-compile for Windows: prefer MinGW cross-compiler.
        if (std::system("x86_64-w64-mingw32-g++ --version > /dev/null 2>&1") == 0)
            cxx = "x86_64-w64-mingw32-g++";
        else if (std::system("i686-w64-mingw32-g++ --version > /dev/null 2>&1") == 0)
            cxx = "i686-w64-mingw32-g++";
        else {
            std::cerr << "Error: No MinGW cross-compiler found.\n"
                      << "  Install with: sudo apt install mingw-w64\n"
                      << "  Or compile on Windows directly.\n";
            std::system(("rm -f " + tempCpp).c_str());
            return 1;
        }
    } else {
        cxx = findCompiler();
        if (cxx.empty()) {
            std::cerr << "Error: No C++ compiler found (tried clang++).\n";
            std::system(("rm -f " + tempCpp).c_str());
            return 1;
        }
    }

    std::string linkFlags = extractLinkFlags(generatedCpp);

    std::string compileCmd =
        cxx + (targetWindows ? " -std=c++20 -static -static-libgcc -static-libstdc++" : " -std=c++26") + " -O2 -Wall -Wno-unused-variable -Wno-unused-function "
        + tempCpp + " -o " + outputBinary
        + linkFlags
        + " 2>&1";

    int compileResult = std::system(compileCmd.c_str());

    if (compileResult == 0) {
        std::system(("rm -f " + tempCpp).c_str());
        if (!targetWindows) {
            std::system(("./" + outputBinary).c_str());
            std::system(("rm -f " + outputBinary).c_str());
        } else {
            std::cerr << "Built: " << outputBinary << "\n";
        }
    } else {
        std::cerr << "\nDeLang Error: Compiler failed on transpiled code.\n";
        std::cerr << "Tip: run 'delang " << sourceFile
                  << " --emit' to inspect the generated C++.\n";
        if (!linkFlags.empty())
            std::cerr << "     Link flags used:" << linkFlags << "\n";
        std::system(("rm -f " + tempCpp).c_str());
        return 1;
    }

    return 0;
}