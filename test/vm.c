#include "vm.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Result r;

static void check(const char *s, const char *expected) {
    Program p=compile(s,strlen(s));
    assert(!p.error.message);
    execute(&p,s,100000,&r);
    if (expected) assert(!r.error.message && !strcmp(r.text,expected));
    else assert(r.error.message && r.error.at.line);
    free_program(&p);
}
int main(void) {
    check("bol(2+3*4, -7/2, -7%2, 1.25*2.0, haan, na, \"A\\tB\")","14 -3 -1 2.5 haan na A\tB\n");
    check("bol(na aur 1/0==2, haan ya 1/0==2, nahi na, \"hi\"==\"hi\")","na haan haan haan\n");
    check("jugaad ginti fib(ginti n){agar(n<2){wapas n} wapas fib(n-1)+fib(n-2)} bol(fib(12))","144\n");
    check("maan ginti i=0\njabtak(i<1000){i=i+1; maan ginti t=i; agar(t%2==0){agla}"
          "agar(t==7){bas} bol(t)} bol(i)","1\n3\n5\n7\n");
    check("jugaad khaali hi(lafz msg){ bol(msg); wapas } hi(\"Chinar\")","Chinar\n");
    check("maan ginti x=3; agar(haan){maan ginti x=5; bol(x)} bol(x)","5\n3\n");
    check("maan ginti i=0; jabtak(i<2000){maan ginti n=i; i=n+1; agla} bol(i)","2000\n");
    assert(r.peak<=4);
    check("bol(2147483647+1)",NULL);
    check("maan ginti x=7; x=x+3; x=x-2; bol(x,x<8,x<=8,x>8,x>=8)","8 na haan na haan\n");
    check("maan ginti x=0; maan ginti y=1; y=x+4; bol(x,y)","0 4\n");
    check("maan ginti x=2147483647\nx=x+1",NULL);
    assert(r.error.at.line==2 && r.error.at.col==4);
    check("maan ginti x=-2147483648; x=x-1",NULL);
    check("maan ginti x=0; x=x-(-2147483648)",NULL);
    check("maan dashamlav x=1.0; x=x+1.0; bol(x<3.0,x)","haan 2\n");
    check("bol(-2147483648 / -1)",NULL);
    check("bol(-(-2147483648))",NULL);
    check("bol(1.0 / 0.0)",NULL);
    check("bol(1)\r\nbol(5%0)",NULL);
    assert(r.error.at.line==2 && r.error.at.col==6);
    check("jabtak(haan){}",NULL);
    assert(r.steps==100000);
    check("jugaad ginti f(){wapas f()} bol(f())",NULL);
    check("jabtak(haan){bol(\"12345678901234567890\")}",NULL);
    assert(r.length<=OUTPUT_LIMIT && r.length>65000);
    check("maan dabba ginti a=[]; daalo(a,4); a[0]=9; bol(a, nikaalo(a), lambai(a))","[9] 9 0\n");
    check("jugaad dabba lafz add(dabba lafz a){daalo(a,\"x\"); wapas a} "
          "maan dabba lafz b=add([]); maan dabba lafz c=b; add(c); bol(b[1],b)","x [x, x]\n");
    check("bol([1.5,2.0][0], [haan,na])","1.5 [haan, na]\n");
    check("maan dabba ginti a=[1];\na[-1]=0",NULL);
    assert(r.error.at.line==2 && r.error.at.col==2);
    check("bol([1][1])",NULL);
    check("maan dabba pakka a=[]; nikaalo(a)",NULL);
    check("maan dabba ginti a=[123]; maan ginti i=0; jabtak(i<5000){"
          "maan dabba ginti b=[i]; daalo(b,i); i=i+1} bol(a[0])","123\n");
    check("bol(lambai(\"च🌿Z\"),kaato(\"च🌿Z\",1,2),dhundo(\"च🌿Z\",\"Z\"))","3 🌿 2\n");
    check("bol(kaato(\"a\",1,1),saaf(\" \\t x \\n\"),chillao(\"aZ!च\"),fusfusao(\"Bz\"))"," x AZ!च bz\n");
    check("bol(dhundo(\"hi\",\"\"),dhundo(\"hi\",\"zz\"),badlo(\"aaaaa\",\"aa\",\"b\"))","0 -1 bba\n");
    check("bol(badlo(\"xxy\",\"x\",\"\"),badlo(\"aabaaa\",\"aaa\",\"1\"))","y aab1\n");
    check("bol(kaato(\"hi\",-1,1))",NULL);
    check("bol(kaato(\"hi\",1,3))",NULL);
    check("bol(badlo(\"hi\",\"\",\"x\"))",NULL);
    check("maan lafz s=\"x\"; jabtak(lambai(s)<65536){s=jodo(s,s)} badlo(s,\"x\",\"xx\")",NULL);
    check("maan dabba lafz a=[jodo(\"a\",\"b\")]; maan lafz s=saaf(\" ok \"); maan ginti i=0;"
          "jabtak(i<3000){maan lafz t=jodo(s,a[0]); i=i+1} bol(a,s)","[ab] ok\n");
    check("maan ginti i=42; chakkar(maan ginti i=3;i>0;i=i-1){"
          "maan ginti a=i; agar(i==2){agla} bol(a)} bol(i)","3\n1\n42\n");
    check("maan ginti n=3; ghoomo(ginti i=0 se n tak){n=0; agar(i==1){agla} bol(i)}"
          "ghoomo(ginti i=4 se 1 tak){bol(0)}","0\n2\n");
    check("ghoomo(ginti i=-1 se 1 tak){ghoomo(ginti j=2 se 5 tak){"
          "maan ginti a=i+j; agar(j==3){bas} bol(a)}}","1\n2\n");
    check("maan ginti i=0; chakkar(;;){i=i+1; agar(i==5){bas}} bol(i)","5\n");
    check("jugaad ginti f(){ghoomo(ginti i=0 se 5 tak){wapas i} wapas 9} bol(f())","0\n");
    check("chakkar(maan ginti i=0; i<3000; i=i+1){maan dabba ginti a=[i]; agla}", "");
    assert(r.peak<8);
    check("ghoomo(ginti i=2147483646 se 2147483647 tak){bol(i)}","2147483646\n");
    check("chakkar(;;){}",NULL);
    const char *input="maan dabba lafz a=[]; ghoomo(ginti i=0 se 2000 tak){"
                      "daalo(a,pucho(jodo(\"N\",\"?\")))} bol(lambai(a), a[0], a[1999])";
    Program p=compile(input,strlen(input));
    Machine *vm=start_vm(&p,input,100000,&r);
    const char *q=advance_vm(vm,NULL,0);
    for (int i=0;i<2000;i++) {
        assert(q && !strcmp(q,"N?"));
        q=advance_vm(vm,i ? "b" : "a",1);
    }
    assert(!q && !r.error.message && !strcmp(r.text,"2000 a b\n"));
    close_vm(vm);
    vm=start_vm(&p,input,50,&r);
    q=advance_vm(vm,NULL,0);
    while (q) q=advance_vm(vm,"x",1);
    assert(r.error.message && r.steps==50);
    close_vm(vm);
    free_program(&p);
    check("bol(pucho(\"?\"))",NULL);
    puts("vm passed");
}
