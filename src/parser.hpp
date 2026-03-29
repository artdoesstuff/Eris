#pragma once

#include "lexer.hpp"
#include "stdlib.hpp"
#include "glib.hpp"
#include "gwlib.hpp"
#include <memory>
#include <vector>
#include <string>
#include <fstream>
#include <stdexcept>
#include <iostream>
#include <set>
#include <map>

struct ASTNode {
    virtual ~ASTNode() = default;
    virtual std::string toCPP() const = 0;
};

struct ExprNode : public ASTNode {
    virtual ~ExprNode() = default;
};

struct LiteralExprNode : public ExprNode {
    std::string value;
    std::string toCPP() const override { return value; }
};

struct VarExprNode : public ExprNode {
    std::string name;
    std::string toCPP() const override { return name; }
};

struct GroupingExprNode : public ExprNode {
    std::unique_ptr<ExprNode> expression;
    std::string toCPP() const override { return "(" + expression->toCPP() + ")"; }
};

struct UnaryExprNode : public ExprNode {
    std::string op;
    std::unique_ptr<ExprNode> operand;
    bool postfix = false;
    std::string toCPP() const override {
        if (postfix)              return operand->toCPP() + op;
        if (op == "++" || op == "--") return op + operand->toCPP();
        if (op == "-")            return "-(" + operand->toCPP() + ")";
        return op + "(" + operand->toCPP() + ")";
    }
};

struct CastExprNode : public ExprNode {
    std::string targetType;
    std::unique_ptr<ExprNode> expression;
    std::string toCPP() const override {
        return "(" + targetType + ")(" + expression->toCPP() + ")";
    }
};

struct CallExprNode : public ExprNode {
    std::string callee;
    std::vector<std::unique_ptr<ExprNode>> arguments;
    std::string toCPP() const override {
        if (callee == "len" && arguments.size() == 1)
            return "((int32_t)(" + arguments[0]->toCPP() + ").length())";
        if (callee == "fmt" && arguments.size() == 1)
            return "std::to_string(" + arguments[0]->toCPP() + ")";
        if (callee == "substr" && arguments.size() == 3)
            return "(" + arguments[0]->toCPP() + ").substr("
                 + arguments[1]->toCPP() + ", " + arguments[2]->toCPP() + ")";
        if (callee == "find" && arguments.size() == 2)
            return "((int32_t)(" + arguments[0]->toCPP() + ").find("
                 + arguments[1]->toCPP() + "))";
        if (callee == "num"  && arguments.size() == 1) return "std::stoi(" + arguments[0]->toCPP() + ")";
        if (callee == "numf" && arguments.size() == 1) return "std::stof(" + arguments[0]->toCPP() + ")";
        if (callee == "numd" && arguments.size() == 1) return "std::stod(" + arguments[0]->toCPP() + ")";
        if (callee == "chr"  && arguments.size() == 1)
            return "std::string(1, (char)(" + arguments[0]->toCPP() + "))";
        if (callee == "ord"  && arguments.size() == 1)
            return "((int32_t)(" + arguments[0]->toCPP() + ")[0])";

        if (callee == "arr_push" && arguments.size() == 2)
            return "(" + arguments[0]->toCPP() + ").push_back(" + arguments[1]->toCPP() + ")";
        if (callee == "arr_pop" && arguments.size() == 1)
            return "(" + arguments[0]->toCPP() + ").pop_back()";
        if (callee == "arr_clear" && arguments.size() == 1)
            return "(" + arguments[0]->toCPP() + ").clear()";
        if (callee == "arr_resize" && arguments.size() == 2)
            return "(" + arguments[0]->toCPP() + ").resize(" + arguments[1]->toCPP() + ")";
        if (callee == "arr_reserve" && arguments.size() == 2)
            return "(" + arguments[0]->toCPP() + ").reserve(" + arguments[1]->toCPP() + ")";
        if (callee == "arr_insert" && arguments.size() == 3) {
            std::string a = arguments[0]->toCPP();
            return "(" + a + ").insert((" + a + ").begin() + (" + arguments[1]->toCPP() + "), " + arguments[2]->toCPP() + ")";
        }
        if (callee == "arr_remove" && arguments.size() == 2) {
            std::string a = arguments[0]->toCPP();
            return "(" + a + ").erase((" + a + ").begin() + (" + arguments[1]->toCPP() + "))";
        }
        if (callee == "arr_fill" && arguments.size() == 3)
            return "(" + arguments[0]->toCPP() + ").assign(" + arguments[1]->toCPP() + ", " + arguments[2]->toCPP() + ")";
        if (callee == "arr_sort" && arguments.size() == 1) {
            std::string a = arguments[0]->toCPP();
            return "std::sort((" + a + ").begin(), (" + a + ").end())";
        }
        if (callee == "arr_rev" && arguments.size() == 1) {
            std::string a = arguments[0]->toCPP();
            return "std::reverse((" + a + ").begin(), (" + a + ").end())";
        }
        if (callee == "arr_contains" && arguments.size() == 2) {
            std::string a = arguments[0]->toCPP();
            return "(std::find((" + a + ").begin(), (" + a + ").end(), " + arguments[1]->toCPP() + ") != (" + a + ").end())";
        }
        if (callee == "arr_size"  && arguments.size() == 1) return "((int32_t)(" + arguments[0]->toCPP() + ").size())";
        if (callee == "arr_empty" && arguments.size() == 1) return "((bool)("    + arguments[0]->toCPP() + ").empty())";
        if (callee == "arr_back"  && arguments.size() == 1) return "("           + arguments[0]->toCPP() + ").back()";
        if (callee == "arr_front" && arguments.size() == 1) return "("           + arguments[0]->toCPP() + ").front()";

        std::string cpp = callee + "(";
        for (size_t i = 0; i < arguments.size(); ++i) {
            cpp += arguments[i]->toCPP();
            if (i < arguments.size() - 1) cpp += ", ";
        }
        return cpp + ")";
    }
};

struct BinaryExprNode : public ExprNode {
    std::unique_ptr<ExprNode> left;
    std::string opValue;
    TokenType   opType;
    std::unique_ptr<ExprNode> right;

    std::string toCPP() const override {
        if (opType == TokenType::MODULO || opValue == "%")
            return "((int32_t)fmod(" + left->toCPP() + ", " + right->toCPP() + "))";

        std::string opStr = opValue;
        switch (opType) {
            case TokenType::EQ:   opStr = "=="; break;
            case TokenType::NEQ:  opStr = "!="; break;
            case TokenType::AND:  opStr = "&&"; break;
            case TokenType::OR:   opStr = "||"; break;
            case TokenType::LT:   opStr = "<";  break;
            case TokenType::GT:   opStr = ">";  break;
            case TokenType::LTE:  opStr = "<="; break;
            case TokenType::GTE:  opStr = ">="; break;
            case TokenType::BND:  opStr = "&";  break;
            case TokenType::BOR:  opStr = "|";  break;
            case TokenType::BXOR: opStr = "^";  break;
            case TokenType::SHL:  opStr = "<<"; break;
            case TokenType::SHR:  opStr = ">>"; break;
            default: break;
        }
        return left->toCPP() + " " + opStr + " " + right->toCPP();
    }
};

struct VarDeclNode : public ASTNode {
    TokenType   primitiveType;
    std::string customTypeName;
    bool isCustomType = false;
    bool isConst      = false;
    std::string identifier;
    std::unique_ptr<ExprNode> expression;
    std::unique_ptr<ExprNode> arraySize;
    bool isArray = false;

    std::string toCPP() const override;
};

struct AssignNode : public ASTNode {
    std::string identifier;
    std::string op = "=";
    std::unique_ptr<ExprNode> expression;
    std::string toCPP() const override {
        if (!expression) return identifier + ";\n";
        return identifier + " " + op + " " + expression->toCPP() + ";\n";
    }
};

struct ReturnNode : public ASTNode {
    std::unique_ptr<ExprNode> expression;
    std::string toCPP() const override {
        return "return " + (expression ? expression->toCPP() : "") + ";\n";
    }
};

struct BreakNode    : public ASTNode { std::string toCPP() const override { return "break;\n"; } };
struct ContinueNode : public ASTNode { std::string toCPP() const override { return "continue;\n"; } };

struct RawBlockNode : public ASTNode {
    std::string content;
    std::string toCPP() const override { return content + "\n"; }
};

struct FnParam {
    TokenType   type;
    std::string customTypeName;
    std::string name;
    bool isCustom    = false;
    bool isReference = false;
    bool isArray     = false;
};

struct FnDeclNode : public ASTNode {
    std::string name;
    TokenType   returnType;
    std::string returnCustomType;
    bool        isReturnCustom = false;
    std::vector<FnParam>                  params;
    std::vector<std::unique_ptr<ASTNode>> body;
    bool isReturnArray = false;

    static std::string typeToString(TokenType t, bool arr = false,
                                    bool isCustom = false, std::string customName = "") {
        if (isCustom) return arr ? "std::vector<" + customName + ">" : customName;
        std::string cppType;
        switch (t) {
            case TokenType::TYPE_I8:  cppType = "int8_t";      break;
            case TokenType::TYPE_U8:  cppType = "uint8_t";     break;
            case TokenType::TYPE_I16: cppType = "int16_t";     break;
            case TokenType::TYPE_U16: cppType = "uint16_t";     break;
            case TokenType::TYPE_I:
            case TokenType::TYPE_I32: cppType = "int32_t";     break;
            case TokenType::TYPE_U:
            case TokenType::TYPE_U32: cppType = "uint32_t";    break;
            case TokenType::TYPE_I64: cppType = "int64_t";     break;
            case TokenType::TYPE_U64: cppType = "uint64_t";    break;
            case TokenType::TYPE_L:   cppType = "long";        break;
            case TokenType::TYPE_LL:  cppType = "long long";   break;
            case TokenType::TYPE_F:   cppType = "float";       break;
            case TokenType::TYPE_D:   cppType = "double";      break;
            case TokenType::TYPE_LD:  cppType = "long double"; break;
            case TokenType::TYPE_S:   cppType = "std::string"; break;
            case TokenType::TYPE_B:   cppType = "bool";        break;
            case TokenType::TYPE_V:   cppType = "void";        break;
            default:                  cppType = "auto";        break;
        }
        return arr ? "std::vector<" + cppType + ">" : cppType;
    }

    std::string toCPP() const override {
        std::string retStr = isReturnCustom
            ? (isReturnArray ? "std::vector<" + returnCustomType + ">" : returnCustomType)
            : typeToString(returnType, isReturnArray);

        std::string cpp = retStr + " " + name + "(";
        for (size_t i = 0; i < params.size(); ++i) {
            std::string typeStr = typeToString(params[i].type, params[i].isArray,
                                               params[i].isCustom, params[i].customTypeName);
            if (params[i].isReference) typeStr += "&";
            cpp += typeStr + " " + params[i].name + (i < params.size() - 1 ? ", " : "");
        }
        cpp += ") {\n";
        for (auto& node : body) cpp += "    " + (node ? node->toCPP() : "");
        return cpp + "}\n";
    }
};

struct StructField {
    TokenType   type;
    std::string customTypeName;
    bool isCustom = false;
    bool isArray  = false;
    std::string arraySize;
    std::string name;
};

struct StructDeclNode : public ASTNode {
    std::string identifier;
    std::vector<StructField> fields;

    std::string toCPP() const override {
        std::string cpp = "struct " + identifier + " {\n";
        for (auto& f : fields) {
            std::string typeStr;
            if (f.isCustom) {
                typeStr = (f.isArray && f.arraySize.empty())
                    ? "std::vector<" + f.customTypeName + ">"
                    : f.customTypeName;
            } else {
                typeStr = FnDeclNode::typeToString(f.type, f.isArray && f.arraySize.empty());
            }
            if (f.isArray && !f.arraySize.empty())
                cpp += "    " + typeStr + " " + f.name + "[" + f.arraySize + "];\n";
            else
                cpp += "    " + typeStr + " " + f.name + ";\n";
        }
        return cpp + "};\n";
    }
};

struct EnumValue {
    std::string name;
    bool        hasValue = false;
    std::string value;
};

struct EnumDeclNode : public ASTNode {
    std::string name;
    std::vector<EnumValue> values;

    std::string toCPP() const override {
        std::string cpp = "enum " + name + " : int32_t {\n";
        for (size_t i = 0; i < values.size(); ++i) {
            cpp += "    " + values[i].name;
            if (values[i].hasValue) cpp += " = " + values[i].value;
            if (i < values.size() - 1) cpp += ",";
            cpp += "\n";
        }
        return cpp + "};\n";
    }
};

struct InputNode : public ASTNode {
    std::string identifier;
    std::string toCPP() const override { return "std::cin >> " + identifier + ";\n"; }
};

struct OutputPart {
    std::unique_ptr<ExprNode> expr;
    bool        isStringLiteral = false;
    std::string rawString;
};

struct OutputNode : public ASTNode {
    std::vector<OutputPart> parts;
    std::string toCPP() const override {
        std::string cpp = "std::cout";
        for (auto& part : parts) {
            if (part.isStringLiteral) cpp += " << \"" + part.rawString + "\"";
            else                       cpp += " << (" + part.expr->toCPP() + ")";
        }
        return cpp + " << std::endl;\n";
    }
};

struct BlockNode : public ASTNode {
    std::vector<std::unique_ptr<ASTNode>> body;
    std::string toCPP() const override {
        std::string cpp = "{\n";
        for (auto& stmt : body) cpp += "    " + stmt->toCPP();
        return cpp + "}\n";
    }
};

struct ChkNode : public ASTNode {
    std::unique_ptr<ExprNode>             condition;
    std::vector<std::unique_ptr<ASTNode>> body;
    std::unique_ptr<ASTNode>              elseBranch;

    std::string toCPP() const override {
        std::string cpp = "if (" + condition->toCPP() + ") {\n";
        for (auto& stmt : body) cpp += "    " + stmt->toCPP();
        cpp += "}";
        if (elseBranch) cpp += " else " + elseBranch->toCPP();
        return cpp + "\n";
    }
};

struct LpNode : public ASTNode {
    std::unique_ptr<ExprNode>             condition;
    std::vector<std::unique_ptr<ASTNode>> body;
    std::string toCPP() const override {
        std::string cpp = "while (" + condition->toCPP() + ") {\n";
        for (auto& node : body) cpp += "        " + node->toCPP();
        return cpp + "    }\n";
    }
};

struct FlpNode : public ASTNode {
    std::string               init;
    std::unique_ptr<ExprNode> condition;
    std::string               increment;
    std::vector<std::unique_ptr<ASTNode>> body;
    std::string toCPP() const override {
        std::string cpp = "for (" + init + "; " + condition->toCPP() + "; " + increment + ") {\n";
        for (auto& node : body) cpp += "        " + node->toCPP();
        return cpp + "    }\n";
    }
};

struct MatchCase {
    std::unique_ptr<ExprNode>             value;
    std::vector<std::unique_ptr<ASTNode>> body;
};

struct MatchNode : public ASTNode {
    std::unique_ptr<ExprNode>             subject;
    std::vector<MatchCase>                cases;
    std::vector<std::unique_ptr<ASTNode>> defaultBody;

    std::string toCPP() const override {
        bool stringMatch = false;
        for (auto& c : cases) {
            std::string v = c.value->toCPP();
            if (!v.empty() && v[0] == '"') { stringMatch = true; break; }
        }
        if (stringMatch) {
            std::string subj = subject->toCPP(), cpp;
            bool first = true;
            for (auto& c : cases) {
                cpp += first ? "if (" : " else if (";
                first = false;
                cpp += subj + " == " + c.value->toCPP() + ") {\n";
                for (auto& s : c.body) cpp += "    " + s->toCPP();
                cpp += "}";
            }
            if (!defaultBody.empty()) {
                cpp += " else {\n";
                for (auto& s : defaultBody) cpp += "    " + s->toCPP();
                cpp += "}";
            }
            return cpp + "\n";
        }
        std::string cpp = "switch (" + subject->toCPP() + ") {\n";
        for (auto& c : cases) {
            cpp += "    case " + c.value->toCPP() + ": {\n";
            for (auto& s : c.body) cpp += "        " + s->toCPP();
            cpp += "        break;\n    }\n";
        }
        if (!defaultBody.empty()) {
            cpp += "    default: {\n";
            for (auto& s : defaultBody) cpp += "        " + s->toCPP();
            cpp += "    }\n";
        }
        return cpp + "}\n";
    }
};

struct NamespaceWrapNode : public ASTNode {
    std::string name;
    std::vector<std::unique_ptr<ASTNode>> children;

    std::string toCPP() const override {
        // Emit in the same order as ProgramNode but wrapped in namespace
        std::string o = "namespace " + name + " {\n";
        for (auto& g : children)
            if (dynamic_cast<RawBlockNode*>(g.get())) o += g->toCPP() + "\n";
        for (auto& g : children)
            if (dynamic_cast<EnumDeclNode*>(g.get())) o += g->toCPP() + "\n";
        for (auto& g : children)
            if (auto* vd = dynamic_cast<VarDeclNode*>(g.get()))
                if (vd->isConst) o += g->toCPP();
        o += "\n";
        for (auto& g : children)
            if (dynamic_cast<StructDeclNode*>(g.get())) o += g->toCPP() + "\n";
        for (auto& g : children) {
            if (auto* fn = dynamic_cast<FnDeclNode*>(g.get())) {
                std::string retStr = fn->isReturnCustom
                    ? (fn->isReturnArray ? "std::vector<" + fn->returnCustomType + ">" : fn->returnCustomType)
                    : FnDeclNode::typeToString(fn->returnType, fn->isReturnArray);
                o += retStr + " " + fn->name + "(";
                for (size_t i = 0; i < fn->params.size(); ++i) {
                    o += FnDeclNode::typeToString(fn->params[i].type, fn->params[i].isArray,
                                                  fn->params[i].isCustom, fn->params[i].customTypeName)
                       + (fn->params[i].isReference ? "&" : "")
                       + " " + fn->params[i].name
                       + (i < fn->params.size() - 1 ? ", " : "");
                }
                o += ");\n";
            }
        }
        for (auto& g : children) {
            bool skip = dynamic_cast<StructDeclNode*>(g.get())
                     || dynamic_cast<EnumDeclNode*>(g.get())
                     || dynamic_cast<RawBlockNode*>(g.get())
                     || dynamic_cast<NamespaceWrapNode*>(g.get())
                     || (dynamic_cast<VarDeclNode*>(g.get()) && static_cast<VarDeclNode*>(g.get())->isConst);
            if (!skip) o += g->toCPP() + "\n";
        }
        o += "} // namespace " + name + "\n";
        // Bring all names into global scope so callers use them unqualified.
        // (Library code is opt-in; name conflicts are the library author's problem.)
        o += "using namespace " + name + ";\n";
        return o;
    }
};

struct ProgramNode : public ASTNode {
    std::vector<std::unique_ptr<ASTNode>> globals;
    std::vector<std::unique_ptr<ASTNode>> mainBlock;

    std::string toCPP() const override {
        std::string output = getBuiltinPreamble();

        for (auto& g : globals)
            if (dynamic_cast<RawBlockNode*>(g.get()) ||
                dynamic_cast<NamespaceWrapNode*>(g.get())) output += g->toCPP() + "\n";
        for (auto& g : globals)
            if (dynamic_cast<EnumDeclNode*>(g.get())) output += g->toCPP() + "\n";
        for (auto& g : globals)
            if (auto* vd = dynamic_cast<VarDeclNode*>(g.get()))
                if (vd->isConst) output += g->toCPP();
        output += "\n";
        for (auto& g : globals)
            if (dynamic_cast<StructDeclNode*>(g.get())) output += g->toCPP() + "\n";

        output += "// Function Prototypes\n";
        for (auto& g : globals) {
            if (auto* fn = dynamic_cast<FnDeclNode*>(g.get())) {
                std::string retStr = fn->isReturnCustom
                    ? (fn->isReturnArray ? "std::vector<" + fn->returnCustomType + ">" : fn->returnCustomType)
                    : FnDeclNode::typeToString(fn->returnType, fn->isReturnArray);
                output += retStr + " " + fn->name + "(";
                for (size_t i = 0; i < fn->params.size(); ++i) {
                    output += FnDeclNode::typeToString(fn->params[i].type, fn->params[i].isArray,
                                                       fn->params[i].isCustom, fn->params[i].customTypeName)
                           + (fn->params[i].isReference ? "&" : "")
                           + " " + fn->params[i].name
                           + (i < fn->params.size() - 1 ? ", " : "");
                }
                output += ");\n";
            }
        }

        output += "\n// Function Definitions\n";
        for (auto& g : globals) {
            bool skip = dynamic_cast<StructDeclNode*>(g.get())
                     || dynamic_cast<EnumDeclNode*>(g.get())
                     || dynamic_cast<RawBlockNode*>(g.get())
                     || dynamic_cast<NamespaceWrapNode*>(g.get())
                     || (dynamic_cast<VarDeclNode*>(g.get()) && static_cast<VarDeclNode*>(g.get())->isConst);
            if (!skip) output += g->toCPP() + "\n";
        }

        output += "int main() {\n";
        for (auto& stmt : mainBlock) output += "    " + stmt->toCPP();
        return output + "    return 0;\n}\n";
    }
};

class Parser {
public:
    bool quiet = false;

    explicit Parser(std::vector<Token> tokens, std::set<std::string>* included = nullptr,
                    std::map<std::string, std::set<std::string>>* feMap = nullptr,
                    bool targetWindows = false);
    std::unique_ptr<ProgramNode> parse();

private:
    std::vector<Token> tokens;
    size_t current       = 0;
    bool   hadError      = false;
    bool   targetWindows = false;

    std::set<std::string>  localIncluded;
    std::set<std::string>* includedFiles;
    std::set<std::string>  knownEnums;
    std::set<std::string>  knownNamespaces;

    std::map<std::string, std::set<std::string>>  localFileEnums;
    std::map<std::string, std::set<std::string>>* fileEnums;

    std::unique_ptr<ASTNode> declaration();
    std::unique_ptr<ASTNode> varDeclaration(TokenType type, bool isConst = false);
    std::unique_ptr<ASTNode> structDeclaration();
    std::unique_ptr<ASTNode> enumDeclaration();
    std::unique_ptr<ASTNode> fnDeclaration();
    std::unique_ptr<ASTNode> chkDeclaration();
    std::unique_ptr<ASTNode> lpDeclaration();
    std::unique_ptr<ASTNode> flpDeclaration();
    std::unique_ptr<ASTNode> matchDeclaration();
    std::unique_ptr<ASTNode> outputDeclaration();
    std::unique_ptr<ASTNode> inputDeclaration();

    std::unique_ptr<ExprNode> parseExpression();
    std::unique_ptr<ExprNode> parseLogicalOr();
    std::unique_ptr<ExprNode> parseLogicalAnd();
    std::unique_ptr<ExprNode> parseEquality();
    std::unique_ptr<ExprNode> parseComparison();
    std::unique_ptr<ExprNode> parseBitwiseOr();
    std::unique_ptr<ExprNode> parseBitwiseXor();
    std::unique_ptr<ExprNode> parseBitwiseAnd();
    std::unique_ptr<ExprNode> parseTerm();
    std::unique_ptr<ExprNode> parseBitshift();
    std::unique_ptr<ExprNode> parseFactor();
    std::unique_ptr<ExprNode> parsePrimary();

    void error(const std::string& message);
    bool  isAtEnd()    const;
    Token peek()       const;
    Token previous()   const;
    bool  check(TokenType type)          const;
    bool  checkNext(TokenType type)      const;
    bool  checkValue(const std::string&) const;
    bool  match(std::initializer_list<TokenType>);
    bool  matchValue(std::initializer_list<std::string>);
    bool  matchPrimitiveType();
    Token consume(TokenType type, const std::string& message);
    void  synchronize();
    Token advance() { if (!isAtEnd()) current++; return previous(); }
};