#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "lexer.hpp"
#include "parser.hpp"

// ============================================================
//  Detect which C++ compiler is available
// ============================================================

static std::string findCompiler() {
    if (std::system("clang++ --version > /dev/null 2>&1") == 0) return "clang++";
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

static std::string extractLinkFlags(const std::string& cpp) {
    std::string flags;
    std::istringstream ss(cpp);
    std::string line;
    while (std::getline(ss, line)) {
        const std::string pragma = "// @delang_link ";
        size_t pos = line.find(pragma);
        if (pos != std::string::npos) {
            std::string lib = line.substr(pos + pragma.size());
            // Trim trailing whitespace / CR
            while (!lib.empty() && (lib.back() == ' '  ||
                                    lib.back() == '\t' ||
                                    lib.back() == '\r' ||
                                    lib.back() == '\n'))
                lib.pop_back();
            if (!lib.empty())
                flags += " -l" + lib;
        }
    }
    return flags;
}

// ============================================================
//  main
// ============================================================

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: delang <file.de> [--emit] [-o <output>]\n"
                  << "  --emit    Print generated C++ to stdout (no compile)\n"
                  << "  -o <n>    Set output binary name (default: de_run)\n";
        return 1;
    }

    std::string sourceFile;
    std::string outputBinary = "delang";
    bool        emitOnly     = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if      (arg == "--emit")           { emitOnly = true; }
        else if (arg == "-o" && i+1 < argc) { outputBinary = argv[++i]; }
        else                                { sourceFile = arg; }
    }

    if (sourceFile.empty()) {
        std::cerr << "Error: No source file specified.\n";
        return 1;
    }

    // ---- Read source ----
    std::ifstream file(sourceFile);
    if (!file.is_open()) {
        std::cerr << "Could not open file: " << sourceFile << "\n";
        return 1;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();

    // ---- Lex + Parse ----
    Lexer lexer(source);
    auto  tokens = lexer.tokenize();

    Parser parser(tokens);
    auto   ast  = parser.parse();

    std::string generatedCpp = ast->toCPP();

    // ---- --emit mode ----
    if (emitOnly) {
        std::cout << generatedCpp;
        return 0;
    }

    // ---- Write temp file ----
    std::string tempCpp = ".temp_output.cpp";
    std::ofstream outFile(tempCpp);
    outFile << generatedCpp;
    outFile.close();

    // ---- Find compiler ----
    std::string cxx = findCompiler();
    if (cxx.empty()) {
        std::cerr << "Error: No C++ compiler found (tried clang++).\n";
        std::system(("rm -f " + tempCpp).c_str());
        return 1;
    }

    // ---- Collect extra linker flags from @delang_link pragmas ----
    std::string linkFlags = extractLinkFlags(generatedCpp);

    // ---- Compile ----
    std::string compileCmd =
        cxx + " -std=c++26 -O2 -Wall -Wno-unused-variable "
        + tempCpp + " -o " + outputBinary
        + linkFlags
        + " 2>&1";

    int compileResult = std::system(compileCmd.c_str());

    if (compileResult == 0) {
        std::system(("./" + outputBinary).c_str());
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
