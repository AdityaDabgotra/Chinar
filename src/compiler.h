#ifndef CHINAR_COMPILER_H
#define CHINAR_COMPILER_H
#include "parser.h"

enum { MAX_FUNCS=128, MAX_LOCALS=256, MAX_CODE=65535 };
typedef union { int32_t i; double f; const char *s; struct Object *obj; } Value;
typedef enum {
    CONST_VAL, GET, PUT, DROP, NEG, NOT, ADD, SUB, MUL, DIVIDE, REM,
    EQUAL, UNEQUAL, LESS, LESS_EQ, GREATER, GREATER_EQ, JUMP, JUMP_FALSE,
    AND_THEN, OR_ELSE, INVOKE, RET, SHOW, NEWLINE, HALT,
    INCREMENT, DECREMENT, LOCAL_LT, LOCAL_LE, LOCAL_GT, LOCAL_GE,
    NEW_ARRAY, LOAD_AT, SAVE_AT, LENGTH, PUSH_ITEM, POP_ITEM,
    JOIN_TEXT, SLICE_TEXT, FIND_TEXT, REPLACE_TEXT, UPPER_TEXT, LOWER_TEXT, TRIM_TEXT, ASK
} Op;
typedef struct {
    uint16_t arg, offset;
    uint8_t op;
    union { uint8_t type, slot; };
} Ins;
typedef struct { uint16_t entry, arity; } Function;
typedef struct {
    Ins *code;
    Value *constants;
    char *strings;
    unsigned count, values;
    Function functions[MAX_FUNCS];
    Error error;
} Program;

// Only execute successful compilations. Keep the source for runtime diagnostics.
Program compile(const char *src, size_t size);
void free_program(Program *program);
#endif
