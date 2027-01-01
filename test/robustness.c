#include "vm.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Result r;
static unsigned seed=20261230;
static unsigned next(void) {
    seed=1664525u*seed+1013904223u;
    return seed;
}

static void exercise(const char *s, size_t size) {
    Program p=compile(s,size);
    execute(&p,s,1000,&r);
    assert(r.steps<=1000 && r.length<=OUTPUT_LIMIT && r.peak<=SLOTS);
    assert(!r.error.message || (r.error.at.line && r.error.at.col));
    free_program(&p);
}

int main(void) {
    const char sample[]="jugaad ginti f(ginti n){agar(n<1){wapas 1} wapas n*f(n-1)}\n"
        "maan dabba ginti d=[1,2]; daalo(d,d[0]); bol(nikaalo(d)); "
        "ghoomo(ginti i=1 se 3 tak){chakkar(;haan;){bas}} "
        "maan ginti x=5; jabtak(x>0){bol(\"chai\",f(x)); x=x-1}";
    const char alphabet[]="{}[]()=+-/;!*%., \n\"\\0129_abcdefghijklmnopqrstuvwxyz";
    char buf[512];
    _Static_assert(sizeof sample<=sizeof buf,"mutation sample size");
    for (unsigned i=0; i<10000; i++) {
        size_t len=sizeof sample-1;
        memcpy(buf,sample,len);
        if (i%3==0) len=next()%(len+1);
        unsigned edits=1+next()%8;
        for (unsigned j=0;j<edits && len;j++) {
            unsigned at=next()%len;
            buf[at]=i%5 ? alphabet[next()%(sizeof alphabet-1)] : (char)(next()>>24);
        }
        exercise(buf,len);
    }
    static char big[SOURCE_LIMIT];
    memset(big,';',sizeof big);
    exercise(big,sizeof big);
    for (unsigned i=0;i<sizeof big;i++) big[i]=i%2 ? ';' : '1';
    exercise(big,sizeof big);
    memset(big,'a',sizeof big);
    big[0]=big[sizeof big-1]='"';
    exercise(big,sizeof big);
    puts("10000 deterministic mutations and source limit tests passed");
}
