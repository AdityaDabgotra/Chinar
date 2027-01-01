#ifndef CHINAR_LEXER_H
#define CHINAR_LEXER_H

#include <stdint.h>
#include <stddef.h>

enum { SOURCE_LIMIT = 65536 };

typedef enum {
    END, BAD, ID, INTEGER, REAL, TEXT,
    MAAN, JUGAAD, WAPAS, BOL, AGAR, WARNA, JABTAK, BAS, AGLA,
    HAAN, NA, AUR, YA, NAHI, GINTI, DASHAMLAV, PAKKA, LAFZ, KHAALI,
    LP, RP, LB, RB, COMMA, SEMI, PLUS, MINUS, STAR, SLASH, MOD,
    SET, EQ, NE, LT, LE, GT, GE, LS, RS, DABBA,
    ARRAY_INT, ARRAY_FLOAT, ARRAY_BOOL, ARRAY_TEXT, CHAKKAR, GHOOMO, SE, TAK
} Kind;

static inline int array_type(Kind k) { return k>=ARRAY_INT && k<=ARRAY_TEXT; }
static inline Kind element(Kind k) { return (Kind)(k-ARRAY_INT+GINTI); }
static inline Kind array_of(Kind k) { return (Kind)(k-GINTI+ARRAY_INT); }

typedef struct {
    Kind kind;
    uint32_t start, length, line, col;
} Token;

typedef struct {
    const char *src;
    uint32_t size, pos, line, col;
    const char *error;
} Lexer;

int valid_utf8(const char *src, size_t size);
Lexer lexer(const char *src, size_t size);
Token scan(Lexer *l);
#endif
