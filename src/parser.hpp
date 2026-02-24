#pragma once

#include "lexer.hpp"
#include <memory>
#include <vector>
#include <string>
#include <fstream>
#include <stdexcept>
#include <iostream>
#include <set>

struct ASTNode {
    virtual ~ASTNode() = default;
    virtual std::string toCPP() const = 0;
};

struct VarDeclNode : public ASTNode {
    TokenType primitiveType;
    std::string customTypeName;
    bool isCustomType = false;
    std::string identifier;
    std::string expression;
    bool isArray = false;

    std::string toCPP() const override;
};

struct AssignNode : public ASTNode {
    std::string identifier;
    std::string expression;
    std::string toCPP() const override {
        if (expression.empty()) return identifier + ";\n";
        return identifier + " = " + expression + ";\n";
    }
};

struct ReturnNode : public ASTNode {
    std::string expression;
    std::string toCPP() const override { return "return " + expression + ";\n"; }
};

struct FnParam {
    TokenType type;
    std::string customTypeName;
    std::string name;
    bool isCustom = false;
    bool isReference = false;
    bool isArray = false;
};

struct FnDeclNode : public ASTNode {
    std::string name;
    TokenType returnType;
    std::vector<FnParam> params;
    std::vector<std::unique_ptr<ASTNode>> body;
    bool isReturnArray = false;

    static std::string typeToString(TokenType t, bool arr = false, bool isCustom = false, std::string customName = "") {
        if (isCustom) {
            return arr ? "std::vector<" + customName + ">" : customName;
        }

        std::string cppType;
        switch (t) {
            case TokenType::TYPE_I8:    cppType = "int8_t"; break;
            case TokenType::TYPE_U8:    cppType = "uint8_t"; break;
            case TokenType::TYPE_I16:   cppType = "int16_t"; break;
            case TokenType::TYPE_I:
            case TokenType::TYPE_I32:   cppType = "int32_t"; break;
            case TokenType::TYPE_U:
            case TokenType::TYPE_U32:   cppType = "uint32_t"; break;
            case TokenType::TYPE_I64:   cppType = "int64_t"; break;
            case TokenType::TYPE_LL:    cppType = "long long"; break;
            case TokenType::TYPE_F:     cppType = "float"; break;
            case TokenType::TYPE_D:     cppType = "double"; break;
            case TokenType::TYPE_LD:    cppType = "long double"; break;
            case TokenType::TYPE_S:     cppType = "std::string"; break;
            case TokenType::TYPE_B:     cppType = "bool"; break;
            case TokenType::TYPE_V:     cppType = "void"; break;
            default: cppType = "auto"; break;
        }
        return arr ? "std::vector<" + cppType + ">" : cppType;
    }

    std::string toCPP() const override {
        std::string cpp = typeToString(returnType, isReturnArray) + " " + name + "(";
        for (size_t i = 0; i < params.size(); ++i) {
            std::string typeStr = typeToString(params[i].type, params[i].isArray, params[i].isCustom, params[i].customTypeName);
            if (params[i].isReference) typeStr += "&";
            cpp += typeStr + " " + params[i].name + (i < params.size() - 1 ? ", " : "");
        }
        cpp += ") {\n";
        for (auto& node : body) cpp += "    " + (node ? node->toCPP() : "");
        return cpp + "}\n";
    }
};

struct StructField {
    TokenType type;
    std::string name;
};

struct StructDeclNode : public ASTNode {
    std::string identifier;
    std::vector<StructField> fields;
    std::string toCPP() const override {
        std::string cpp = "struct " + identifier + " {\n";
        for (const auto& field : fields) {
            cpp += "    " + FnDeclNode::typeToString(field.type) + " " + field.name + ";\n";
        }
        return cpp + "};\n";
    }
};

struct InputNode : public ASTNode {
    std::string identifier;
    std::string toCPP() const override { return "std::cin >> " + identifier + ";\n"; }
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
            cpp += " << " + (part.isVariable ? part.value : "\"" + part.value + "\"");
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
        for (auto& node : body) cpp += "        " + node->toCPP();
        return cpp + "    }\n";
    }
};

struct ProgramNode : public ASTNode {
    std::vector<std::unique_ptr<ASTNode>> globals;
    std::vector<std::unique_ptr<ASTNode>> mainBlock;

    std::string toCPP() const override {
        std::string output = "#include <iostream>\n#include <string>\n#include <cstdint>\n#include <vector>\n\n";

        output += "// Struct Definitions\n";
        for (const auto& g : globals) {
            if (dynamic_cast<StructDeclNode*>(g.get())) {
                output += g->toCPP() + "\n";
            }
        }

        output += "// Function Prototypes\n";
        for (const auto& g : globals) {
            if (auto* fn = dynamic_cast<FnDeclNode*>(g.get())) {
                output += FnDeclNode::typeToString(fn->returnType, fn->isReturnArray) + " " + fn->name + "(";
                for (size_t i = 0; i < fn->params.size(); ++i) {
                    output += FnDeclNode::typeToString(fn->params[i].type, fn->params[i].isArray, fn->params[i].isCustom, fn->params[i].customTypeName)
                           + (fn->params[i].isReference ? "&" : "") + " " + fn->params[i].name + (i < fn->params.size() - 1 ? ", " : "");
                }
                output += ");\n";
            }
        }
        output += "\n";

        output += "// Function Definitions\n";
        for (const auto& g : globals) {
            if (!dynamic_cast<StructDeclNode*>(g.get())) {
                output += g->toCPP() + "\n";
            }
        }

        output += "int main() {\n";
        for (const auto& stmt : mainBlock) output += "    " + stmt->toCPP();
        return output + "    return 0;\n}\n";
    }
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens, std::set<std::string>* included = nullptr);
    std::unique_ptr<ProgramNode> parse();
private:
    std::vector<Token> tokens;
    size_t current = 0;
    bool hadError = false;

    std::set<std::string> localIncluded;
    std::set<std::string>* includedFiles;

    std::unique_ptr<ASTNode> declaration();
    std::unique_ptr<ASTNode> varDeclaration(TokenType type);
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
    bool checkNext(TokenType type) const;
    bool match(std::initializer_list<TokenType> types);
    bool matchPrimitiveType();
    Token consume(TokenType type, const std::string& message);
    void synchronize();
    Token advance() { if (!isAtEnd()) current++; return previous(); }
};