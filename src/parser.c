#include "parser.h"
#include <stdlib.h>

enum { PAGE_SIZE = 128, MAX_DEPTH = 96 };
typedef struct Page {
    struct Page *prev;
    Node nodes[PAGE_SIZE];
} Page;
typedef struct {
    Tree tree;
    Lexer lex;
    Token last, now;
    unsigned count, depth;
    Node dummy;
} Parser;

static void fail(Parser *p, const char *message) {
    if (!p->tree.error.message) p->tree.error = (Error){p->now,message};
    p->now.kind = END;
}

static Node *make(Parser *p, Form form, Token t) {
    if (p->tree.error.message) return &p->dummy;
    if (p->count % PAGE_SIZE == 0) {
        Page *page = calloc(1, sizeof *page);
        if (!page) {
            fail(p,"Memory khatam! Program chhota karo.");
            return &p->dummy;
        }
        page->prev = p->tree.pages;
        p->tree.pages = page;
    }
    Node *n = &p->tree.pages->nodes[p->count++ % PAGE_SIZE];
    n->form = form;
    n->token = t;
    return n;
}

void free_tree(Tree *tree) {
    while (tree->pages) {
        Page *page = tree->pages;
        tree->pages = page->prev;
        free(page);
    }
    tree->first = NULL;
}

static Token advance(Parser *p) {
    p->last = p->now;
    p->now = scan(&p->lex);
    if (p->now.kind == BAD) fail(p,p->lex.error);
    return p->last;
}
static int match(Parser *p, Kind k) {
    if (p->now.kind != k) return 0;
    advance(p);
    return 1;
}
static Token need(Parser *p, Kind k, const char *msg) {
    if (p->now.kind == k) return advance(p);
    fail(p,msg);
    return p->now;
}

static Kind type(Parser *p, int allow_void) {
    int array=match(p,DABBA);
    if (array) allow_void=0;
    Kind k = p->now.kind;
    if (k >= GINTI && k <= (allow_void ? KHAALI : LAFZ)) advance(p);
    else fail(p,"Type bhool gaye? Naam se pehle ginti, dashamlav, pakka ya lafz likho.");
    return array ? array_of(k) : k;
}

static unsigned precedence(Kind k) {
    switch (k) {
        case YA: return 1;
        case AUR: return 2;
        case EQ: case NE: return 3;
        case LT: case LE: case GT: case GE: return 4;
        case PLUS: case MINUS: return 5;
        case STAR: case SLASH: case MOD: return 6;
        default: return 0;
    }
}

static Node *expr(Parser *p, unsigned min);
static Node *arguments(Parser *p, int params) {
    Node *first=NULL, **tail=&first;
    if (!match(p,RP)) {
        do {
            if (params) {
                Kind k=type(p,0);
                *tail=make(p,PARAM,need(p,ID,"Parameter ko naam do."));
                (*tail)->type=k;
            } else *tail=expr(p,1);
            if (p->tree.error.message) return NULL;
            tail=&(*tail)->next;
        } while (match(p,COMMA));
        need(p,RP,"Bracket khula reh gaya! ) lagao.");
    }
    return first;
}

static Node *expr(Parser *p, unsigned min) {
    if (p->depth >= MAX_DEPTH || p->now.kind==END) {
        fail(p,p->now.kind==END ? "Value chahiye! Expression poora karo." :
                                 "Itne brackets? Expression chhota karo.");
        return &p->dummy;
    }
    p->depth++;
    Token t=advance(p);
    Node *left;
    if (t.kind==LS) {
        left=make(p,ARRAY,t);
        Node **tail=&left->a;
        if (!match(p,RS)) {
            do {
                *tail=expr(p,1);
                tail=&(*tail)->next;
            } while (match(p,COMMA));
            need(p,RS,"Dabba band karo! ] lagao.");
        }
    } else if (t.kind==LP) {
        left=expr(p,1);
        need(p,RP,") lagao, bracket band karo.");
    } else if (t.kind==MINUS || t.kind==NAHI) {
        left=make(p,UNARY,t);
        left->a=expr(p,7);
    } else if (t.kind==ID && match(p,LP)) {
        left=make(p,CALL,t);
        left->a=arguments(p,0);
    } else if (t.kind==ID || t.kind==INTEGER || t.kind==REAL ||
               t.kind==TEXT || t.kind==HAAN || t.kind==NA) {
        left=make(p,VALUE,t);
    } else {
        if (!p->tree.error.message) p->now=t;
        fail(p,"Yahan value, naam ya (expression) likho.");
        left=&p->dummy;
    }
    while (p->last.line==p->now.line && p->now.kind==LS) {
        Node *index=make(p,INDEX,advance(p));
        index->a=left;
        index->b=expr(p,1);
        need(p,RS,"Index ke baad ] lagao.");
        left=index;
    }
    while (precedence(p->now.kind) >= min) {
        Token op=advance(p);
        Node *binary=make(p,BINARY,op);
        binary->a=left;
        binary->b=expr(p,precedence(op.kind)+1);
        left=binary;
    }
    p->depth--;
    return left;
}

static Node *statements(Parser *p, int top);
static Node *block(Parser *p) {
    need(p,LB,"Block ke liye { lagao.");
    if (p->depth >= MAX_DEPTH) {
        fail(p,"Block ke andar itne block? Jugaad alag karo.");
        return NULL;
    }
    p->depth++;
    Node *first=statements(p,0);
    p->depth--;
    need(p,RB,"Block adhura hai! } lagao.");
    return first;
}

static int boundary(Parser *p) {
    return p->now.kind==END || p->now.kind==RB || p->now.kind==SEMI ||
           p->last.line != p->now.line;
}
static Node *declaration(Parser *p) {
    Node *n;
    Kind k=type(p,0);
    n=make(p,DECL,need(p,ID,"Variable ka naam likho."));
    n->type=k;
    need(p,SET,"Naam ke baad = aur value likho.");
    n->a=expr(p,1);
    return n;
}

static Node *assignment(Parser *p) {
    Node *n;
    Token t=p->now;
    Node *e=expr(p,1);
    if (e->form==INDEX && match(p,SET)) {
        n=make(p,STORE_INDEX,e->token);
        n->a=e->a;
        n->b=e->b;
        n->c=expr(p,1);
    } else if (e->form==VALUE && e->token.kind==ID && match(p,SET)) {
        n=make(p,ASSIGN,e->token);
        n->a=expr(p,1);
    } else {
        n=make(p,DISCARD,t);
        n->a=e;
    }
    return n;
}

// A loop has a condition (a), body (b), initializer (c) and optional update.
static Node *for_loop(Parser *p, Token t) {
    Node *n=make(p,LOOP,t);
    need(p,LP,"Loop ke baad ( lagao.");
    if (t.kind==CHAKKAR) {
        if (p->now.kind!=SEMI) n->c=match(p,MAAN) ? declaration(p) : assignment(p);
        need(p,SEMI,"Chakkar mein shuru ke baad ; lagao.");
        if (p->now.kind!=SEMI) n->a=expr(p,1);
        need(p,SEMI,"Chakkar mein condition ke baad ; lagao.");
        if (p->now.kind!=RP) n->step=assignment(p);
    } else {
        need(p,GINTI,"Ghoomo ka counter ginti rakho.");
        Node *counter=make(p,DECL,need(p,ID,"Counter ko naam do."));
        counter->type=GINTI;
        need(p,SET,"Counter ke baad = lagao.");
        counter->a=expr(p,1);
        need(p,SE,"Range mein se lagao.");
        Node *limit=expr(p,1);
        Token end=need(p,TAK,"Range ke baad tak lagao.");
        // The reserved word tak gives the cached limit an inaccessible name.
        Node *bound=make(p,DECL,end);
        bound->type=GINTI;
        bound->a=limit;
        counter->next=bound;
        n->c=counter;
        end.kind=LT;
        n->a=make(p,BINARY,end);
        n->a->a=make(p,VALUE,counter->token);
        end.kind=ID;
        n->a->b=make(p,VALUE,end);
    }
    need(p,RP,"Loop ka ) lagao.");
    n->b=block(p);
    return n;
}

static Node *statement(Parser *p, int top) {
    Token t=p->now;
    Node *n;
    if (match(p,JUGAAD)) {
        if (!top) fail(p,"Jugaad ko block ke bahar rakho.");
        Kind k=type(p,1);
        n=make(p,FUNCTION,need(p,ID,"Jugaad ko naam do."));
        n->type=k;
        need(p,LP,"Naam ke baad ( lagao.");
        n->a=arguments(p,1);
        n->b=block(p);
        return n;
    }
    if (match(p,CHAKKAR) || match(p,GHOOMO)) return for_loop(p,t);
    if (match(p,AGAR) || match(p,JABTAK)) {
        n=make(p,t.kind==AGAR ? IF : LOOP,t);
        need(p,LP,"Condition se pehle ( lagao.");
        n->a=expr(p,1);
        need(p,RP,"Condition ke baad ) lagao.");
        n->b=block(p);
        if (n->form==IF && match(p,WARNA)) n->c=block(p);
        return n;
    }
    if (match(p,MAAN)) {
        n=declaration(p);
    } else if (match(p,BOL)) {
        n=make(p,PRINT,t);
        need(p,LP,"bol ke baad ( lagao.");
        n->a=arguments(p,0);
    } else if (match(p,WAPAS)) {
        n=make(p,RETURN,t);
        if (!boundary(p)) n->a=expr(p,1);
    } else if (match(p,BAS) || match(p,AGLA)) {
        n=make(p,t.kind==BAS ? BREAK : CONTINUE,t);
    } else {
        n=assignment(p);
    }
    if (!boundary(p)) fail(p,"Ruko zara! Nayi line ya ; lagao.");
    return n;
}

static Node *statements(Parser *p, int top) {
    Node *first=NULL, **tail=&first;
    while (p->now.kind != END && p->now.kind != RB) {
        if (match(p,SEMI)) continue;
        *tail=statement(p,top);
        if (p->tree.error.message) break;
        tail=&(*tail)->next;
    }
    return first;
}

Tree parse(const char *src, size_t size) {
    Parser p={.lex=lexer(src,size), .tree.src=src};
    advance(&p);
    p.tree.first=statements(&p,1);
    if (p.now.kind!=END) fail(&p,"Extra } hatao.");
    return p.tree;
}
