#include "vm.h"
#include <stdio.h>
#include <string.h>

// Keep the suspended source separate from the next editor diagnostic or answer.
static char buffer[SOURCE_LIMIT], source[SOURCE_LIMIT];
static Result result;
static Program program;
static Machine *vm;
static const char *question;
static char error[512];
static unsigned bytes;
static int checking;

char *input(void) { return buffer; }
char *output(void) { return result.text; }
const char *prompt(void) { return question; }
char *diagnostic(void) { return error; }
unsigned steps(void) { return checking ? 0 : result.steps; }
unsigned peak(void) { return checking ? 0 : result.peak; }
unsigned bytecode(void) { return bytes; }

static void report(Error issue, unsigned count) {
    bytes=count*sizeof(Ins);
    error[0]=0;
    if (issue.message) {
        Token at=issue.at;
        snprintf(error,sizeof error,"%u:%u: %s",at.line,at.col,issue.message);
    }
}

unsigned check(unsigned size) {
    checking=1;
    Program p=compile(buffer,size);
    report(p.error,p.count);
    free_program(&p);
    return 0;
}

void cancel(void) {
    close_vm(vm);
    vm=NULL;
    question=NULL;
    free_program(&program);
}

static unsigned advance_run(const char *line, unsigned size) {
    checking=0;
    question=advance_vm(vm,line,size);
    report(result.error,program.count);
    if (!question) cancel();
    return result.length;
}

unsigned run(unsigned size) {
    cancel();
    if (size<=SOURCE_LIMIT) memcpy(source,buffer,size);
    program=compile(source,size);
    vm=start_vm(&program,source,STEP_LIMIT,&result);
    return advance_run(NULL,0);
}

unsigned answer(unsigned size) {
    if (!vm) return 0;
    return advance_run(buffer,size);
}
