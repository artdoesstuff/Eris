#pragma once

#include "lexer.hpp"
#include <memory>
#include <vector>
#include <string>
#include <stdexcept>
#include <iostream>

struct ASTNode {
    virtual ~ASTNode() = default;
    virtual std::string toCPP() const = 0;
};

struct VarDeclNode : public ASTNode {
    TokenType varType;
    std::string identifier;
    std::string expression;

    std::string toCPP() const override;
};

struct AssignNode : public ASTNode {
    std::string identifier;
    std::string expression;

    std::string toCPP() const override {
        return identifier + " = " + expression + ";\n";
    }
};

struct StructDeclNode : public ASTNode {
    std::string identifier;
    std::string toCPP() const override;
};

struct FnParam {
    TokenType type;
    std::string name;
    bool isReference = false;
};

struct FnDeclNode : public ASTNode {
    std::string name;
    std::vector<FnParam> params;
    std::vector<std::unique_ptr<ASTNode>> body;

    std::string toCPP() const override {
        std::string cpp = "void " + name + "(";

        for (size_t i = 0; i < params.size(); ++i) {
            std::string typeStr;
            if (params[i].type == TokenType::TYPE_S) typeStr = "std::string";
            else if (params[i].type == TokenType::TYPE_I) typeStr = "int32_t";
            else if (params[i].type == TokenType::TYPE_F) typeStr = "float";
            else typeStr = "auto";

            if (params[i].isReference) {
                typeStr += "&";
            }

            cpp += typeStr + " " + params[i].name;

            if (i < params.size() - 1) cpp += ", ";
        }

        cpp += ") {\n";
        for (auto& node : body) {
            cpp += "    " + node->toCPP();
        }
        return cpp + "}\n";
    }
};

struct FnCallNode : public ASTNode {
    std::string name;
    std::vector<std::string> args;
    std::string toCPP() const override {
        std::string cpp = name + "(";
        for (size_t i = 0; i < args.size(); ++i) {
            cpp += args[i] + (i < args.size() - 1 ? ", " : "");
        }
        return cpp + ");\n";
    }
};

struct InputNode : public ASTNode {
    std::string identifier;
    std::string toCPP() const override {
        return "std::cin >> " + identifier + ";\n";
    }
};

struct OutputPart {
    std::string value;
    bool isVariable;
};

struct OutputNode : public ASTNode {
    std::vector<OutputPart> parts;
    std::string toCPP() const override {
        std::string cpp = "std::cout";
        for (const auto& part : parts) {
            std::string outputValue = part.isVariable ? part.value : "\"" + part.value + "\"";
            cpp += " << " + outputValue;
        }
        return cpp + " << std::endl;\n";
    }
};

struct ChkNode : public ASTNode {
    std::string condition;
    std::vector<std::unique_ptr<ASTNode>> thenBranch;
    std::vector<std::unique_ptr<ASTNode>> elseBranch;

    std::string toCPP() const override {
        std::string cpp = "if (" + condition + ") {\n";
        for (auto& node : thenBranch) cpp += "        " + node->toCPP();
        cpp += "    }";
        if (!elseBranch.empty()) {
            cpp += " else {\n";
            for (auto& node : elseBranch) cpp += "        " + node->toCPP();
            cpp += "    }";
        }
        return cpp + "\n";
    }
};

struct LpNode : public ASTNode {
    std::string condition;
    std::vector<std::unique_ptr<ASTNode>> body;

    std::string toCPP() const override {
        std::string cpp = "while (" + condition + ") {\n";
        for (auto& node : body) cpp += "        " + node->toCPP();
        return cpp + "    }\n";
    }
};

struct FlpNode : public ASTNode {
    std::string init;
    std::string condition;
    std::string increment;
    std::vector<std::unique_ptr<ASTNode>> body;

    std::string toCPP() const override {
        std::string cpp = "for (" + init + "; " + condition + "; " + increment + ") {\n";
        for (auto& node : body) {
            cpp += "        " + node->toCPP();
        }
        return cpp + "    }\n";
    }
};

struct ProgramNode : public ASTNode {
    std::vector<std::unique_ptr<ASTNode>> globals;
    std::vector<std::unique_ptr<ASTNode>> mainBlock;

    std::string toCPP() const override {
        std::string output = "#include <iostream>\n#include <string>\n#include <cstdint>\n\n";

        output += "// Prototypes\n";
        for (const auto& g : globals) {
            if (auto* fn = dynamic_cast<FnDeclNode*>(g.get())) {
                output += "void " + fn->name + "(";
                for (size_t i = 0; i < fn->params.size(); ++i) {
                    std::string typeStr = (fn->params[i].type == TokenType::TYPE_S) ? "std::string" : "int32_t";
                    output += typeStr;

                    if (fn->params[i].isReference) output += "&";

                    output += " " + fn->params[i].name + (i < fn->params.size() - 1 ? ", " : "");
                }
                output += ");\n";
            }
        }
        output += "\n";

        for (const auto& g : globals) {
            output += g->toCPP() + "\n";
        }

        output += "int main() {\n";
        for (const auto& stmt : mainBlock) {
            output += "    " + stmt->toCPP();
        }
        output += "    return 0;\n}\n";
        return output;
    }
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);
    std::unique_ptr<ProgramNode> parse();

private:
    std::vector<Token> tokens;
    size_t current = 0;
    bool hadError = false;

    std::unique_ptr<ASTNode> declaration();
    std::unique_ptr<ASTNode> varDeclaration(TokenType type);
    std::unique_ptr<ASTNode> assignmentDeclaration();
    std::unique_ptr<ASTNode> structDeclaration();
    std::unique_ptr<ASTNode> fnDeclaration();
    std::unique_ptr<ASTNode> chkDeclaration();
    std::unique_ptr<ASTNode> lpDeclaration();
    std::unique_ptr<ASTNode> flpDeclaration();
    std::unique_ptr<ASTNode> outputDeclaration();
    std::unique_ptr<ASTNode> inputDeclaration();

    std::string collectExpression(TokenType terminator);
    std::string collectArgument();

    bool isAtEnd() const;
    Token peek() const;
    Token previous() const;
    bool check(TokenType type) const;
    bool match(std::initializer_list<TokenType> types);
    Token consume(TokenType type, const std::string& message);
    void synchronize();

    Token advance() {
        if (!isAtEnd()) current++;
        return previous();
    }
};