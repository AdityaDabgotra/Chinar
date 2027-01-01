#ifndef CHINAR_VM_H
#define CHINAR_VM_H
#include "compiler.h"

enum { INPUT_LIMIT=4096, OUTPUT_LIMIT=65536, STEP_LIMIT=10000000, SLOTS=4096, CALLS=256 };
typedef struct {
    char text[OUTPUT_LIMIT+1];
    unsigned length, steps, peak;
    Error error;
} Result;

// A paused VM owns its stack and heap. Keep program, source and result alive.
// advance_vm returns a prompt or NULL on completion. Supply NULL at EOF.
typedef struct Machine Machine;
Machine *start_vm(const Program *p, const char *src, unsigned budget, Result *r);
const char *advance_vm(Machine *vm, const char *line, size_t size);
void close_vm(Machine *vm);

// Internal API for bytecode emitted by compile(), never external bytecode.
void execute(const Program *program, const char *src, unsigned budget, Result *r);
#endif
