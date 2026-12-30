#include "vm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Result result;
static volatile int iterations=500000;
static volatile int sink;

static int reference(int n) {
    int x=0;
    for (int i=0; i<n; i++) x=(x*13+i)%65521;
    return x;
}

int main(void) {
    const char source[]="maan ginti x=0; maan ginti i=0; jabtak(i<500000){"
        "x=(x*13+i)%65521; i=i+1} bol(x)";
    Program p=compile(source,sizeof source-1);
    execute(&p,source,STEP_LIMIT,&result);
    char expected[32];
    snprintf(expected,sizeof expected,"%d\n",reference(iterations));
    if (result.error.message || strcmp(expected,result.text)) return 1;
    const int vm_runs=10, native_runs=100;
    clock_t t=clock();
    for (int i=0;i<vm_runs;i++) execute(&p,source,STEP_LIMIT,&result);
    double vm=1000.0*(clock()-t)/CLOCKS_PER_SEC/vm_runs;
    t=clock();
    for (int i=0;i<native_runs;i++) sink=reference(iterations);
    double native=1000.0*(clock()-t)/CLOCKS_PER_SEC/native_runs;
    printf("500000 iterations, checksum %d\n",sink);
    printf("Chinar %.3f ms/run, compiled C %.3f ms/run\n",vm,native);
    printf("%u VM steps, %zu bytecode bytes, %u peak slots (%zu bytes live)\n",
        result.steps,p.count*sizeof(Ins),result.peak,result.peak*sizeof(Value));
    free_program(&p);
    return 0;
}
