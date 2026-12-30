#ifndef CHINAR_VM_H
#define CHINAR_VM_H
#include "compiler.h"

enum { OUTPUT_LIMIT=65536, STEP_LIMIT=10000000, SLOTS=4096, CALLS=256 };
typedef struct {
    char text[OUTPUT_LIMIT+1];
    unsigned length, steps, peak;
    Error error;
} Result;

// Internal API for bytecode emitted by compile(), never external bytecode.
void execute(const Program *program, const char *src, unsigned budget, Result *r);
#endif
