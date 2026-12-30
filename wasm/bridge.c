#include "vm.h"
#include <stdio.h>

static char source[SOURCE_LIMIT];
static Result result;
static char error[512];
static unsigned bytes;

char *input(void) { return source; }
char *output(void) { return result.text; }
char *diagnostic(void) { return error; }
unsigned steps(void) { return result.steps; }
unsigned peak(void) { return result.peak; }
unsigned bytecode(void) { return bytes; }

unsigned run(unsigned size) {
    Program p=compile(source,size);
    execute(&p,source,STEP_LIMIT,&result);
    bytes=p.count*sizeof(Ins);
    error[0]=0;
    if (result.error.message) {
        Token at=result.error.at;
        snprintf(error,sizeof error,"%u:%u: %s",at.line,at.col,result.error.message);
    }
    free_program(&p);
    return result.length;
}
