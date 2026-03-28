#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <iostream>

enum class TokenType {
    TYPE_I8, TYPE_U8,
    TYPE_I16, TYPE_U16,
    TYPE_I,  TYPE_I32,
    TYPE_U,  TYPE_U32,
    TYPE_I64, TYPE_U64,
    TYPE_L, TYPE_LL,
    TYPE_F, TYPE_D, TYPE_LD,
    TYPE_S, TYPE_STR, TYPE_B, TYPE_V,

    TRUE, FALSE, NIL,

    EQ, NEQ, LT, GT, LTE, GTE,
    AND, OR, NOT,
    BND, BOR, BXOR, BNOT, SHL, SHR,

    LP, FLP,

    PLUS, MINUS, STAR, SLASH, MODULO, ASSIGN,

    PLUS_ASSIGN, MINUS_ASSIGN, STAR_ASSIGN, SLASH_ASSIGN, MODULO_ASSIGN,
    AND_ASSIGN, OR_ASSIGN, XOR_ASSIGN, SHL_ASSIGN, SHR_ASSIGN,

    INC, DEC,

    SEMICOLON, LBRACE, RBRACE, COMMA, DOT,
    LPAREN, RPAREN, AMPERSAND, LBRACKET, RBRACKET,

    FN, RET, CHK, EL, ADD,
    CONST, EN, MATCH, CASE, BRK, CNT, CAST, RAW,

    IDENTIFIER, NUMBER, STRING_LITERAL, RAW_BLOCK,

    IN, OUT,

    EOF_TOKEN, ERROR_TOKEN
};

struct Token {
    TokenType   type;
    std::string value;
    int         line;
    int         column;
};

class Lexer {
public:
    bool hadError = false;
    bool quiet = false;

    explicit Lexer(std::string source);
    std::vector<Token> tokenize();

private:
    std::string src;
    size_t      pos;
    int         line;
    int         column;
    std::vector<Token> tokens;

    std::unordered_map<std::string, TokenType> keywords;

    bool isAtEnd() const;
    char advance();
    char peek() const;
    char peekNext() const;

    void scanToken();
    void identifierOrKeyword();
    void number();
    void stringLiteral();
    void rawBlock();
    void addToken(TokenType type, std::string value);
};