#include "parser.hpp"

std::string VarDeclNode::toCPP() const {
    std::string cppType;
    if (isCustomType) {
        cppType = customTypeName;
    } else {
        switch (primitiveType) {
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
    }

    if (isArray) cppType = "std::vector<" + cppType + ">";
    std::string outExpr = expression.empty() ? "" : " = " + expression;
    return cppType + " " + identifier + outExpr + ";\n";
}

Parser::Parser(std::vector<Token> tokens, std::set<std::string>* included)
    : tokens(std::move(tokens)), includedFiles(included ? included : &localIncluded) {}

std::unique_ptr<ProgramNode> Parser::parse() {
    auto program = std::make_unique<ProgramNode>();

    while (!isAtEnd() && peek().type != TokenType::EOF_TOKEN) {
        if (match({TokenType::ADD})) {
            Token fileNameToken = consume(TokenType::STRING_LITERAL, "Expected file path string after 'add'.");
            std::string filePath = fileNameToken.value;

            if (check(TokenType::SEMICOLON)) advance();

            if (includedFiles->count(filePath)) continue;
            includedFiles->insert(filePath);

            std::ifstream file(filePath);
            if (!file.is_open()) throw std::runtime_error("Could not open file: " + filePath);

            std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

            Lexer libLexer(source);
            auto libTokens = libLexer.tokenize();

            Parser libParser(libTokens, includedFiles);
            auto libAST = libParser.parse();

            for (auto& g : libAST->globals) {
                program->globals.push_back(std::move(g));
            }

            continue;
        }

        if (auto stmt = declaration()) {
            if (dynamic_cast<FnDeclNode*>(stmt.get()) || dynamic_cast<StructDeclNode*>(stmt.get())) {
                program->globals.push_back(std::move(stmt));
            } else {
                program->mainBlock.push_back(std::move(stmt));
            }
        }
    }
    return program;
}

std::unique_ptr<ASTNode> Parser::declaration() {
    try {
        if (matchPrimitiveType()) return varDeclaration(previous().type);

        if (match({TokenType::TYPE_STR})) return structDeclaration();
        if (match({TokenType::FN})) return fnDeclaration();
        if (match({TokenType::RET})) {
            auto node = std::make_unique<ReturnNode>();
            node->expression = collectExpression(TokenType::SEMICOLON);
            consume(TokenType::SEMICOLON, "Expected ';' after return.");
            return node;
        }

        if (match({TokenType::OUT})) return outputDeclaration();
        if (match({TokenType::IN}))  return inputDeclaration();
        if (match({TokenType::CHK})) return chkDeclaration();
        if (match({TokenType::LP}))  return lpDeclaration();
        if (match({TokenType::FLP})) return flpDeclaration();

        if (match({TokenType::IDENTIFIER})) {
            std::string target = previous().value;

            bool isCustomDecl = false;
            if (check(TokenType::IDENTIFIER)) isCustomDecl = true;
            if (check(TokenType::LBRACKET) && checkNext(TokenType::RBRACKET)) isCustomDecl = true;

            if (isCustomDecl) {
                auto node = std::make_unique<VarDeclNode>();
                node->isCustomType = true;
                node->customTypeName = target;
                if (match({TokenType::LBRACKET})) {
                    consume(TokenType::RBRACKET, "Expected ']'.");
                    node->isArray = true;
                }
                node->identifier = consume(TokenType::IDENTIFIER, "Expected variable name.").value;
                if (match({TokenType::ASSIGN})) node->expression = collectExpression(TokenType::SEMICOLON);
                consume(TokenType::SEMICOLON, "Expected ';'.");
                return node;
            }

            while (check(TokenType::DOT) || check(TokenType::LBRACKET)) {
                if (match({TokenType::DOT})) {
                    target += "." + consume(TokenType::IDENTIFIER, "Expected member name.").value;
                } else if (match({TokenType::LBRACKET})) {
                    target += "[" + collectExpression(TokenType::RBRACKET) + "]";
                    consume(TokenType::RBRACKET, "Expected ']'.");
                }
            }

            if (match({TokenType::LPAREN})) {
                auto node = std::make_unique<AssignNode>();
                std::string args = "";
                if (!check(TokenType::RPAREN)) args = collectExpression(TokenType::RPAREN);
                consume(TokenType::RPAREN, "Expected ')'.");
                consume(TokenType::SEMICOLON, "Expected ';'.");
                node->identifier = target + "(" + args + ")";
                node->expression = "";
                return node;
            }

            consume(TokenType::ASSIGN, "Expected '=' for assignment.");
            std::string expr = collectExpression(TokenType::SEMICOLON);
            consume(TokenType::SEMICOLON, "Expected ';'.");
            auto node = std::make_unique<AssignNode>();
            node->identifier = target;
            node->expression = expr;
            return node;
        }

        throw std::runtime_error("Unexpected token.");
    } catch (const std::runtime_error& error) {
        std::cerr << "Parser Error at line " << peek().line << ": " << error.what() << "\n";
        hadError = true;
        synchronize();
        return nullptr;
    }
}

std::unique_ptr<ASTNode> Parser::varDeclaration(TokenType type) {
    bool isArray = false;
    if (match({TokenType::LBRACKET})) {
        consume(TokenType::RBRACKET, "Expected ']'.");
        isArray = true;
    }
    Token name = consume(TokenType::IDENTIFIER, "Expected variable name.");
    std::string expr = "";
    if (match({TokenType::ASSIGN})) expr = collectExpression(TokenType::SEMICOLON);
    consume(TokenType::SEMICOLON, "Expected ';' after declaration.");

    auto node = std::make_unique<VarDeclNode>();
    node->primitiveType = type;
    node->isArray = isArray;
    node->identifier = name.value;
    node->expression = expr;
    return node;
}

std::unique_ptr<ASTNode> Parser::structDeclaration() {
    Token name = consume(TokenType::IDENTIFIER, "Expected struct name.");
    consume(TokenType::LBRACE, "Expected '{'.");

    auto node = std::make_unique<StructDeclNode>();
    node->identifier = name.value;

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (matchPrimitiveType()) {
            TokenType fType = previous().type;
            Token fName = consume(TokenType::IDENTIFIER, "Expected field name.");
            consume(TokenType::SEMICOLON, "Expected ';' after field.");
            node->fields.push_back({fType, fName.value});
        } else {
            throw std::runtime_error("Unsupported type in struct field. Found: '" + peek().value + "'");
        }
    }

    consume(TokenType::RBRACE, "Expected '}'.");
    consume(TokenType::SEMICOLON, "Expected ';' after struct definition.");
    return node;
}

std::unique_ptr<ASTNode> Parser::fnDeclaration() {
    TokenType rType = TokenType::TYPE_V;
    bool isReturnArray = false;

    if (matchPrimitiveType()) {
        rType = previous().type;
        if (match({TokenType::LBRACKET})) {
            consume(TokenType::RBRACKET, "Expected ']'.");
            isReturnArray = true;
        }
    }

    Token name = consume(TokenType::IDENTIFIER, "Expected function name.");
    consume(TokenType::LPAREN, "Expected '('.");

    auto node = std::make_unique<FnDeclNode>();
    node->name = name.value;
    node->returnType = rType;
    node->isReturnArray = isReturnArray;

    if (!check(TokenType::RPAREN)) {
        do {
            FnParam param;
            if (matchPrimitiveType()) {
                param.type = previous().type;
                param.isCustom = false;
            } else {
                param.customTypeName = consume(TokenType::IDENTIFIER, "Expected type name.").value;
                param.isCustom = true;
            }

            if (match({TokenType::LBRACKET})) {
                consume(TokenType::RBRACKET, "Expected ']'.");
                param.isArray = true;
            }

            param.isReference = match({TokenType::AMPERSAND});
            param.name = consume(TokenType::IDENTIFIER, "Expected parameter name.").value;

            node->params.push_back(std::move(param));
        } while (match({TokenType::COMMA}));
    }

    consume(TokenType::RPAREN, "Expected ')'.");
    consume(TokenType::LBRACE, "Expected '{'.");
    while (!check(TokenType::RBRACE) && !isAtEnd()) node->body.push_back(declaration());
    consume(TokenType::RBRACE, "Expected '}'.");

    return node;
}

std::unique_ptr<ASTNode> Parser::outputDeclaration() {
    auto node = std::make_unique<OutputNode>();
    do {
        OutputPart part;
        if (check(TokenType::STRING_LITERAL)) {
            part.value = advance().value;
            part.isVariable = false;
        } else {
            part.value = collectExpression(TokenType::COMMA);
            part.isVariable = true;
            if (part.value.empty()) throw std::runtime_error("Empty expression in 'out' statement.");
        }
        node->parts.push_back(part);
    } while (match({TokenType::COMMA}));

    consume(TokenType::SEMICOLON, "Expected ';' after out statement.");
    return node;
}

std::unique_ptr<ASTNode> Parser::inputDeclaration() {
    auto node = std::make_unique<InputNode>();
    Token var = consume(TokenType::IDENTIFIER, "Expected variable name.");
    node->identifier = var.value;
    consume(TokenType::SEMICOLON, "Expected ';'.");
    return node;
}

std::unique_ptr<ASTNode> Parser::chkDeclaration() {
    consume(TokenType::LPAREN, "Expected '('.");
    std::string condition = collectExpression(TokenType::RPAREN);
    consume(TokenType::RPAREN, "Expected ')'.");
    consume(TokenType::LBRACE, "Expected '{'.");
    auto node = std::make_unique<ChkNode>();
    node->condition = condition;
    while (peek().type != TokenType::RBRACE && !isAtEnd()) {
        if (auto stmt = declaration()) node->thenBranch.push_back(std::move(stmt));
    }
    consume(TokenType::RBRACE, "Expected '}'.");
    if (match({TokenType::EL})) {
        consume(TokenType::LBRACE, "Expected '{'.");
        while (!check(TokenType::RBRACE) && !isAtEnd()) {
            if (auto stmt = declaration()) node->elseBranch.push_back(std::move(stmt));
        }
        consume(TokenType::RBRACE, "Expected '}'.");
    }
    return node;
}

std::unique_ptr<ASTNode> Parser::lpDeclaration() {
    consume(TokenType::LPAREN, "Expected '('.");
    std::string condition = collectExpression(TokenType::RPAREN);
    consume(TokenType::RPAREN, "Expected ')'.");
    consume(TokenType::LBRACE, "Expected '{'.");
    auto node = std::make_unique<LpNode>();
    node->condition = condition;
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (auto stmt = declaration()) node->body.push_back(std::move(stmt));
    }
    consume(TokenType::RBRACE, "Expected '}'.");
    return node;
}

std::unique_ptr<ASTNode> Parser::flpDeclaration() {
    consume(TokenType::LPAREN, "Expected '('.");
    std::string init = collectExpression(TokenType::SEMICOLON);
    consume(TokenType::SEMICOLON, "Expected ';' after for-loop initializer.");
    std::string condition = collectExpression(TokenType::SEMICOLON);
    consume(TokenType::SEMICOLON, "Expected ';' after for-loop condition.");
    std::string increment = collectExpression(TokenType::RPAREN);
    consume(TokenType::RPAREN, "Expected ')' after for-loop header.");
    consume(TokenType::LBRACE, "Expected '{' to start for-loop body.");

    auto node = std::make_unique<FlpNode>();
    node->init = init;
    node->condition = condition;
    node->increment = increment;

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (auto stmt = declaration()) node->body.push_back(std::move(stmt));
    }

    consume(TokenType::RBRACE, "Expected '}' after for-loop body.");
    return node;
}

std::string Parser::collectExpression(TokenType terminator) {
    std::string expr;
    int pDepth = 0, brDepth = 0, bkDepth = 0;

    while (!isAtEnd()) {
        bool isTerm = (check(terminator));
        bool isSemi = (check(TokenType::SEMICOLON) && terminator != TokenType::SEMICOLON);

        if ((isTerm || isSemi) && pDepth == 0 && brDepth == 0 && bkDepth == 0) break;

        Token t = advance();
        if (t.type == TokenType::LPAREN) pDepth++;
        else if (t.type == TokenType::RPAREN) pDepth--;
        else if (t.type == TokenType::LBRACE) brDepth++;
        else if (t.type == TokenType::RBRACE) brDepth--;
        else if (t.type == TokenType::LBRACKET) bkDepth++;
        else if (t.type == TokenType::RBRACKET) bkDepth--;

        if (t.type == TokenType::EQ)         expr += " == ";
        else if (t.type == TokenType::NEQ)    expr += " != ";
        else if (t.type == TokenType::AND)    expr += " && ";
        else if (t.type == TokenType::OR)     expr += " || ";
        else if (t.type == TokenType::MODULO) expr += " % ";
        else if (t.type == TokenType::DOT)    expr += ".";
        else if (t.type == TokenType::NIL)    expr += "nullptr";
        else if (t.type == TokenType::STRING_LITERAL) expr += "\"" + t.value + "\"";
        else expr += t.value;

        expr += " ";
    }
    return expr;
}

std::string Parser::collectArgument() {
    std::string arg;
    int pDepth = 0, bkDepth = 0;
    while (!isAtEnd()) {
        if ((check(TokenType::COMMA) || check(TokenType::RPAREN)) && pDepth == 0 && bkDepth == 0) break;
        Token t = advance();
        if (t.type == TokenType::LPAREN) pDepth++;
        else if (t.type == TokenType::RPAREN) pDepth--;
        else if (t.type == TokenType::LBRACKET) bkDepth++;
        else if (t.type == TokenType::RBRACKET) bkDepth--;
        if (t.type == TokenType::STRING_LITERAL) arg += "\"" + t.value + "\"";
        else arg += t.value;
        arg += " ";
    }
    return arg;
}

bool Parser::matchPrimitiveType() {
    return match({
        TokenType::TYPE_I8, TokenType::TYPE_U8, TokenType::TYPE_I16,
        TokenType::TYPE_I, TokenType::TYPE_I32, TokenType::TYPE_U,
        TokenType::TYPE_U32, TokenType::TYPE_I64, TokenType::TYPE_LL,
        TokenType::TYPE_F, TokenType::TYPE_D, TokenType::TYPE_LD,
        TokenType::TYPE_S, TokenType::TYPE_B, TokenType::TYPE_V
    });
}

bool Parser::checkNext(TokenType type) const {
    if (current + 1 >= tokens.size()) return false;
    return tokens[current + 1].type == type;
}

bool Parser::isAtEnd() const { return peek().type == TokenType::EOF_TOKEN; }
Token Parser::peek() const { return tokens[current]; }
Token Parser::previous() const { return tokens[current - 1]; }
bool Parser::check(TokenType type) const { return isAtEnd() ? false : peek().type == type; }
bool Parser::match(std::initializer_list<TokenType> types) {
    for (TokenType type : types) { if (check(type)) { advance(); return true; } }
    return false;
}

Token Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    throw std::runtime_error(message + " Found: '" + peek().value + "'");
}

void Parser::synchronize() {
    advance();
    while (!isAtEnd()) {
        if (previous().type == TokenType::SEMICOLON) return;
        switch (peek().type) {
            case TokenType::TYPE_I: case TokenType::TYPE_F: case TokenType::TYPE_STR:
            case TokenType::CHK: case TokenType::LP: case TokenType::FLP:
            case TokenType::RET: case TokenType::FN: return;
            default: break;
        }
        advance();
    }
}