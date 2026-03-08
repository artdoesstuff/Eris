#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <iostream>

enum class TokenType {
    // Integer ty[es
    TYPE_I8,        // i8   -> int8_t
    TYPE_U8,        // u8   -> uint8_t
    TYPE_I16,       // i16  -> int16_t
    TYPE_I,         // i    -> int32_t
    TYPE_I32,       // i32  -> int32_t
    TYPE_U,         // u    -> uint32_t
    TYPE_U32,       // u32  -> uint32_t
    TYPE_I64,       // i64  -> int64_t
    TYPE_U64,       // u64  -> uint64_t
    TYPE_L,         // l    -> long
    TYPE_LL,        // ll   -> long long

    // Float types
    TYPE_F,         // f    -> float
    TYPE_D,         // d    -> double
    TYPE_LD,        // ld   -> long double

    // Other types
    TYPE_S,         // s    -> std::string
    TYPE_STR,       // str  -> struct
    TYPE_B,         // b    -> bool
    TYPE_V,         // v    -> void

    // Boolean literals
    TRUE,
    FALSE,

    // Comparison operators
    EQ,             // eq  / ==
    NEQ,            // neq / !=
    LT,             // lt  / <
    GT,             // gt  / >
    LTE,            // lte / <=
    GTE,            // gte / >=

    // Logical operators
    AND,            // and / &&
    OR,             // or  / ||
    NOT,            // not / !

    // Bitwise operators
    BND,            // bnd  -> &
    BOR,            // bor  -> |
    BXOR,           // bxor -> ^
    BNOT,           // bnot -> ~  (unary)
    SHL,            // shl  -> <<
    SHR,            // shr  -> >>

    // Loop keywords
    LP,             // lp  -> while
    FLP,            // flp -> for

    // Arithmetic operators
    PLUS,           // +
    MINUS,          // -
    STAR,           // *
    SLASH,          // /
    MODULO,         // %
    ASSIGN,         // =

    // Delimiters
    SEMICOLON,      // ;
    LBRACE,         // {
    RBRACE,         // }
    COMMA,          // ,
    DOT,            // .
    LPAREN,         // (
    RPAREN,         // )
    AMPERSAND,      // &
    LBRACKET,       // [
    RBRACKET,       // ]

    // Declaration keywords
    FN,             // fn       -> function
    RET,            // ret      -> return
    CHK,            // chk      -> if
    EL,             // el       -> else
    ADD,            // add      -> file include
    NIL,            // nil      -> nullptr
    CONST,          // const    -> constexpr
    EN,             // en       -> enum class
    MATCH,          // match    -> switch
    CASE,           // case
    BRK,            // brk      -> break
    CNT,            // cnt      -> continue
    CAST,           // cast     -> explicit type cast
    RAW,            // raw      -> verbatim C++ block

    // Literals & Identifiers
    IDENTIFIER,
    NUMBER,
    STRING_LITERAL,
    RAW_BLOCK,      // content between raw { ... }

    // I/O
    IN,             // in  -> std::cin >>
    OUT,            // out -> std::cout <<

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
    void rawBlock();
    void addToken(TokenType type, std::string value);
};