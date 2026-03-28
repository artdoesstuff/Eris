#include "lexer.hpp"
#include <cctype>
#include <iostream>

Lexer::Lexer(std::string source)
    : src(std::move(source)), pos(0), line(1), column(1), hadError(false) {

    keywords = {
        {"i8",   TokenType::TYPE_I8},    {"u8",   TokenType::TYPE_U8},
        {"i16",  TokenType::TYPE_I16},   {"u16",  TokenType::TYPE_U16},
        {"i",    TokenType::TYPE_I},     {"u",    TokenType::TYPE_U},
        {"i32",  TokenType::TYPE_I32},   {"u32",  TokenType::TYPE_U32},
        {"i64",  TokenType::TYPE_I64},   {"u64",  TokenType::TYPE_U64},
        {"l",    TokenType::TYPE_L},     {"ll",   TokenType::TYPE_LL},
        {"f",    TokenType::TYPE_F},
        {"d",    TokenType::TYPE_D},     {"ld",   TokenType::TYPE_LD},
        {"s",    TokenType::TYPE_S},     {"str",  TokenType::TYPE_STR},
        {"b",    TokenType::TYPE_B},     {"v",    TokenType::TYPE_V},
        {"true", TokenType::TRUE},       {"false",TokenType::FALSE},
        {"nil",  TokenType::NIL},
        {"eq",   TokenType::EQ},         {"neq",  TokenType::NEQ},
        {"lt",   TokenType::LT},         {"gt",   TokenType::GT},
        {"lte",  TokenType::LTE},        {"gte",  TokenType::GTE},
        {"and",  TokenType::AND},        {"or",   TokenType::OR},
        {"not",  TokenType::NOT},
        {"bnd",  TokenType::BND},        {"bor",  TokenType::BOR},
        {"bxor", TokenType::BXOR},       {"bnot", TokenType::BNOT},
        {"shl",  TokenType::SHL},        {"shr",  TokenType::SHR},
        {"lp",   TokenType::LP},         {"flp",  TokenType::FLP},
        {"fn",   TokenType::FN},         {"ret",  TokenType::RET},
        {"chk",  TokenType::CHK},        {"el",   TokenType::EL},
        {"add",  TokenType::ADD},
        {"brk",  TokenType::BRK},        {"cnt",  TokenType::CNT},
        {"const",TokenType::CONST},
        {"en",   TokenType::EN},
        {"match",TokenType::MATCH},      {"case", TokenType::CASE},
        {"cast", TokenType::CAST},
        {"raw",  TokenType::RAW},
        {"in",   TokenType::IN},         {"out",  TokenType::OUT}
    };
}

std::vector<Token> Lexer::tokenize() {
    while (!isAtEnd()) {
        scanToken();
        if (hadError)
            return { Token{TokenType::ERROR_TOKEN, "LEX_ERROR", line, column} };
    }
    tokens.push_back({TokenType::EOF_TOKEN, "", line, column});
    return tokens;
}

char Lexer::advance()    { column++; return src[pos++]; }
char Lexer::peek() const { return isAtEnd() ? '\0' : src[pos]; }
char Lexer::peekNext() const {
    return (pos + 1 >= src.length()) ? '\0' : src[pos + 1];
}
bool Lexer::isAtEnd() const { return pos >= src.length(); }

void Lexer::addToken(TokenType type, std::string value) {
    int startColumn = column - (int)value.length();
    tokens.push_back({type, value, line, startColumn});
}

void Lexer::scanToken() {
    char c = advance();
    switch (c) {
        case ' ': case '\r': case '\t': break;
        case '\n': line++; column = 1; break;

        case ';': addToken(TokenType::SEMICOLON, ";"); break;
        case '{': addToken(TokenType::LBRACE,    "{"); break;
        case '}': addToken(TokenType::RBRACE,    "}"); break;
        case ',': addToken(TokenType::COMMA,     ","); break;
        case '.': addToken(TokenType::DOT,       "."); break;
        case '(': addToken(TokenType::LPAREN,    "("); break;
        case ')': addToken(TokenType::RPAREN,    ")"); break;
        case '[': addToken(TokenType::LBRACKET,  "["); break;
        case ']': addToken(TokenType::RBRACKET,  "]"); break;

        case '&':
            if      (peek() == '&') { advance(); addToken(TokenType::AND,        "&&"); }
            else if (peek() == '=') { advance(); addToken(TokenType::AND_ASSIGN, "&="); }
            else                                 addToken(TokenType::AMPERSAND,  "&");
            break;

        case '|':
            if      (peek() == '|') { advance(); addToken(TokenType::OR,       "||"); }
            else if (peek() == '=') { advance(); addToken(TokenType::OR_ASSIGN, "|="); }
            else {
                std::cerr << "Error: bare '|' at " << line << ":" << column
                          << ". Use 'bor' for bitwise OR or '||'/'or' for logical OR.\n";
                hadError = true;
            }
            break;

        case '~': addToken(TokenType::BNOT, "~"); break;

        case '^':
            if (peek() == '=') { advance(); addToken(TokenType::XOR_ASSIGN, "^="); }
            else                             addToken(TokenType::BXOR,       "^");
            break;

        case '+':
            if      (peek() == '=') { advance(); addToken(TokenType::PLUS_ASSIGN, "+="); }
            else if (peek() == '+') { advance(); addToken(TokenType::INC,          "++"); }
            else                                 addToken(TokenType::PLUS,          "+");
            break;

        case '-':
            if      (peek() == '=') { advance(); addToken(TokenType::MINUS_ASSIGN, "-="); }
            else if (peek() == '-') { advance(); addToken(TokenType::DEC,           "--"); }
            else                                 addToken(TokenType::MINUS,          "-");
            break;

        case '*':
            if (peek() == '=') { advance(); addToken(TokenType::STAR_ASSIGN, "*="); }
            else                             addToken(TokenType::STAR,         "*");
            break;

        case '%':
            if (peek() == '=') { advance(); addToken(TokenType::MODULO_ASSIGN, "%="); }
            else                             addToken(TokenType::MODULO,         "%");
            break;

        case '/':
            if (peek() == '/') {
                while (peek() != '\n' && !isAtEnd()) advance();
            } else if (peek() == '*') {
                advance();
                while (!isAtEnd()) {
                    if (peek() == '\n') { line++; column = 1; }
                    if (peek() == '*' && peekNext() == '/') { advance(); advance(); break; }
                    advance();
                }
            } else if (peek() == '=') {
                advance(); addToken(TokenType::SLASH_ASSIGN, "/=");
            } else {
                addToken(TokenType::SLASH, "/");
            }
            break;

        case '=':
            if (peek() == '=') { advance(); addToken(TokenType::EQ,     "=="); }
            else                             addToken(TokenType::ASSIGN,  "=");
            break;

        case '<':
            if (peek() == '=') { advance(); addToken(TokenType::LTE, "<="); }
            else if (peek() == '<') {
                advance();
                if (peek() == '=') { advance(); addToken(TokenType::SHL_ASSIGN, "<<="); }
                else                             addToken(TokenType::SHL,         "<<");
            } else {
                addToken(TokenType::LT, "<");
            }
            break;

        case '>':
            if (peek() == '=') { advance(); addToken(TokenType::GTE, ">="); }
            else if (peek() == '>') {
                advance();
                if (peek() == '=') { advance(); addToken(TokenType::SHR_ASSIGN, ">>="); }
                else                             addToken(TokenType::SHR,         ">>");
            } else {
                addToken(TokenType::GT, ">");
            }
            break;

        case '!':
            if (peek() == '=') { advance(); addToken(TokenType::NEQ, "!="); }
            else                             addToken(TokenType::NOT, "!");
            break;

        case '"': stringLiteral(); break;

        default:
            if      (std::isdigit(c))          number();
            else if (std::isalpha(c) || c == '_') identifierOrKeyword();
            else {
                std::cerr << "Error: Unexpected character '" << c
                          << "' at " << line << ":" << column << "\n";
                hadError = true;
            }
            break;
    }
}

void Lexer::number() {
    size_t startPos = pos - 1;

    if (src[startPos] == '0' && !isAtEnd() && (peek() == 'x' || peek() == 'X')) {
        advance();
        if (!std::isxdigit(peek())) {
            std::cerr << "Error: Invalid hex literal at line " << line << "\n";
            hadError = true;
            return;
        }
        while (std::isxdigit(peek())) advance();
        addToken(TokenType::NUMBER, src.substr(startPos, pos - startPos));
        return;
    }

    bool hasDot = false;
    while (std::isdigit(peek()) || peek() == '.') {
        if (peek() == '.') {
            if (hasDot) break;
            hasDot = true;
        }
        advance();
    }
    addToken(TokenType::NUMBER, src.substr(startPos, pos - startPos));
}

void Lexer::identifierOrKeyword() {
    size_t startPos = pos - 1;
    while (std::isalnum(peek()) || peek() == '_') advance();

    std::string text = src.substr(startPos, pos - startPos);
    auto it = keywords.find(text);
    TokenType type = (it != keywords.end()) ? it->second : TokenType::IDENTIFIER;

    if (type == TokenType::RAW) { rawBlock(); return; }
    addToken(type, text);
}

void Lexer::rawBlock() {
    while (!isAtEnd() && (peek() == ' ' || peek() == '\t' || peek() == '\r')) advance();
    if (peek() == '\n') { line++; column = 1; advance(); }
    while (!isAtEnd() && (peek() == ' ' || peek() == '\t' || peek() == '\r')) advance();

    if (peek() != '{') {
        std::cerr << "Error: Expected '{' after 'raw' at line " << line << "\n";
        hadError = true;
        return;
    }
    advance();

    size_t startPos = pos;
    int depth = 1;
    while (!isAtEnd() && depth > 0) {
        char c = advance();
        if      (c == '{') depth++;
        else if (c == '}') depth--;
        if (c == '\n') { line++; column = 1; }
    }

    std::string content = src.substr(startPos, pos - startPos - 1);
    addToken(TokenType::RAW_BLOCK, content);
}

void Lexer::stringLiteral() {
    size_t startPos = pos;
    while (peek() != '"' && !isAtEnd()) {
        if (peek() == '\\' && peekNext() == '"') advance();
        if (peek() == '\n') { line++; column = 1; }
        advance();
    }
    if (isAtEnd()) {
        if (!quiet) std::cerr << "Error: Unterminated string at line " << line << "\n";
        hadError = true;
        return;
    }
    std::string value = src.substr(startPos, pos - startPos);
    advance();
    addToken(TokenType::STRING_LITERAL, value);
}