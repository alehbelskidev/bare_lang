#include "lexer.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Keyword keywords[] = {{"pub", TOKEN_PUB},       {"priv", TOKEN_PRIV},
                             {"mut", TOKEN_MUT},       {"ref", TOKEN_REF},
                             {"in", TOKEN_IN},         {"end", TOKEN_END},
                             {"struct", TOKEN_STRUCT}, {"match", TOKEN_MATCH},
                             {"if", TOKEN_IF},         {"defer", TOKEN_DEFER},
                             {"import", TOKEN_IMPORT}, {"malloc", TOKEN_MALLOC},
                             {"free", TOKEN_FREE},     {NULL, 0}};

static const char* primitives[] = {
    "int", "float", "double", "bool", "void", "str", "char", "size_t", "uint",
    "u8",  "u16",   "u32",    "u64",  "i8",   "i16", "i32",  "i64",    NULL};

Token get_next_token(char** cursor)
{
    while (**cursor == ' ' || **cursor == '\t' || **cursor == '\n') {
        (*cursor)++;
    }

    Token token;
    token.start = *cursor;

    if (isdigit(**cursor) || (**cursor == '-' && isdigit(*(*cursor + 1)))) {
        while (isdigit(**cursor) || **cursor == '.' || **cursor == 'f') {
            (*cursor)++;
        }
        token.type = TOKEN_NUMBER;
        token.length = *cursor - token.start;
        return token;
    }
    if (**cursor == '"') {
        (*cursor)++;
        token.start = *cursor;
        while (**cursor != '"' && **cursor != '\0') {
            (*cursor)++;
        }
        token.type = TOKEN_STRING;
        token.length = *cursor - token.start;
        if (**cursor == '"') (*cursor)++;
        return token;
    }
    if (**cursor == '(') {
        token.type = TOKEN_LPAREN;
        token.length = 1;
        (*cursor)++;
        return token;
    }
    if (**cursor == ')') {
        token.type = TOKEN_RPAREN;
        token.length = 1;
        (*cursor)++;
        return token;
    }
    if (**cursor == ',') {
        token.type = TOKEN_COMMA;
        token.length = 1;
        (*cursor)++;
        return token;
    }
    if (**cursor == '.') {
        token.type = TOKEN_DOT;
        token.length = 1;
        (*cursor)++;
        return token;
    }
    if (**cursor == '[') {
        token.type = TOKEN_LBRACKET;
        token.length = 1;
        (*cursor)++;
        return token;
    }
    if (**cursor == ']') {
        token.type = TOKEN_RBRACKET;
        token.length = 1;
        (*cursor)++;
        return token;
    }
    if (**cursor == '/' && *(*cursor + 1) == '/') {
        token.type = TOKEN_EOF;
        return token;
    }

    if (**cursor == ':') {
        token.type = TOKEN_COLON;
        token.length = 1;
        (*cursor)++;
        return token;
    }

    if (isalpha(**cursor)) {
        while (isalnum(**cursor) || **cursor == '_') {
            (*cursor)++;
        }
        token.length = *cursor - token.start;

        for (int i = 0; keywords[i].word != NULL; i++) {
            if (strncmp(token.start, keywords[i].word, token.length) == 0 &&
                strlen(keywords[i].word) == token.length)
            {
                token.type = keywords[i].type;
                return token;
            }
        }

        for (int i = 0; primitives[i] != NULL; i++) {
            if (strncmp(token.start, primitives[i], token.length) == 0 &&
                strlen(primitives[i]) == token.length)
            {
                token.type = TOKEN_PRIM_TYPE;
                return token;
            }
        }

        token.type = isupper(token.start[0]) ? TOKEN_PASCAL : TOKEN_SNAKE;

        // TODO: Bad one, rework to proper recognition
        token.type = isupper(token.start[0]) ? TOKEN_PASCAL : TOKEN_SNAKE;
        return token;
    }

    token.type = TOKEN_EOF;
    return token;
}

TokenList lexify_file_content(FILE* f)
{
    int cap = 4096;
    Token* tokens = malloc(cap * sizeof(Token));
    int count = 0;

    char line[512];
    while (fgets(line, sizeof(line), f) != NULL) {
        char* cursor = line;
        while (1) {
            Token t = get_next_token(&cursor);
            if (t.type == TOKEN_EOF) break;

            printf("Token found: Type %d, Value: %.*s\n", t.type, t.length,
                   t.start);
            if (count >= cap) {
                cap *= 2;
                tokens = realloc(tokens, cap * sizeof(Token));
            }
            tokens[count++] = t;
        }
    }

    return (TokenList){tokens, count};
}
