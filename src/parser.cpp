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
            case TokenType::TYPE_U64:   cppType = "uint64_t"; break;
            case TokenType::TYPE_L:     cppType = "long"; break;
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

    if (isArray) {
        std::string size = arraySize ? arraySize->toCPP() : "";
        std::string init = size.empty() ? "" : "(" + size + ")";
        return "std::vector<" + cppType + "> " + identifier + init + ";\n";
    }

    std::string outExpr = expression ? " = " + expression->toCPP() : "";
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

            for (auto& g : libAST->globals) program->globals.push_back(std::move(g));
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
            node->expression = parseExpression();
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
            if (check(TokenType::IDENTIFIER)) {
                isCustomDecl = true;
            } else if (check(TokenType::LBRACKET)) {
                size_t lookahead = 1;
                while (current + lookahead < tokens.size() && tokens[current + lookahead].type != TokenType::RBRACKET) {
                    lookahead++;
                }
                if (current + lookahead + 1 < tokens.size() && tokens[current + lookahead + 1].type == TokenType::IDENTIFIER) {
                    isCustomDecl = true;
                }
            }

            if (isCustomDecl) {
                auto node = std::make_unique<VarDeclNode>();
                node->isCustomType = true;
                node->customTypeName = target;

                if (match({TokenType::LBRACKET})) {
                    node->arraySize = parseExpression();
                    consume(TokenType::RBRACKET, "Expected ']'.");
                    node->isArray = true;
                }

                node->identifier = consume(TokenType::IDENTIFIER, "Expected variable name.").value;

                if (!node->isArray && match({TokenType::LBRACKET})) {
                    node->arraySize = parseExpression();
                    consume(TokenType::RBRACKET, "Expected ']'.");
                    node->isArray = true;
                }

                if (match({TokenType::ASSIGN})) node->expression = parseExpression();
                consume(TokenType::SEMICOLON, "Expected ';'.");
                return node;
            }

            while (check(TokenType::DOT) || check(TokenType::LBRACKET)) {
                if (match({TokenType::DOT})) {
                    target += "." + consume(TokenType::IDENTIFIER, "Expected member name.").value;
                } else if (match({TokenType::LBRACKET})) {
                    auto idxExpr = parseExpression();
                    target += "[" + idxExpr->toCPP() + "]";
                    consume(TokenType::RBRACKET, "Expected ']'.");
                }
            }

            if (match({TokenType::LPAREN})) {
                auto node = std::make_unique<AssignNode>();
                std::string args = "";
                if (!check(TokenType::RPAREN)) {
                    do {
                        auto argExpr = parseExpression();
                        args += argExpr->toCPP();
                        if (check(TokenType::COMMA)) args += ", ";
                    } while (match({TokenType::COMMA}));
                }
                consume(TokenType::RPAREN, "Expected ')'.");
                consume(TokenType::SEMICOLON, "Expected ';'.");
                node->identifier = target + "(" + args + ")";
                return node;
            }

            consume(TokenType::ASSIGN, "Expected '=' for assignment.");
            auto node = std::make_unique<AssignNode>();
            node->identifier = target;
            node->expression = parseExpression();
            consume(TokenType::SEMICOLON, "Expected ';'.");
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

std::unique_ptr<ExprNode> Parser::parseExpression() {
    return parseLogicalOr();
}

std::unique_ptr<ExprNode> Parser::parseLogicalOr() {
    auto expr = parseLogicalAnd();
    while (match({TokenType::OR}) || matchValue({"||"})) {
        Token op = previous();
        auto right = parseLogicalAnd();
        auto binary = std::make_unique<BinaryExprNode>();
        binary->left = std::move(expr);
        binary->opType = op.type;
        binary->opValue = op.value;
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseLogicalAnd() {
    auto expr = parseEquality();
    while (match({TokenType::AND}) || matchValue({"&&"})) {
        Token op = previous();
        auto right = parseEquality();
        auto binary = std::make_unique<BinaryExprNode>();
        binary->left = std::move(expr);
        binary->opType = op.type;
        binary->opValue = op.value;
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseEquality() {
    auto expr = parseComparison();
    while (match({TokenType::EQ, TokenType::NEQ}) || matchValue({"==", "!="})) {
        Token op = previous();
        auto right = parseComparison();
        auto binary = std::make_unique<BinaryExprNode>();
        binary->left = std::move(expr);
        binary->opType = op.type;
        binary->opValue = op.value;
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseComparison() {
    auto expr = parseTerm();
    while (match({TokenType::LT, TokenType::GT, TokenType::LTE, TokenType::GTE}) || matchValue({"<", ">", "<=", ">="})) {
        Token op = previous();
        auto right = parseTerm();
        auto binary = std::make_unique<BinaryExprNode>();
        binary->left = std::move(expr);
        binary->opType = op.type;
        binary->opValue = op.value;
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseTerm() {
    auto expr = parseFactor();
    while (matchValue({"+", "-"})) {
        Token op = previous();
        auto right = parseFactor();
        auto binary = std::make_unique<BinaryExprNode>();
        binary->left = std::move(expr);
        binary->opType = op.type;
        binary->opValue = op.value;
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseFactor() {
    auto expr = parsePrimary();
    while (matchValue({"*", "/", "%"}) || match({TokenType::MODULO})) {
        Token op = previous();
        auto right = parsePrimary();
        auto binary = std::make_unique<BinaryExprNode>();
        binary->left = std::move(expr);
        binary->opType = op.type;
        binary->opValue = op.value;
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parsePrimary() {
    if (match({TokenType::NUMBER, TokenType::STRING_LITERAL, TokenType::NIL, TokenType::TRUE, TokenType::FALSE})) {
        auto node = std::make_unique<LiteralExprNode>();
        Token prev = previous();

        if (prev.type == TokenType::STRING_LITERAL) node->value = "\"" + prev.value + "\"";
        else if (prev.type == TokenType::NIL) node->value = "nullptr";
        else node->value = prev.value;

        return node;
    }

    if (match({TokenType::IDENTIFIER})) {
        std::string name = previous().value;
        while (check(TokenType::DOT) || check(TokenType::LBRACKET)) {
            if (match({TokenType::DOT})) {
                name += "." + consume(TokenType::IDENTIFIER, "Expected property name").value;
            } else if (match({TokenType::LBRACKET})) {
                auto indexExpr = parseExpression();
                consume(TokenType::RBRACKET, "Expected ']'");
                name += "[" + indexExpr->toCPP() + "]";
            }
        }
        if (match({TokenType::LPAREN})) {
            auto node = std::make_unique<CallExprNode>();
            node->callee = name;
            if (!check(TokenType::RPAREN)) {
                do { node->arguments.push_back(parseExpression()); }
                while (match({TokenType::COMMA}));
            }
            consume(TokenType::RPAREN, "Expected ')' after arguments.");
            return node;
        }
        auto node = std::make_unique<VarExprNode>();
        node->name = name;
        return node;
    }

    if (match({TokenType::LPAREN})) {
        auto expr = parseExpression();
        consume(TokenType::RPAREN, "Expected ')' after expression.");
        auto group = std::make_unique<GroupingExprNode>();
        group->expression = std::move(expr);
        return group;
    }

    if (matchValue({"-"})) {
        Token op = previous();
        auto right = parsePrimary();
        auto left = std::make_unique<LiteralExprNode>();
        left->value = "0.0";
        auto binary = std::make_unique<BinaryExprNode>();
        binary->left = std::move(left);
        binary->opType = op.type;
        binary->opValue = "-";
        binary->right = std::move(right);
        return binary;
    }
    throw std::runtime_error("Expected expression.");
}

std::unique_ptr<ASTNode> Parser::varDeclaration(TokenType type) {
    auto node = std::make_unique<VarDeclNode>();
    node->primitiveType = type;

    if (match({TokenType::LBRACKET})) {
        node->arraySize = parseExpression();
        consume(TokenType::RBRACKET, "Expected ']'.");
        node->isArray = true;
    }

    Token name = consume(TokenType::IDENTIFIER, "Expected variable name.");
    node->identifier = name.value;

    if (!node->isArray && match({TokenType::LBRACKET})) {
        node->arraySize = parseExpression();
        consume(TokenType::RBRACKET, "Expected ']'.");
        node->isArray = true;
    }

    if (match({TokenType::ASSIGN})) {
        node->expression = parseExpression();
    }

    consume(TokenType::SEMICOLON, "Expected ';' after declaration.");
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
        } else throw std::runtime_error("Unsupported type in struct field.");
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
                if (!check(TokenType::RBRACKET)) parseExpression();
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
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (auto stmt = declaration()) {
            node->body.push_back(std::move(stmt));
        }
    }
    consume(TokenType::RBRACE, "Expected '}'.");
    return node;
}

std::unique_ptr<ASTNode> Parser::outputDeclaration() {
    auto node = std::make_unique<OutputNode>();
    do {
        OutputPart part;
        if (check(TokenType::STRING_LITERAL)) {
            part.isStringLiteral = true;
            part.rawString = advance().value;
        } else {
            part.isStringLiteral = false;
            part.expr = parseExpression();
        }
        node->parts.push_back(std::move(part));
    } while (match({TokenType::COMMA}));
    consume(TokenType::SEMICOLON, "Expected ';' after out statement.");
    return node;
}

std::unique_ptr<ASTNode> Parser::inputDeclaration() {
    auto node = std::make_unique<InputNode>();
    std::string target = consume(TokenType::IDENTIFIER, "Expected variable name.").value;
    while (check(TokenType::DOT) || check(TokenType::LBRACKET)) {
        if (match({TokenType::DOT})) {
            target += "." + consume(TokenType::IDENTIFIER, "Expected member name.").value;
        } else if (match({TokenType::LBRACKET})) {
            auto idxExpr = parseExpression();
            target += "[" + idxExpr->toCPP() + "]";
            consume(TokenType::RBRACKET, "Expected ']'.");
        }
    }

    node->identifier = target;
    consume(TokenType::SEMICOLON, "Expected ';' after 'in' statement.");
    return node;
}

std::unique_ptr<ASTNode> Parser::chkDeclaration() {
    consume(TokenType::LPAREN, "Expected '(' after 'chk'.");
    auto condition = parseExpression();
    consume(TokenType::RPAREN, "Expected ')' after condition.");
    consume(TokenType::LBRACE, "Expected '{' to start chk body.");
    auto node = std::make_unique<ChkNode>();
    node->condition = std::move(condition);
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (auto stmt = declaration()) {
            node->body.push_back(std::move(stmt));
        }
    }
    consume(TokenType::RBRACE, "Expected '}' after chk body.");
    if (match({TokenType::EL})) {
        if (match({TokenType::CHK})) node->elseBranch = chkDeclaration();
        else {
            consume(TokenType::LBRACE, "Expected '{' after 'el'.");
            auto elseBlock = std::make_unique<BlockNode>();
            while (!check(TokenType::RBRACE) && !isAtEnd()) elseBlock->body.push_back(declaration());
            consume(TokenType::RBRACE, "Expected '}' after else body.");
            node->elseBranch = std::move(elseBlock);
        }
    }
    return node;
}

std::unique_ptr<ASTNode> Parser::lpDeclaration() {
    consume(TokenType::LPAREN, "Expected '('.");
    auto condition = parseExpression();
    consume(TokenType::RPAREN, "Expected ')'.");
    consume(TokenType::LBRACE, "Expected '{'.");
    auto node = std::make_unique<LpNode>();
    node->condition = std::move(condition);
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (auto stmt = declaration()) node->body.push_back(std::move(stmt));
    }
    consume(TokenType::RBRACE, "Expected '}'.");
    return node;
}

std::unique_ptr<ASTNode> Parser::flpDeclaration() {
    consume(TokenType::LPAREN, "Expected '(' after 'flp'.");

    std::string init;
    if (matchPrimitiveType()) {
        TokenType type = previous().type;
        Token name = consume(TokenType::IDENTIFIER, "Expected variable name.");
        consume(TokenType::ASSIGN, "Expected '=' in loop initialization.");
        auto expr = parseExpression();
        init = FnDeclNode::typeToString(type) + " " + name.value + " = " + expr->toCPP();
        consume(TokenType::SEMICOLON, "Expected ';' after loop initialization.");
    }
    else {
        auto assign = declaration();
        init = assign->toCPP();
        if (!init.empty() && init.back() == '\n') init.pop_back();
        if (!init.empty() && init.back() == ';') init.pop_back();
    }

    auto condition = parseExpression();
    consume(TokenType::SEMICOLON, "Expected ';' after loop condition.");

    std::string inc;
    auto incrementExpr = parseExpression();
    if (match({TokenType::ASSIGN})) {
        auto right = parseExpression();
        inc = incrementExpr->toCPP() + " = " + right->toCPP();
    } else {
        inc = incrementExpr->toCPP();
    }

    consume(TokenType::RPAREN, "Expected ')' after for-loop header.");
    consume(TokenType::LBRACE, "Expected '{' to start for-loop body.");

    auto node = std::make_unique<FlpNode>();
    node->init = init;
    node->condition = std::move(condition);
    node->increment = inc;

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (auto stmt = declaration()) node->body.push_back(std::move(stmt));
    }
    consume(TokenType::RBRACE, "Expected '}' after for-loop body.");
    return node;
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
bool Parser::checkValue(const std::string& val) const { return isAtEnd() ? false : peek().value == val; }
bool Parser::match(std::initializer_list<TokenType> types) {
    for (TokenType type : types) { if (check(type)) { advance(); return true; } }
    return false;
}
bool Parser::matchValue(std::initializer_list<std::string> values) {
    for (const auto& val : values) { if (checkValue(val)) { advance(); return true; } }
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