#include "compiler.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const char *ok[]={
        "", "maan ginti n=-2147483648; bol(n)",
        "bol(f(4)); jugaad ginti f(ginti x){ agar(x==0){wapas 1} warna {wapas x*f(x-1)} }",
        "jabtak(haan){ maan ginti i=2; agar(i==3){agla} bas }",
        "maan pakka done=na aur haan ya nahi na\nbol(done, \"hi\\n\", 2.5 / 0.1)"
    };
    for (size_t i=0; i<sizeof ok/sizeof *ok; i++) {
        Program p=compile(ok[i],strlen(ok[i]));
        assert(!p.error.message && p.count);
        for (unsigned j=0; j<p.count; j++) {
            Ins ins=p.code[j];
            if (ins.op>=JUMP && ins.op<=OR_ELSE) assert(ins.arg<p.count);
            if (ins.op==CONST_VAL) assert(ins.arg<p.values);
        }
        free_program(&p);
    }
    const char *bad[]={
        "pucho(42)", "pucho()", "pucho(\"?\",1)", "maan dabba lafz a=pucho(\"?\")",
        "maan dabba ginti a=[1,na]", "maan dabba ginti a=[1]; a[0]=na", "daalo([2],na)",
        "kaato(\"a\",0,na)", "badlo(\"hi\",0,\"b\")", "saaf()", "jodo(1,2)", "chillao(\"a\",1)",
        "bol(\"\xc0\x80\")", "bol(\"\xed\xa0\x80\")", "bol(\"\xf4\x90\x80\x80\")", "bol([])", "bol([1][na])", "nikaalo()", "lambai(1)", "bol([[1]])",
        "bol([1]==[1])", "maan dabba ginti a=[]; daalo(a)", "maan ginti x=haan", "maan ginti a=2; a=\"oops\"", "agar(1){}", "bol(x)",
        "jugaad ginti f(){agar(haan){wapas 2}}", "jugaad khaali f(){} bol(f())",
        "jugaad ginti f(ginti x){wapas x} f(1.5)", "bas", "agla", "wapas 3",
        "chakkar(maan ginti i=0;i<5;i=i+1){} bol(i)", "ghoomo(ginti i=0 se 3 tak){} bol(i)",
        "chakkar(;1;){}", "chakkar(maan ginti i=0 i<2; i=i+1){}", "ghoomo(ginti i=0 se na tak){}",
        "ghoomo(ginti i=0 se 1){}", "chakkar(;;maan ginti x=1){}", "bol(1 + 1.0)", "bol(haan < na)", "bol(2147483648)", "maan lafz a=1",
        "jugaad khaali f(){} f(2)", "maan ginti a=1; maan ginti a=2", "bol(nope())"
    };
    for (size_t i=0; i<sizeof bad/sizeof *bad; i++) {
        Program p=compile(bad[i],strlen(bad[i]));
        assert(p.error.message);
        free_program(&p);
    }
    char chain[4001];
    for (int i=0;i<4001;i++) chain[i]=i%2 ? '+' : '1';
    Program p=compile(chain,sizeof chain);
    assert(p.error.message);
    free_program(&p);
    const char loop[]="maan ginti i=0; jabtak(i<5){i=i+1}";
    p=compile(loop,sizeof loop-1);
    assert(!p.error.message && p.count==6);
    assert(p.code[1].op==LOCAL_LT && p.code[3].op==INCREMENT);
    free_program(&p);
    puts("compiler passed");
}
