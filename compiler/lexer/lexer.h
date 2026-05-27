#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>

typedef enum {
    TOKEN_ID,
    TOKEN_PRIM_TYPE,
    TOKEN_NUMBER,
    TOKEN_STRING,
    TOKEN_COLON,
    TOKEN_COMMA,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LBRACKET,
    TOKEN_RBRACKET,
    TOKEN_DOT,
    TOKEN_NEWLINE,
    TOKEN_PUB,
    TOKEN_PRIV,
    TOKEN_MUT,
    TOKEN_IN,
    TOKEN_REF,
    TOKEN_END,
    TOKEN_PASCAL,
    TOKEN_SNAKE,
    TOKEN_STRUCT,
    TOKEN_MATCH,
    TOKEN_IF,
    TOKEN_DEFER,
    TOKEN_IMPORT,
    TOKEN_MALLOC,
    TOKEN_FREE,
    TOKEN_EOF,
} TokenType;

typedef struct {
    const char* word;
    TokenType type;
} Keyword;

typedef struct {
    TokenType type;
    char* start;
    int length;
} Token;

typedef struct {
    Token* tokens;
    int count;
} TokenList;

TokenList lexify_file_content(FILE* f);

#endif  // !LEXER_H
