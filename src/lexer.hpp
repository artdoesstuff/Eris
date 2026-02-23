#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <iostream>

enum class TokenType {
    TYPE_I8,        // i8 -> int8_t
    TYPE_U8,        // u8 -> uint8_t
    TYPE_I16,       // i16 -> int16_t
    TYPE_I,         // i -> int32_t
    TYPE_I32,       // i32 -> int32_t
    TYPE_U,         // u -> uint32_t
    TYPE_U32,       // u32 -> uint32_t
    TYPE_I64,       // i64 -> int64_t
    TYPE_LL,        // ll -> long long
    TYPE_F,         // f -> float
    TYPE_D,         // d -> double
    TYPE_LD,        // ld -> long double
    TYPE_S,         // s -> string
    TYPE_STR,       // str -> struct
    TYPE_B,         // b -> bool
    TYPE_V,         // v -> vector

    TRUE,           // true -> true
    FALSE,          // false -> false
    EQ,             // eq or == -> ==
    NEQ,            // neq or != -> !=
    LESS,           // <
    GREATER,        // >
    LESS_EQ,        // <=
    GREATER_EQ,     // >=

    AND,            // and or && -> &&
    OR,             // or or || -> ||

    LP,             // lp -> while
    FLP,            // flp -> while
    ASSIGN,         // =
    SEMICOLON,      // ;
    LBRACE,         // {
    RBRACE,         // }
    COMMA,          // ,

    PLUS,           // +
    MINUS,          // -
    STAR,           // *
    SLASH,          // /
    MODULO,         // %
    LPAREN,         // (
    RPAREN,         // )
    AMPERSAND,      // &

    FN,             // fn -> void
    CHK,            // chk -> if
    EL,             // el -> else

    // Literals & Identifiers
    IDENTIFIER,
    NUMBER,
    STRING_LITERAL,

    // I/O
    IN,             // in
    OUT,            // out

    // Control
    EOF_TOKEN,
    ERROR_TOKEN
};

struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;
};

class Lexer {
public:
    explicit Lexer(std::string source);
    std::vector<Token> tokenize();

private:
    std::string src;
    size_t pos;
    int line;
    int column;
    std::vector<Token> tokens;

    bool hadError = false;

    std::unordered_map<std::string, TokenType> keywords;

    bool isAtEnd() const;
    char advance();
    char peek() const;
    char peekNext() const;

    void scanToken();
    void identifierOrKeyword();
    void number();
    void stringLiteral();
    void addToken(TokenType type, std::string value);
};