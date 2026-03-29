#include "parser.hpp"

std::string VarDeclNode::toCPP() const {
    std::string cppType;
    if (isCustomType) {
        cppType = customTypeName;
    } else {
        switch (primitiveType) {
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
    }

    std::string prefix = isConst ? "constexpr " : "";

    if (isArray) {
        std::string size = arraySize ? arraySize->toCPP() : "";
        std::string init = size.empty() ? "" : "(" + size + ")";
        return "std::vector<" + cppType + "> " + identifier + init + ";\n";
    }

    std::string outExpr = expression ? " = " + expression->toCPP() : "";
    return prefix + cppType + " " + identifier + outExpr + ";\n";
}

void Parser::error(const std::string& message) {
    hadError = true;
    if (!quiet) std::cerr << "Parser Error at line " << peek().line << ": " << message << "\n";
}

Parser::Parser(std::vector<Token> tokens, std::set<std::string>* included,
               std::map<std::string, std::set<std::string>>* feMap, bool targetWindows)
    : tokens(std::move(tokens)),
      targetWindows(targetWindows),
      includedFiles(included ? included : &localIncluded),
      fileEnums(feMap ? feMap : &localFileEnums) {}

std::unique_ptr<ProgramNode> Parser::parse() {
    auto program = std::make_unique<ProgramNode>();

    // Inject built-in game libraries (window, draw, font, input,
    // audio, noise, tween, tilemap) before the user's program.
    // Uses the same sub-parser path as 'add', so enums, consts and
    // functions all land in program->globals exactly as if the user
    // had written 'add "window.ers"; add "draw.ers"; ...'
    if (!includedFiles->count("__glib__")) {
        includedFiles->insert("__glib__");
        std::string glibSrc = targetWindows ? getBuiltinGWLibSource() : getBuiltinGLibSource();
        Lexer glibLexer(glibSrc);
        auto  glibTokens = glibLexer.tokenize();
        Parser glibParser(glibTokens, includedFiles, fileEnums, targetWindows);
        auto  glibAST = glibParser.parse();
        for (auto& e : glibParser.knownEnums) {
            (*fileEnums)["__glib__"].insert(e);
            knownEnums.insert(e);
        }
        for (auto& g : glibAST->globals)
            program->globals.push_back(std::move(g));
    }

    while (!isAtEnd() && peek().type != TokenType::EOF_TOKEN) {
        if (match({TokenType::ADD})) {
            Token fileNameToken = consume(TokenType::STRING_LITERAL, "Expected file path after 'add'.");
            std::string filePath = fileNameToken.value;
            if (check(TokenType::SEMICOLON)) advance();
            if (includedFiles->count(filePath)) {
                auto it = fileEnums->find(filePath);
                if (it != fileEnums->end())
                    for (auto& e : it->second) knownEnums.insert(e);
                continue;
            }
            includedFiles->insert(filePath);

            std::ifstream file(filePath);
            if (!file.is_open()) throw std::runtime_error("Could not open file: " + filePath);
            std::string source((std::istreambuf_iterator<char>(file)),
                                std::istreambuf_iterator<char>());

            // ── .ersl  library files: must start with `ns Name { ... }` ──
            bool isLibrary = (filePath.size() >= 5 &&
                              filePath.substr(filePath.size() - 5) == ".ersl");
            if (isLibrary) {
                // Lex the library to find the namespace wrapper
                Lexer nsLexer(source); nsLexer.quiet = true;
                auto  nsTokens = nsLexer.tokenize();
                // First non-whitespace token must be IDENTIFIER "ns"
                size_t ti = 0;
                while (ti < nsTokens.size() && nsTokens[ti].type == TokenType::EOF_TOKEN) ti++;
                bool hasNs = (ti < nsTokens.size() &&
                              nsTokens[ti].type == TokenType::IDENTIFIER &&
                              nsTokens[ti].value == "ns");
                if (!hasNs) {
                    std::cerr << "Warning: " << filePath
                              << " has no namespace block — skipped.\n";
                    continue;
                }
                // Extract namespace name and inner source
                std::string nsName;
                size_t nsStart = source.find("ns ");
                if (nsStart != std::string::npos) {
                    size_t nameStart = nsStart + 3;
                    while (nameStart < source.size() && source[nameStart] == ' ') nameStart++;
                    size_t nameEnd = nameStart;
                    while (nameEnd < source.size() &&
                           (std::isalnum(source[nameEnd]) || source[nameEnd] == '_')) nameEnd++;
                    nsName = source.substr(nameStart, nameEnd - nameStart);
                    // Find the opening brace
                    size_t braceOpen = source.find('{', nameEnd);
                    if (braceOpen != std::string::npos) {
                        // Extract inner content (strip outer braces)
                        size_t depth = 1, pos2 = braceOpen + 1, braceClose = std::string::npos;
                        while (pos2 < source.size() && depth > 0) {
                            if (source[pos2] == '{') depth++;
                            else if (source[pos2] == '}') { depth--; if (depth == 0) braceClose = pos2; }
                            pos2++;
                        }
                        if (braceClose != std::string::npos)
                            source = source.substr(braceOpen + 1, braceClose - braceOpen - 1);
                    }
                }
                if (!nsName.empty()) {
                    // Parse the inner content as a normal Eris file
                    Lexer libLexer(source);
                    auto  libTokens = libLexer.tokenize();
                    Parser libParser(libTokens, includedFiles, fileEnums, targetWindows);
                    auto  libAST = libParser.parse();

                    for (auto& e : libParser.knownEnums) (*fileEnums)[filePath].insert(e);
                    for (auto& e : libParser.knownEnums) knownEnums.insert(e);
                    // Register namespace so X.fn() → X::fn() in calling code
                    knownNamespaces.insert(nsName);
                    (*fileEnums)[filePath].insert(nsName); // reuse enum map for ns tracking

                    // Wrap all globals in a NamespaceWrapNode
                    auto nsNode = std::make_unique<NamespaceWrapNode>();
                    nsNode->name = nsName;
                    for (auto& g : libAST->globals)
                        nsNode->children.push_back(std::move(g));
                    program->globals.push_back(std::move(nsNode));
                }
                continue;
            }

            // ── Normal .ers file ──────────────────────────────────────────
            Lexer libLexer(source);
            auto  libTokens = libLexer.tokenize();
            Parser libParser(libTokens, includedFiles, fileEnums, targetWindows);
            auto  libAST = libParser.parse();

            for (auto& e : libParser.knownEnums) (*fileEnums)[filePath].insert(e);
            for (auto& e : libParser.knownEnums) knownEnums.insert(e);

            for (auto& g : libAST->globals)
                program->globals.push_back(std::move(g));
            continue;
        }

        if (auto stmt = declaration()) {
            bool isGlobal = dynamic_cast<FnDeclNode*>(stmt.get())
                         || dynamic_cast<StructDeclNode*>(stmt.get())
                         || dynamic_cast<EnumDeclNode*>(stmt.get())
                         || dynamic_cast<RawBlockNode*>(stmt.get())
                         || (dynamic_cast<VarDeclNode*>(stmt.get())
                             && static_cast<VarDeclNode*>(stmt.get())->isConst);
            if (isGlobal)
                program->globals.push_back(std::move(stmt));
            else
                program->mainBlock.push_back(std::move(stmt));
        }
    }
    return program;
}

std::unique_ptr<ASTNode> Parser::declaration() {
    try {
        if (match({TokenType::CONST})) {
            if (matchPrimitiveType())
                return varDeclaration(previous().type, /*isConst=*/true);
            throw std::runtime_error("Expected type after 'const'.");
        }
        if (match({TokenType::RAW_BLOCK})) {
            auto node = std::make_unique<RawBlockNode>();
            node->content = previous().value;
            return node;
        }
        if (matchPrimitiveType()) return varDeclaration(previous().type);
        if (match({TokenType::TYPE_STR})) return structDeclaration();
        if (match({TokenType::EN})) return enumDeclaration();
        if (match({TokenType::FN})) return fnDeclaration();
        if (match({TokenType::RET})) {
            auto node = std::make_unique<ReturnNode>();
            if (!check(TokenType::SEMICOLON))
                node->expression = parseExpression();
            consume(TokenType::SEMICOLON, "Expected ';' after return.");
            return node;
        }
        if (match({TokenType::BRK})) {
            consume(TokenType::SEMICOLON, "Expected ';' after 'brk'.");
            return std::make_unique<BreakNode>();
        }
        if (match({TokenType::CNT})) {
            consume(TokenType::SEMICOLON, "Expected ';' after 'cnt'.");
            return std::make_unique<ContinueNode>();
        }
        if (match({TokenType::INC, TokenType::DEC})) {
            std::string op = previous().value;
            std::string target = consume(TokenType::IDENTIFIER, "Expected variable name after increment/decrement.").value;
            consume(TokenType::SEMICOLON, "Expected ';' after statement.");
            auto node = std::make_unique<AssignNode>();
            node->identifier = op + target;
            return node;
        }
        if (match({TokenType::OUT})) return outputDeclaration();
        if (match({TokenType::IN}))  return inputDeclaration();
        if (match({TokenType::CHK}))   return chkDeclaration();
        if (match({TokenType::LP}))    return lpDeclaration();
        if (match({TokenType::FLP}))   return flpDeclaration();
        if (match({TokenType::MATCH})) return matchDeclaration();
        if (match({TokenType::IDENTIFIER})) {
            std::string target = previous().value;

            bool isCustomDecl = false;
            if (check(TokenType::IDENTIFIER)) {
                isCustomDecl = true;
            } else if (check(TokenType::LBRACKET)) {
                size_t la = 1;
                while (current + la < tokens.size() &&
                       tokens[current + la].type != TokenType::RBRACKET) la++;
                if (current + la + 1 < tokens.size() &&
                    tokens[current + la + 1].type == TokenType::IDENTIFIER)
                    isCustomDecl = true;
            }

            if (isCustomDecl) {
                auto node = std::make_unique<VarDeclNode>();
                node->isCustomType    = true;
                node->customTypeName  = target;
                if (match({TokenType::LBRACKET})) {
                    node->arraySize = parseExpression();
                    consume(TokenType::RBRACKET, "Expected ']'.");
                    node->isArray = true;
                }
                node->identifier = consume(TokenType::IDENTIFIER, "Expected variable name.").value;
                if (match({TokenType::ASSIGN})) node->expression = parseExpression();
                consume(TokenType::SEMICOLON, "Expected ';'.");
                return node;
            }

            while (check(TokenType::DOT) || check(TokenType::LBRACKET)) {
                if (match({TokenType::DOT})) {
                    std::string member = consume(TokenType::IDENTIFIER, "Expected member name.").value;
                    if (knownEnums.count(target) || knownNamespaces.count(target))
                        target += "::" + member;
                    else
                        target += "." + member;
                } else if (match({TokenType::LBRACKET})) {
                    auto idxExpr = parseExpression();
                    target += "[" + idxExpr->toCPP() + "]";
                    consume(TokenType::RBRACKET, "Expected ']'.");
                }
            }

            if (match({TokenType::LPAREN})) {
                auto call = std::make_unique<CallExprNode>();
                call->callee = target;
                if (!check(TokenType::RPAREN)) {
                    do { call->arguments.push_back(parseExpression()); }
                    while (match({TokenType::COMMA}));
                }
                consume(TokenType::RPAREN, "Expected ')'.");
                consume(TokenType::SEMICOLON, "Expected ';'.");
                auto node = std::make_unique<AssignNode>();
                node->identifier = call->toCPP();
                return node;
            }

            if (match({TokenType::INC})) {
                consume(TokenType::SEMICOLON, "Expected ';' after '++'.");
                auto node = std::make_unique<AssignNode>();
                node->identifier = target + "++";
                return node;
            }
            if (match({TokenType::DEC})) {
                consume(TokenType::SEMICOLON, "Expected ';' after '--'.");
                auto node = std::make_unique<AssignNode>();
                node->identifier = target + "--";
                return node;
            }

            {
                struct CompoundOp { TokenType tt; std::string op; };
                static const CompoundOp compoundOps[] = {
                    {TokenType::PLUS_ASSIGN,   "+="},
                    {TokenType::MINUS_ASSIGN,  "-="},
                    {TokenType::STAR_ASSIGN,   "*="},
                    {TokenType::SLASH_ASSIGN,  "/="},
                    {TokenType::MODULO_ASSIGN, "%="},
                    {TokenType::AND_ASSIGN,    "&="},
                    {TokenType::OR_ASSIGN,     "|="},
                    {TokenType::XOR_ASSIGN,    "^="},
                    {TokenType::SHL_ASSIGN,    "<<="},
                    {TokenType::SHR_ASSIGN,    ">>="},
                };
                for (auto& cop : compoundOps) {
                    if (match({cop.tt})) {
                        auto node = std::make_unique<AssignNode>();
                        node->identifier = target;
                        node->op         = cop.op;
                        node->expression = parseExpression();
                        consume(TokenType::SEMICOLON, "Expected ';' after compound assignment.");
                        return node;
                    }
                }
            }

            consume(TokenType::ASSIGN, "Expected '=' for assignment.");
            auto node = std::make_unique<AssignNode>();
            node->identifier  = target;
            node->expression  = parseExpression();
            consume(TokenType::SEMICOLON, "Expected ';'.");
            return node;
        }

        throw std::runtime_error("Unexpected token '" + peek().value + "'.");

    } catch (const std::runtime_error& err) {
        if (!quiet) std::cerr << "Parser Error at line " << peek().line << ": " << err.what() << "\n";
        hadError = true;
        synchronize();
        return nullptr;
    }
}

std::unique_ptr<ASTNode> Parser::varDeclaration(TokenType type, bool isConst) {
    auto node = std::make_unique<VarDeclNode>();
    node->primitiveType = type;
    node->isConst       = isConst;

    if (match({TokenType::LBRACKET})) {
        if (!check(TokenType::RBRACKET))
            node->arraySize = parseExpression();
        consume(TokenType::RBRACKET, "Expected ']'.");
        node->isArray = true;
    }

    node->identifier = consume(TokenType::IDENTIFIER, "Expected variable name.").value;

    if (match({TokenType::ASSIGN}))
        node->expression = parseExpression();

    consume(TokenType::SEMICOLON, "Expected ';' after declaration.");
    return node;
}

std::unique_ptr<ASTNode> Parser::structDeclaration() {
    Token name = consume(TokenType::IDENTIFIER, "Expected struct name.");
    consume(TokenType::LBRACE, "Expected '{'.");

    auto node = std::make_unique<StructDeclNode>();
    node->identifier = name.value;

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        StructField field;

        if (matchPrimitiveType()) {
            field.type     = previous().type;
            field.isCustom = false;
        } else if (check(TokenType::IDENTIFIER)) {
            field.customTypeName = advance().value;
            field.isCustom       = true;
        } else {
            throw std::runtime_error("Unsupported type in struct field.");
        }

        if (match({TokenType::LBRACKET})) {
            field.isArray = true;
            if (!check(TokenType::RBRACKET)) {
                auto sizeExpr  = parseExpression();
                field.arraySize = sizeExpr->toCPP();
            }
            consume(TokenType::RBRACKET, "Expected ']' in struct field.");
        }

        field.name = consume(TokenType::IDENTIFIER, "Expected field name.").value;
        consume(TokenType::SEMICOLON, "Expected ';' after field.");
        node->fields.push_back(std::move(field));
    }

    consume(TokenType::RBRACE,    "Expected '}'.");
    consume(TokenType::SEMICOLON, "Expected ';' after struct.");
    return node;
}

std::unique_ptr<ASTNode> Parser::enumDeclaration() {
    Token name = consume(TokenType::IDENTIFIER, "Expected enum name.");
    consume(TokenType::LBRACE, "Expected '{' after enum name.");

    auto node = std::make_unique<EnumDeclNode>();
    node->name = name.value;
    knownEnums.insert(name.value);

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        EnumValue ev;
        ev.name = consume(TokenType::IDENTIFIER, "Expected enum value name.").value;
        if (match({TokenType::ASSIGN})) {
            auto valExpr = parseExpression();
            ev.hasValue  = true;
            ev.value     = valExpr->toCPP();
        }
        node->values.push_back(std::move(ev));
        if (!check(TokenType::RBRACE))
            consume(TokenType::COMMA, "Expected ',' between enum values.");
    }

    consume(TokenType::RBRACE,    "Expected '}'.");
    consume(TokenType::SEMICOLON, "Expected ';' after enum.");
    return node;
}

std::unique_ptr<ASTNode> Parser::fnDeclaration() {
    auto node = std::make_unique<FnDeclNode>();

    if (matchPrimitiveType()) {
        node->returnType       = previous().type;
        node->isReturnCustom   = false;
        if (match({TokenType::LBRACKET})) {
            consume(TokenType::RBRACKET, "Expected ']'.");
            node->isReturnArray = true;
        }
    } else if (check(TokenType::IDENTIFIER)) {
        node->returnCustomType = advance().value;
        node->isReturnCustom   = true;
        if (match({TokenType::LBRACKET})) {
            consume(TokenType::RBRACKET, "Expected ']'.");
            node->isReturnArray = true;
        }
    } else {
        node->returnType     = TokenType::TYPE_V;
        node->isReturnCustom = false;
    }

    node->name = consume(TokenType::IDENTIFIER, "Expected function name.").value;
    consume(TokenType::LPAREN, "Expected '('.");

    if (!check(TokenType::RPAREN)) {
        do {
            FnParam param;
            if (matchPrimitiveType()) {
                param.type     = previous().type;
                param.isCustom = false;
            } else if (check(TokenType::IDENTIFIER)) {
                param.customTypeName = advance().value;
                param.isCustom       = true;
            } else {
                throw std::runtime_error("Expected parameter type.");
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
        if (auto stmt = declaration())
            node->body.push_back(std::move(stmt));
    }
    consume(TokenType::RBRACE, "Expected '}'.");
    return node;
}

std::unique_ptr<ASTNode> Parser::chkDeclaration() {
    consume(TokenType::LPAREN, "Expected '(' after 'chk'.");
    auto condition = parseExpression();
    consume(TokenType::RPAREN, "Expected ')'.");
    consume(TokenType::LBRACE, "Expected '{'.");

    auto node = std::make_unique<ChkNode>();
    node->condition = std::move(condition);

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (auto stmt = declaration()) node->body.push_back(std::move(stmt));
    }
    consume(TokenType::RBRACE, "Expected '}'.");

    if (match({TokenType::EL})) {
        if (match({TokenType::CHK}))
            node->elseBranch = chkDeclaration();
        else {
            consume(TokenType::LBRACE, "Expected '{' after 'el'.");
            auto elseBlock = std::make_unique<BlockNode>();
            while (!check(TokenType::RBRACE) && !isAtEnd())
                elseBlock->body.push_back(declaration());
            consume(TokenType::RBRACE, "Expected '}'.");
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
    consume(TokenType::LPAREN, "Expected '('.");

    std::string init;
    if (matchPrimitiveType()) {
        TokenType type = previous().type;
        Token     nm   = consume(TokenType::IDENTIFIER, "Expected variable name.");
        consume(TokenType::ASSIGN, "Expected '='.");
        auto expr = parseExpression();
        init = FnDeclNode::typeToString(type) + " " + nm.value + " = " + expr->toCPP();
        consume(TokenType::SEMICOLON, "Expected ';'.");
    } else {
        auto assign = declaration();
        init = assign->toCPP();
        if (!init.empty() && init.back() == '\n') init.pop_back();
        if (!init.empty() && init.back() == ';')  init.pop_back();
    }

    auto condition = parseExpression();
    consume(TokenType::SEMICOLON, "Expected ';' after condition.");

    std::string inc;
    if (match({TokenType::INC, TokenType::DEC})) {
        std::string op = previous().value;
        Token nm = consume(TokenType::IDENTIFIER, "Expected variable name after prefix ++/--.");
        inc = op + nm.value;
    } else {
        auto incExpr = parseExpression();
        struct CompoundOp { TokenType tt; std::string op; };
        static const CompoundOp compoundOps[] = {
            {TokenType::PLUS_ASSIGN,   "+="},
            {TokenType::MINUS_ASSIGN,  "-="},
            {TokenType::STAR_ASSIGN,   "*="},
            {TokenType::SLASH_ASSIGN,  "/="},
            {TokenType::MODULO_ASSIGN, "%="},
            {TokenType::AND_ASSIGN,    "&="},
            {TokenType::OR_ASSIGN,     "|="},
            {TokenType::XOR_ASSIGN,    "^="},
            {TokenType::SHL_ASSIGN,    "<<="},
            {TokenType::SHR_ASSIGN,    ">>="},
        };
        bool matched = false;
        for (auto& cop : compoundOps) {
            if (match({cop.tt})) {
                auto right = parseExpression();
                inc = incExpr->toCPP() + " " + cop.op + " " + right->toCPP();
                matched = true;
                break;
            }
        }
        if (!matched) {
            if (match({TokenType::ASSIGN})) {
                auto right = parseExpression();
                inc = incExpr->toCPP() + " = " + right->toCPP();
            } else {
                inc = incExpr->toCPP();
            }
        }
    }

    consume(TokenType::RPAREN, "Expected ')'.");
    consume(TokenType::LBRACE, "Expected '{'.");

    auto node = std::make_unique<FlpNode>();
    node->init      = init;
    node->condition = std::move(condition);
    node->increment = inc;

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (auto stmt = declaration()) node->body.push_back(std::move(stmt));
    }
    consume(TokenType::RBRACE, "Expected '}'.");
    return node;
}

std::unique_ptr<ASTNode> Parser::matchDeclaration() {
    consume(TokenType::LPAREN, "Expected '(' after 'match'.");
    auto subject = parseExpression();
    consume(TokenType::RPAREN, "Expected ')'.");
    consume(TokenType::LBRACE, "Expected '{' after match(...).");

    auto node = std::make_unique<MatchNode>();
    node->subject = std::move(subject);

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (match({TokenType::CASE})) {
            MatchCase mc;
            mc.value = parseExpression();
            consume(TokenType::LBRACE, "Expected '{' after case value.");
            while (!check(TokenType::RBRACE) && !isAtEnd()) {
                if (auto stmt = declaration()) mc.body.push_back(std::move(stmt));
            }
            consume(TokenType::RBRACE, "Expected '}'.");
            node->cases.push_back(std::move(mc));
        } else if (match({TokenType::EL})) {
            consume(TokenType::LBRACE, "Expected '{' after 'el' in match.");
            while (!check(TokenType::RBRACE) && !isAtEnd()) {
                if (auto stmt = declaration())
                    node->defaultBody.push_back(std::move(stmt));
            }
            consume(TokenType::RBRACE, "Expected '}'.");
        } else {
            throw std::runtime_error("Expected 'case' or 'el' inside match.");
        }
    }
    consume(TokenType::RBRACE, "Expected '}' to close match.");
    return node;
}

std::unique_ptr<ASTNode> Parser::outputDeclaration() {
    auto node = std::make_unique<OutputNode>();
    do {
        OutputPart part;
        if (check(TokenType::STRING_LITERAL)) {
            part.isStringLiteral = true;
            part.rawString       = advance().value;
        } else {
            part.isStringLiteral = false;
            part.expr            = parseExpression();
        }
        node->parts.push_back(std::move(part));
    } while (match({TokenType::COMMA}));
    consume(TokenType::SEMICOLON, "Expected ';' after out.");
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
    consume(TokenType::SEMICOLON, "Expected ';' after 'in'.");
    return node;
}

std::unique_ptr<ExprNode> Parser::parseExpression() { return parseLogicalOr(); }

std::unique_ptr<ExprNode> Parser::parseLogicalOr() {
    auto expr = parseLogicalAnd();
    while (match({TokenType::OR}) || matchValue({"||"})) {
        Token op = previous();
        auto  right = parseLogicalAnd();
        auto  bin = std::make_unique<BinaryExprNode>();
        bin->left    = std::move(expr);
        bin->opType  = op.type;
        bin->opValue = op.value;
        bin->right   = std::move(right);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseLogicalAnd() {
    auto expr = parseEquality();
    while (match({TokenType::AND}) || matchValue({"&&"})) {
        Token op = previous();
        auto  right = parseEquality();
        auto  bin = std::make_unique<BinaryExprNode>();
        bin->left    = std::move(expr);
        bin->opType  = op.type;
        bin->opValue = op.value;
        bin->right   = std::move(right);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseEquality() {
    auto expr = parseComparison();
    while (match({TokenType::EQ, TokenType::NEQ}) || matchValue({"==", "!="})) {
        Token op    = previous();
        auto  right = parseComparison();
        auto  bin = std::make_unique<BinaryExprNode>();
        bin->left    = std::move(expr);
        bin->opType  = op.type;
        bin->opValue = op.value;
        bin->right   = std::move(right);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseComparison() {
    auto expr = parseBitwiseOr();
    while (match({TokenType::LT, TokenType::GT, TokenType::LTE, TokenType::GTE})
        || matchValue({"<", ">", "<=", ">="})) {
        Token op    = previous();
        auto  right = parseBitwiseOr();
        auto  bin = std::make_unique<BinaryExprNode>();
        bin->left    = std::move(expr);
        bin->opType  = op.type;
        bin->opValue = op.value;
        bin->right   = std::move(right);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseBitwiseOr() {
    auto expr = parseBitwiseXor();
    while (match({TokenType::BOR})) {
        Token op    = previous();
        auto  right = parseBitwiseXor();
        auto  bin = std::make_unique<BinaryExprNode>();
        bin->left    = std::move(expr);
        bin->opType  = op.type;
        bin->opValue = "|";
        bin->right   = std::move(right);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseBitwiseXor() {
    auto expr = parseBitwiseAnd();
    while (match({TokenType::BXOR}) || matchValue({"^"})) {
        Token op    = previous();
        auto  right = parseBitwiseAnd();
        auto  bin = std::make_unique<BinaryExprNode>();
        bin->left    = std::move(expr);
        bin->opType  = TokenType::BXOR;
        bin->opValue = "^";
        bin->right   = std::move(right);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseBitwiseAnd() {
    auto expr = parseTerm();
    while (match({TokenType::BND})) {
        Token op    = previous();
        auto  right = parseTerm();
        auto  bin = std::make_unique<BinaryExprNode>();
        bin->left    = std::move(expr);
        bin->opType  = op.type;
        bin->opValue = "&";
        bin->right   = std::move(right);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseTerm() {
    auto expr = parseBitshift();
    while (matchValue({"+", "-"})) {
        Token op    = previous();
        auto  right = parseBitshift();
        auto  bin = std::make_unique<BinaryExprNode>();
        bin->left    = std::move(expr);
        bin->opType  = op.type;
        bin->opValue = op.value;
        bin->right   = std::move(right);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseBitshift() {
    auto expr = parseFactor();
    while (match({TokenType::SHL, TokenType::SHR}) || matchValue({"<<", ">>"})) {
        Token op    = previous();
        auto  right = parseFactor();
        auto  bin = std::make_unique<BinaryExprNode>();
        bin->left    = std::move(expr);
        bin->opType  = op.type;
        bin->opValue = (op.type == TokenType::SHL || op.value == "<<") ? "<<" : ">>";
        bin->right   = std::move(right);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parseFactor() {
    auto expr = parsePrimary();
    while (matchValue({"*", "/"}) || match({TokenType::MODULO})) {
        Token op    = previous();
        auto  right = parsePrimary();
        auto  bin = std::make_unique<BinaryExprNode>();
        bin->left    = std::move(expr);
        bin->opType  = op.type;
        bin->opValue = op.value;
        bin->right   = std::move(right);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<ExprNode> Parser::parsePrimary() {
    if (match({TokenType::CAST})) {
        consume(TokenType::LPAREN, "Expected '(' after 'cast'.");
        std::string targetType;
        if (matchPrimitiveType()) {
            targetType = FnDeclNode::typeToString(previous().type);
        } else if (check(TokenType::IDENTIFIER)) {
            targetType = advance().value;
        } else {
            throw std::runtime_error("Expected type inside cast(...).");
        }
        consume(TokenType::RPAREN, "Expected ')' after cast type.");
        auto operand = parsePrimary();
        auto node = std::make_unique<CastExprNode>();
        node->targetType  = targetType;
        node->expression  = std::move(operand);
        return node;
    }
    if (match({TokenType::INC})) {
        auto operand = parsePrimary();
        auto node = std::make_unique<UnaryExprNode>();
        node->op      = "++";
        node->operand = std::move(operand);
        return node;
    }
    if (match({TokenType::DEC})) {
        auto operand = parsePrimary();
        auto node = std::make_unique<UnaryExprNode>();
        node->op      = "--";
        node->operand = std::move(operand);
        return node;
    }
    if (match({TokenType::BNOT})) {
        auto operand = parsePrimary();
        auto node = std::make_unique<UnaryExprNode>();
        node->op      = "~";
        node->operand = std::move(operand);
        return node;
    }
    if (match({TokenType::NOT})) {
        auto operand = parsePrimary();
        auto node = std::make_unique<UnaryExprNode>();
        node->op      = "!";
        node->operand = std::move(operand);
        return node;
    }
    if (match({TokenType::NUMBER, TokenType::STRING_LITERAL,
               TokenType::NIL, TokenType::TRUE, TokenType::FALSE})) {
        auto node = std::make_unique<LiteralExprNode>();
        Token prev = previous();
        if      (prev.type == TokenType::STRING_LITERAL) node->value = "\"" + prev.value + "\"";
        else if (prev.type == TokenType::NIL)             node->value = "nullptr";
        else                                               node->value = prev.value;
        return node;
    }
    if (match({TokenType::IDENTIFIER})) {
        std::string name = previous().value;

        while (check(TokenType::DOT) || check(TokenType::LBRACKET)) {
            if (match({TokenType::DOT})) {
                std::string member = consume(TokenType::IDENTIFIER, "Expected property name.").value;
                if (knownEnums.count(name) || knownNamespaces.count(name))
                    name += "::" + member;
                else
                    name += "." + member;
            } else if (match({TokenType::LBRACKET})) {
                auto idx = parseExpression();
                consume(TokenType::RBRACKET, "Expected ']'.");
                name += "[" + idx->toCPP() + "]";
            }
        }
        if (match({TokenType::LPAREN})) {
            auto node = std::make_unique<CallExprNode>();
            node->callee = name;
            if (!check(TokenType::RPAREN)) {
                do { node->arguments.push_back(parseExpression()); }
                while (match({TokenType::COMMA}));
            }
            consume(TokenType::RPAREN, "Expected ')'.");
            return node;
        }

        if (match({TokenType::INC})) {
            auto operand = std::make_unique<VarExprNode>();
            operand->name = name;
            auto node = std::make_unique<UnaryExprNode>();
            node->op      = "++";
            node->postfix = true;
            node->operand = std::move(operand);
            return node;
        }
        if (match({TokenType::DEC})) {
            auto operand = std::make_unique<VarExprNode>();
            operand->name = name;
            auto node = std::make_unique<UnaryExprNode>();
            node->op      = "--";
            node->postfix = true;
            node->operand = std::move(operand);
            return node;
        }

        auto node = std::make_unique<VarExprNode>();
        node->name = name;
        return node;
    }
    if (match({TokenType::LPAREN})) {
        auto expr = parseExpression();
        consume(TokenType::RPAREN, "Expected ')'.");
        auto group = std::make_unique<GroupingExprNode>();
        group->expression = std::move(expr);
        return group;
    }
    if (matchValue({"-"})) {
        auto operand = parsePrimary();
        auto node = std::make_unique<UnaryExprNode>();
        node->op      = "-";
        node->operand = std::move(operand);
        return node;
    }

    throw std::runtime_error("Expected expression.");
}

bool  Parser::isAtEnd()    const { return peek().type == TokenType::EOF_TOKEN; }
Token Parser::peek()       const { return tokens[current]; }
Token Parser::previous()   const { return tokens[current - 1]; }
bool  Parser::check(TokenType type) const {
    return isAtEnd() ? false : peek().type == type;
}
bool  Parser::checkNext(TokenType type) const {
    if (current + 1 >= tokens.size()) return false;
    return tokens[current + 1].type == type;
}
bool  Parser::checkValue(const std::string& val) const {
    return isAtEnd() ? false : peek().value == val;
}

bool Parser::match(std::initializer_list<TokenType> types) {
    for (TokenType t : types) { if (check(t)) { advance(); return true; } }
    return false;
}

bool Parser::matchValue(std::initializer_list<std::string> values) {
    for (auto& v : values) { if (checkValue(v)) { advance(); return true; } }
    return false;
}

bool Parser::matchPrimitiveType() {
    return match({
        TokenType::TYPE_I8,  TokenType::TYPE_U8,
        TokenType::TYPE_I16, TokenType::TYPE_U16,
        TokenType::TYPE_I,   TokenType::TYPE_I32,
        TokenType::TYPE_U,   TokenType::TYPE_U32,
        TokenType::TYPE_I64, TokenType::TYPE_U64,
        TokenType::TYPE_L,   TokenType::TYPE_LL,
        TokenType::TYPE_F,   TokenType::TYPE_D,   TokenType::TYPE_LD,
        TokenType::TYPE_S,   TokenType::TYPE_B,   TokenType::TYPE_V
    });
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
            case TokenType::TYPE_I:   case TokenType::TYPE_F:
            case TokenType::TYPE_STR: case TokenType::CHK:
            case TokenType::LP:       case TokenType::FLP:
            case TokenType::RET:      case TokenType::FN:
            case TokenType::EN:       case TokenType::MATCH:
            case TokenType::CONST:    return;
            default: break;
        }
        advance();
    }
}