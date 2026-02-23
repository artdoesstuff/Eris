#include "parser.hpp"

std::string VarDeclNode::toCPP() const {
    std::string cppType;
    switch (varType) {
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
        case TokenType::TYPE_V:     cppType = "std::vector<int>"; break;
        default: cppType = "auto"; break;
    }

    return cppType + " " + identifier + " = " + expression + ";\n";
}

std::string StructDeclNode::toCPP() const {
    return "struct " + identifier + " {\n};\n";
}

Parser::Parser(std::vector<Token> tokens) : tokens(std::move(tokens)) {}

std::unique_ptr<ProgramNode> Parser::parse() {
    auto program = std::make_unique<ProgramNode>();

    while (!isAtEnd() && peek().type != TokenType::EOF_TOKEN) {
        if (auto stmt = declaration()) {
            if (dynamic_cast<FnDeclNode*>(stmt.get())) {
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
        if (match({
            TokenType::TYPE_I8, TokenType::TYPE_U8, TokenType::TYPE_I16,
            TokenType::TYPE_I, TokenType::TYPE_I32, TokenType::TYPE_U,
            TokenType::TYPE_U32, TokenType::TYPE_I64, TokenType::TYPE_LL,
            TokenType::TYPE_F, TokenType::TYPE_D, TokenType::TYPE_LD,
            TokenType::TYPE_S, TokenType::TYPE_B, TokenType::TYPE_V
        })) {
            return varDeclaration(previous().type);
        }

        if (match({TokenType::TYPE_STR})) return structDeclaration();
        if (match({TokenType::FN})) return fnDeclaration();

        if (match({TokenType::OUT})) return outputDeclaration();
        if (match({TokenType::IN}))  return inputDeclaration();

        if (match({TokenType::CHK})) return chkDeclaration();
        if (match({TokenType::LP}))  return lpDeclaration();
        if (match({TokenType::FLP})) return flpDeclaration();

        if (match({TokenType::IDENTIFIER})) {
            std::string name = previous().value;

            if (match({TokenType::LPAREN})) {
                auto node = std::make_unique<FnCallNode>();
                node->name = name;

                if (!check(TokenType::RPAREN)) {
                    do {
                        std::string arg = collectArgument();
                        node->args.push_back(arg);
                    } while (match({TokenType::COMMA}));
                }

                consume(TokenType::RPAREN, "Expected ')' after arguments.");
                consume(TokenType::SEMICOLON, "Expected ';' after function call.");
                return node;
            }

            consume(TokenType::ASSIGN, "Expected '=' for assignment.");
            std::string expr = collectExpression(TokenType::SEMICOLON);
            consume(TokenType::SEMICOLON, "Expected ';'.");

            auto node = std::make_unique<AssignNode>();
            node->identifier = name;
            node->expression = expr;
            return node;
        }

        throw std::runtime_error("Unexpected token: " + peek().value);

    } catch (const std::runtime_error& error) {
        std::cerr << "Parser Error at line " << peek().line << ": " << error.what() << "\n";
        hadError = true;
        synchronize();
        return nullptr;
    }
}

std::unique_ptr<ASTNode> Parser::varDeclaration(TokenType type) {
    Token name = consume(TokenType::IDENTIFIER, "Expected variable name.");
    consume(TokenType::ASSIGN, "Expected '=' after variable name.");

    std::string expr = collectExpression(TokenType::SEMICOLON);
    consume(TokenType::SEMICOLON, "Expected ';' after declaration.");

    auto node = std::make_unique<VarDeclNode>();
    node->varType = type;
    node->identifier = name.value;
    node->expression = expr;

    return node;
}

std::unique_ptr<ASTNode> Parser::assignmentDeclaration() {
    std::string name = previous().value;
    consume(TokenType::ASSIGN, "Expected '=' for assignment.");

    std::string expr = collectExpression(TokenType::SEMICOLON);
    consume(TokenType::SEMICOLON, "Expected ';'.");

    auto node = std::make_unique<AssignNode>();
    node->identifier = name;
    node->expression = expr;
    return node;
}

std::unique_ptr<ASTNode> Parser::structDeclaration() {
    Token name = consume(TokenType::IDENTIFIER, "Expected struct name.");
    consume(TokenType::LBRACE, "Expected '{' before struct body.");
    consume(TokenType::RBRACE, "Expected '}' after struct body.");
    consume(TokenType::SEMICOLON, "Expected ';' after struct declaration.");

    auto node = std::make_unique<StructDeclNode>();
    node->identifier = name.value;
    return node;
}

std::unique_ptr<ASTNode> Parser::fnDeclaration() {
    Token name = consume(TokenType::IDENTIFIER, "Expected function name.");
    consume(TokenType::LPAREN, "Expected '('.");

    auto node = std::make_unique<FnDeclNode>();
    node->name = name.value;

    if (!check(TokenType::RPAREN)) {
        do {
            TokenType pType = advance().type;
            bool isRef = false;

            if (match({TokenType::AMPERSAND})) {
                isRef = true;
            }

            Token pName = consume(TokenType::IDENTIFIER, "Expected parameter name.");
            node->params.push_back({pType, pName.value, isRef});
        } while (match({TokenType::COMMA}));
    }
    consume(TokenType::RPAREN, "Expected ')'.");
    consume(TokenType::LBRACE, "Expected '{'.");

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        node->body.push_back(declaration());
    }
    consume(TokenType::RBRACE, "Expected '}'.");
    return node;
}

std::unique_ptr<ASTNode> Parser::outputDeclaration() {
    auto node = std::make_unique<OutputNode>();

    do {
        OutputPart part;
        if (match({TokenType::STRING_LITERAL, TokenType::IDENTIFIER, TokenType::NUMBER})) {
            part.value = previous().value;
            part.isVariable = (previous().type != TokenType::STRING_LITERAL);
        } else {
            throw std::runtime_error("Expected string, variable, or number in 'out' list.");
        }
        node->parts.push_back(part);

    } while (match({TokenType::COMMA}));

    consume(TokenType::SEMICOLON, "Expected ';' after out statement.");
    return node;
}

std::unique_ptr<ASTNode> Parser::inputDeclaration() {
    auto node = std::make_unique<InputNode>();
    Token var = consume(TokenType::IDENTIFIER, "Expected variable name after 'in'.");
    node->identifier = var.value;
    consume(TokenType::SEMICOLON, "Expected ';' after in statement.");
    return node;
}

std::unique_ptr<ASTNode> Parser::chkDeclaration() {
    consume(TokenType::LPAREN, "Expected '(' after chk.");

    std::string condition = collectExpression(TokenType::RPAREN);
    consume(TokenType::RPAREN, "Expected ')' after condition.");

    consume(TokenType::LBRACE, "Expected '{' to start chk block.");

    auto node = std::make_unique<ChkNode>();
    node->condition = condition;

    while (peek().type != TokenType::RBRACE && !isAtEnd()) {
        if (auto stmt = declaration()) {
            node->thenBranch.push_back(std::move(stmt));
        }
    }
    consume(TokenType::RBRACE, "Expected '}' after chk block.");

    if (match({TokenType::EL})) {
        consume(TokenType::LBRACE, "Expected '{' after el.");
        while (!check(TokenType::RBRACE) && !isAtEnd()) {
            if (auto stmt = declaration()) {
                node->elseBranch.push_back(std::move(stmt));
            }
        }
        consume(TokenType::RBRACE, "Expected '}' after el block.");
    }

    return node;
}

std::unique_ptr<ASTNode> Parser::lpDeclaration() {
    consume(TokenType::LPAREN, "Expected '(' after lp.");
    std::string condition = collectExpression(TokenType::RPAREN);
    consume(TokenType::RPAREN, "Expected ')' after lp condition.");
    consume(TokenType::LBRACE, "Expected '{' to start lp block.");

    auto node = std::make_unique<LpNode>();
    node->condition = condition;
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (auto stmt = declaration()) node->body.push_back(std::move(stmt));
    }
    consume(TokenType::RBRACE, "Expected '}' after lp block.");
    return node;
}

std::unique_ptr<ASTNode> Parser::flpDeclaration() {
    consume(TokenType::LPAREN, "Expected '(' after flp.");

    std::string initStr;
    if (auto initNode = declaration()) {
        initStr = initNode->toCPP();

        if (!initStr.empty() && initStr.back() == '\n') initStr.pop_back();
        if (!initStr.empty() && initStr.back() == ';') initStr.pop_back();
    }

    std::string condition = collectExpression(TokenType::SEMICOLON);
    consume(TokenType::SEMICOLON, "Expected ';' after flp condition.");

    std::string increment = collectExpression(TokenType::RPAREN);
    consume(TokenType::RPAREN, "Expected ')' after flp header.");

    consume(TokenType::LBRACE, "Expected '{' to start flp block.");

    auto node = std::make_unique<FlpNode>();
    node->init = initStr;
    node->condition = condition;
    node->increment = increment;

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (auto stmt = declaration()) node->body.push_back(std::move(stmt));
    }
    consume(TokenType::RBRACE, "Expected '}' after flp block.");

    return node;
}

std::string Parser::collectExpression(TokenType terminator) {
    std::string expr;
    int parenDepth = 0;

    while (!isAtEnd()) {
        if (check(terminator) && parenDepth == 0) break;

        Token t = advance();

        if (t.type == TokenType::LPAREN) parenDepth++;
        if (t.type == TokenType::RPAREN) parenDepth--;

        if (t.type == TokenType::EQ)         expr += " == ";
        else if (t.type == TokenType::NEQ)    expr += " != ";
        else if (t.type == TokenType::AND)    expr += " && ";
        else if (t.type == TokenType::OR)     expr += " || ";
        else if (t.type == TokenType::MODULO) expr += " % ";
        else if (t.type == TokenType::STRING_LITERAL) expr += "\"" + t.value + "\"";
        else expr += t.value;

        expr += " ";
    }
    return expr;
}

std::string Parser::collectArgument() {
    std::string arg;
    while (!check(TokenType::COMMA) && !check(TokenType::RPAREN) && !isAtEnd()) {
        Token t = advance();
        if (t.type == TokenType::STRING_LITERAL) arg += "\"" + t.value + "\"";
        else arg += t.value;
        arg += " ";
    }
    return arg;
}

bool Parser::isAtEnd() const { return peek().type == TokenType::EOF_TOKEN; }
Token Parser::peek() const { return tokens[current]; }
Token Parser::previous() const { return tokens[current - 1]; }

bool Parser::check(TokenType type) const {
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::match(std::initializer_list<TokenType> types) {
    for (TokenType type : types) {
        if (check(type)) {
            advance();
            return true;
        }
    }
    return false;
}

Token Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    throw std::runtime_error(message);
}

void Parser::synchronize() {
    advance();
    while (!isAtEnd()) {
        if (previous().type == TokenType::SEMICOLON) return;
        switch (peek().type) {
            case TokenType::TYPE_I: case TokenType::TYPE_F: case TokenType::TYPE_STR:
            case TokenType::CHK: case TokenType::LP: case TokenType::FLP:
                return;
            default: break;
        }
        advance();
    }
}