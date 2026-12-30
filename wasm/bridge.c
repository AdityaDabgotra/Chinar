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

static unsigned evaluate(unsigned size, int check_only) {
    Program p=compile(source,size);
    Error issue=p.error;
    if (check_only) {
        result.length=result.steps=result.peak=0;
    } else {
        execute(&p,source,STEP_LIMIT,&result);
        issue=result.error;
    }
    bytes=p.count*sizeof(Ins);
    error[0]=0;
    if (issue.message) {
        Token at=issue.at;
        snprintf(error,sizeof error,"%u:%u: %s",at.line,at.col,issue.message);
    }
    free_program(&p);
    return result.length;
}

unsigned run(unsigned size) { return evaluate(size,0); }
unsigned check(unsigned size) { return evaluate(size,1); }
