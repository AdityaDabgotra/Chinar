#include "parser.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

int main(void) {
    const char program[] =
        "jugaad ginti twice(ginti n) { wapas n * 2 }\n"
        "maan ginti x = 1 + 2 * 3 - 4; bol(twice(x), nahi na ya haan aur na)\n"
        "jabtak (x > 0) { x = x - 1\n agar (x == 1) {bas} warna {agla} }";
    Tree tree=parse(program,sizeof program-1);
    assert(!tree.error.message && tree.first->form==FUNCTION);
    Node *v=tree.first->next;
    assert(v->type==GINTI && v->a->token.kind==MINUS);
    assert(v->a->a->token.kind==PLUS && v->a->a->b->token.kind==STAR);
    Node *args=v->next->a;
    assert(args->form==CALL && args->next->token.kind==YA);
    assert(args->next->b->token.kind==AUR && v->next->next->form==LOOP);
    free_tree(&tree);
    const char *bad[] = {"maan x=1", "bol(1) bol(2)", "bol(", "}", "agar (haan){",
        "jugaad khaali x(ginti) {}", "maan khaali x=1", "bol(1,)", "x =", "bol(@)"};
    for (size_t i=0; i<sizeof bad/sizeof *bad; i++) {
        tree=parse(bad[i],strlen(bad[i]));
        assert(tree.error.message && tree.error.at.line==1);
        free_tree(&tree);
    }
    char deep[4096];
    memset(deep,'(',sizeof deep);
    tree=parse(deep,sizeof deep);
    assert(tree.error.message && tree.error.at.col<128);
    free_tree(&tree);
    puts("parser passed");
}
