#include "lexer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const char src[] = "// chai\r\n  maan ginti maan2=21; bol(\"a\\\"b\", 1.5!=2) // end";
    Lexer l = lexer(src, sizeof src - 1);
    Kind expected[] = {MAAN,GINTI,ID,SET,INTEGER,SEMI,BOL,LP,TEXT,COMMA,REAL,NE,INTEGER,RP,END};
    for (size_t i=0; i < sizeof expected/sizeof *expected; i++) {
        Token t=scan(&l);
        assert(t.kind == expected[i] && t.line == 2);
        if (i==0) assert(t.col==3 && t.length==4);
    }
    const char *bad[] = {"\"oops", "\"\\q\"", "!", "@", "\"line\nnext\""};
    for (size_t i=0; i < sizeof bad/sizeof *bad; i++) {
        l=lexer(bad[i], strlen(bad[i]));
        assert(scan(&l).kind==BAD && l.error);
    }
    l=lexer(NULL,SOURCE_LIMIT+1);
    assert(scan(&l).kind==BAD);
    for (int i=0; i<256; i++) {
        char byte=(char)i;
        l=lexer(&byte,1);
        Token t=scan(&l);
        assert(l.pos==1 && t.start+t.length<=1);
        if (i==0) assert(t.kind==BAD);
    }
    puts("lexer passed");
}
