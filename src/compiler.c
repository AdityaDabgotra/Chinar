#include "compiler.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct Loop {
    struct Loop *outer;
    unsigned start, locals, exits;
} Loop;

typedef struct {
    Program *out;
    const char *src;
    size_t size, used;
    Node *locals[MAX_LOCALS], *functions[MAX_FUNCS];
    unsigned count, base, funcs, depth;
    Kind result;
    Loop *loop;
} Compiler;

static void error(Compiler *c, Node *n, const char *msg) {
    if (!c->out->error.message) c->out->error=(Error){n->token,msg};
}

static int same(Compiler *c, Node *a, Node *b) {
    return a->token.length==b->token.length &&
        !memcmp(c->src+a->token.start,c->src+b->token.start,a->token.length);
}

// Buffers double at powers of two. Grow before writing, retaining the old
// allocation on failure so the caller can always free the program.
static void *grow(void *old, unsigned count, size_t width) {
    if (count && (count & (count-1))) return old;
    return realloc(old,(count ? 2u*count : 1u)*width);
}

static unsigned emit(Compiler *c, Node *n, Op op, Kind type, unsigned arg) {
    Program *p=c->out;
    if (p->error.message) return 0;
    if (p->count>=MAX_CODE) {
        error(c,n,"Code bahut lamba hai! Program chhota karo.");
        return 0;
    }
    Ins *code=grow(p->code,p->count,sizeof *code);
    if (!code) { error(c,n,"Memory kam hai! Code chhota karo."); return 0; }
    p->code=code;
    code[p->count]=(Ins){(uint16_t)arg,(uint16_t)n->token.start,(uint8_t)op,.type=(uint8_t)type};
    return p->count++;
}
static void patch(Compiler *c, unsigned at) {
    if (!c->out->error.message) c->out->code[at].arg=(uint16_t)c->out->count;
}

static void constant(Compiler *c, Node *n, Kind type, Value value) {
    Program *p=c->out;
    Value *values=grow(p->constants,p->values,sizeof *values);
    if (!values) { error(c,n,"Memory kam hai! Values kam karo."); return; }
    p->constants=values;
    values[p->values]=value;
    emit(c,n,CONST_VAL,type,p->values++);
}

static Kind literal(Compiler *c, Node *n) {
    const char *s=c->src+n->token.start;
    unsigned len=n->token.length;
    if (n->token.kind==TEXT) {
        if (!c->out->strings) c->out->strings=malloc(c->size+1);
        if (!c->out->strings) { error(c,n,"Lafz chhota karo, memory kam hai."); return END; }
        // The byte before a literal is zero. Heap strings use it as a GC mark.
        // Each pair of source quotes pays for this byte and the terminator.
        c->out->strings[c->used++]=0;
        char *str=c->out->strings+c->used;
        for (unsigned i=1; i<len-1; i++) {
            char ch=s[i];
            if (ch=='\\') {
                ch=s[++i];
                ch=ch=='n' ? '\n' : ch=='r' ? '\r' : ch=='t' ? '\t' : ch;
            }
            c->out->strings[c->used++]=ch;
        }
        c->out->strings[c->used++]='\0';
        constant(c,n,LAFZ,(Value){.s=str});
        return LAFZ;
    }
    if (n->token.kind==INTEGER || n->token.kind==REAL) {
        if (len>=128) { error(c,n,"Number bahut lamba hai! 127 characters tak rakho."); return END; }
        char buf[128];
        memcpy(buf,s,len);
        buf[len]=0;
        double v=strtod(buf,NULL);
        if (n->token.kind==INTEGER) {
            if (v>INT32_MAX) { error(c,n,"Ginti badi hai! 2147483647 tak rakho."); return END; }
            constant(c,n,GINTI,(Value){.i=(int32_t)v});
            return GINTI;
        }
        constant(c,n,DASHAMLAV,(Value){.f=v});
        return DASHAMLAV;
    }
    constant(c,n,PAKKA,(Value){.i=n->token.kind==HAAN});
    return PAKKA;
}

static int find(Compiler *c, Node *n) {
    for (int i=(int)c->count-1; i>=0; i--)
        if (same(c,c->locals[i],n)) return i;
    error(c,n,"Kaun hai yeh? Pehle maan se variable banao.");
    return -1;
}
static void declare(Compiler *c, Node *n) {
    if (c->count==MAX_LOCALS) { error(c,n,"Bahut variables! Scope chhota karo."); return; }
    for (unsigned i=c->base; i<c->count; i++)
        if (same(c,c->locals[i],n)) { error(c,n,"Naam le liya! Doosra naam rakho."); return; }
    c->locals[c->count++]=n;
}

static Kind expression(Compiler *c, Node *n);
// Only direct values inherit a target type (not arbitrary subexpressions).
static Kind typed(Compiler *c, Node *n, Kind expected) {
    n->type=expected;
    return expression(c,n);
}

static int named(Compiler *c, Node *n, const char *name) {
    return n->token.length==strlen(name) && !memcmp(c->src+n->token.start,name,n->token.length);
}

static Kind builtin(Compiler *c, Node *n) {
    if (named(c,n,"pucho")) {
        Kind k=n->type ? n->type : LAFZ;
        if (k<GINTI || k>LAFZ) error(c,n,"Pucho ko ek scalar type do, dabba nahi.");
        if (!n->a || n->a->next || expression(c,n->a)!=LAFZ)
            error(c,n,"Ek sawaal lafz mein do! pucho(\"Naam?\")");
        emit(c,n,ASK,k,0);
        return k;
    }
    static const struct { const char *name; Op op; unsigned arity; } text[]={
        {"jodo",JOIN_TEXT,2}, {"kaato",SLICE_TEXT,3}, {"dhundo",FIND_TEXT,2},
        {"badlo",REPLACE_TEXT,3}, {"chillao",UPPER_TEXT,1}, {"fusfusao",LOWER_TEXT,1},
        {"saaf",TRIM_TEXT,1}
    };
    for (size_t i=0;i<sizeof text/sizeof *text;i++) {
        if (!named(c,n,text[i].name)) continue;
        Op op=text[i].op;
        Node *arg=n->a;
        for (unsigned j=0;j<text[i].arity;j++) {
            if (!arg) { error(c,n,"Arguments kam hain! Function ka format dekho."); return END; }
            Kind k=op==SLICE_TEXT && j ? GINTI : LAFZ;
            if (typed(c,arg,k)!=k) error(c,arg,k==GINTI ? "Index mein ginti lagao." : "Yahan lafz lagao.");
            arg=arg->next;
        }
        if (arg) error(c,arg,"Extra argument hatao.");
        emit(c,n,op,LAFZ,text[i].arity);
        return op==FIND_TEXT ? GINTI : LAFZ;
    }
    Op op;
    if (named(c,n,"lambai")) op=LENGTH;
    else if (named(c,n,"daalo")) op=PUSH_ITEM;
    else if (named(c,n,"nikaalo")) op=POP_ITEM;
    else { error(c,n,"Jugaad mila nahi! Naam check karo."); return END; }
    Node *first=n->a, *other=first ? first->next : NULL;
    if (!first || (op==PUSH_ITEM ? (!other || other->next) : other!=NULL)) {
        error(c,n,"Arguments gin lo! daalo ko do, lambai aur nikaalo ko ek do.");
        return END;
    }
    Kind array=expression(c,first);
    if (op==LENGTH && array==LAFZ) {
        emit(c,n,LENGTH,LAFZ,1);
        return GINTI;
    }
    if (!array_type(array)) { error(c,n,"Dabba kahan hai? Pehla argument dabba rakho."); return END; }
    if (other && typed(c,other,element(array))!=element(array))
        error(c,other,"Dabba ka type dekho! Usi type ki value daalo.");
    emit(c,n,op,array,0);
    return op==LENGTH ? GINTI : op==POP_ITEM ? element(array) : KHAALI;
}

static Kind index_type(Compiler *c, Node *n) {
    Kind array=expression(c,n->a);
    if (!array_type(array)) { error(c,n,"Index ke liye dabba chahiye."); return END; }
    if (expression(c,n->b)!=GINTI) error(c,n,"Index mein ginti lagao.");
    return element(array);
}

static Kind call(Compiler *c, Node *n) {
    unsigned id=0;
    while (id<c->funcs && !same(c,c->functions[id],n)) id++;
    if (id==c->funcs) return builtin(c,n);
    Node *fn=c->functions[id], *arg=n->a, *param=fn->a;
    while (arg && param) {
        if (typed(c,arg,param->type)!=param->type) error(c,arg,"Argument ka type parameter se milao.");
        arg=arg->next;
        param=param->next;
    }
    if (arg || param) error(c,n,"Arguments gin lo! Jugaad jitne maange utne do.");
    emit(c,n,INVOKE,fn->type,id);
    return fn->type;
}
// Replace a whole straight-line operand pair. Never fuse across a jump target
// or a call. A fixed integer type frees one byte for the local slot index.
static int local_constant(Program *p, unsigned start, unsigned length) {
    return !p->error.message && p->count==start+length &&
           p->code[start].op==GET && p->code[start].type==GINTI &&
           p->code[start+1].op==CONST_VAL && p->code[start+1].type==GINTI;
}
static void fuse(Program *p, unsigned start, Op op, unsigned offset) {
    Ins *first=&p->code[start];
    *first=(Ins){.slot=(uint8_t)first->arg, .op=op, .offset=(uint16_t)offset,
                 .arg=p->code[start+1].arg};
    p->count=start+1;
}

static Kind binary(Compiler *c, Node *n) {
    Kind op=n->token.kind;
    unsigned start=c->out->count;
    Kind a=expression(c,n->a);
    if (op==AUR || op==YA) {
        unsigned skip=emit(c,n,op==AUR ? AND_THEN : OR_ELSE,PAKKA,0);
        if (a!=PAKKA || expression(c,n->b)!=PAKKA) error(c,n,"Logic mein pakka value lagao.");
        patch(c,skip);
        return PAKKA;
    }
    Kind b=expression(c,n->b);
    if (array_type(a)) error(c,n,"Dabba nahi, uski values compare karo.");
    if (a!=b || a==KHAALI) error(c,n,"Types ki ladai! Dono taraf ek hi value type rakho.");
    if (op!=EQ && op!=NE && a!=GINTI && a!=DASHAMLAV)
        error(c,n,"Yahan ginti ya dashamlav lagao.");
    if (op==MOD && a!=GINTI) error(c,n,"% ke liye ginti lagao.");
    static const Op ops[]={
        [PLUS]=ADD,[MINUS]=SUB,[STAR]=MUL,[SLASH]=DIVIDE,[MOD]=REM,
        [EQ]=EQUAL,[NE]=UNEQUAL,[LT]=LESS,[LE]=LESS_EQ,[GT]=GREATER,[GE]=GREATER_EQ
    };
    if (op>=LT && op<=GE && local_constant(c->out,start,2)) {
        static const Op local_ops[]={[LT]=LOCAL_LT,[LE]=LOCAL_LE,[GT]=LOCAL_GT,[GE]=LOCAL_GE};
        fuse(c->out,start,local_ops[op],n->token.start);
    } else emit(c,n,ops[op],a,0);
    return op>=EQ ? PAKKA : a;
}

static Kind expression(Compiler *c, Node *n) {
    if (c->out->error.message) return END;
    if (c->depth>=128) { error(c,n,"Expression lamba hai! Variables mein baanto."); return END; }
    c->depth++;
    Kind result=END;
    if (n->form==ARRAY) {
        unsigned count=0;
        Kind item=array_type(n->type) ? element(n->type) : END;
        for (Node *v=n->a; v && !c->out->error.message; v=v->next) {
            Kind k=expression(c,v);
            if (!item) item=k;
            if (item!=k || k<GINTI || k>LAFZ)
                error(c,v,"Ek dabba, ek type! Sirf ek hi type ki values rakho.");
            count++;
        }
        if (!item) error(c,n,"Khaali dabba? maan dabba ginti naam = [] likho.");
        result=array_of(item);
        emit(c,n,NEW_ARRAY,result,count);
    } else if (n->form==INDEX) {
        result=index_type(c,n);
        emit(c,n,LOAD_AT,result,0);
    } else if (n->form==CALL) result=call(c,n);
    else if (n->form==BINARY) result=binary(c,n);
    else if (n->form==UNARY) {
        if (n->token.kind==MINUS && n->a->token.kind==INTEGER &&
            n->a->token.length==10 && !memcmp(c->src+n->a->token.start,"2147483648",10)) {
            constant(c,n,GINTI,(Value){.i=INT32_MIN});
            result=GINTI;
        } else {
            result=expression(c,n->a);
            int negate=n->token.kind==MINUS;
            if (negate ? (result!=GINTI && result!=DASHAMLAV) : result!=PAKKA)
                error(c,n,"Minus ko number aur nahi ko pakka do.");
            emit(c,n,negate ? NEG : NOT,result,0);
        }
    } else if (n->token.kind==ID) {
        int slot=find(c,n);
        if (slot>=0) {
            result=c->locals[slot]->type;
            emit(c,n,GET,result,(unsigned)slot);
        }
    } else result=literal(c,n);
    c->depth--;
    return result;
}

static void drop(Compiler *c, Node *n, unsigned keep) {
    if (c->count>keep) emit(c,n,DROP,END,c->count-keep);
}

static int sequence(Compiler *c, Node *first);
static int scope(Compiler *c, Node *n) {
    unsigned old=c->base;
    c->base=c->count;
    int returns=sequence(c,n);
    if (n) drop(c,n,c->base);
    c->count=c->base;
    c->base=old;
    return returns;
}

static void loop(Compiler *c, Node *n) {
    unsigned old_base=c->base, old_count=c->count;
    c->base=c->count;
    sequence(c,n->c);
    if (c->out->error.message) goto done;
    // Enter at the test once. Later iterations, including agla, go via the update.
    int range=n->token.kind==GHOOMO;
    unsigned first=0;
    if (range || n->step) first=emit(c,n,JUMP,END,0);
    Loop active={c->loop,c->out->count,c->count,MAX_CODE};
    c->loop=&active;
    if (range) {
        unsigned start=c->out->count;
        emit(c,n,GET,GINTI,old_count);
        constant(c,n,GINTI,(Value){.i=1});
        if (!c->out->error.message) fuse(c->out,start,INCREMENT,n->token.start);
    } else if (n->step) sequence(c,n->step);
    if (range || n->step) patch(c,first);
    unsigned end=0;
    if (n->a) {
        if (expression(c,n->a)!=PAKKA) error(c,n,"Loop ko pakka condition do.");
        end=emit(c,n,JUMP_FALSE,END,0);
    }
    scope(c,n->b);
    emit(c,n,JUMP,END,active.start);
    if (n->a) patch(c,end);
    // Unpatched breaks form a linked list in the jump operands.
    while (active.exits!=MAX_CODE && !c->out->error.message) {
        unsigned prev=c->out->code[active.exits].arg;
        patch(c,active.exits);
        active.exits=prev;
    }
    c->loop=active.outer;
done:
    drop(c,n,old_count);
    c->count=old_count;
    c->base=old_base;
}

static int sequence(Compiler *c, Node *first) {
    int returns=0;
    for (Node *n=first; n && !c->out->error.message; n=n->next) {
        switch (n->form) {
            case DECL:
                if (typed(c,n->a,n->type)!=n->type) error(c,n,"Type galat hai! Maan ka type value se milao.");
                declare(c,n);
                break;
            case STORE_INDEX: {
                Kind item=index_type(c,n);
                if (typed(c,n->c,item)!=item) error(c,n,"Dabba ka type aur value milao.");
                emit(c,n,SAVE_AT,item,0);
                break;
            }
            case ASSIGN: {
                int slot=find(c,n);
                Program *p=c->out;
                unsigned start=p->count;
                if (slot>=0 && typed(c,n->a,c->locals[slot]->type)!=c->locals[slot]->type)
                    error(c,n,"Type badal gaya! Purane type ki value do.");
                if (slot<0) break;
                if (local_constant(p,start,3) && p->code[start].arg==slot) {
                    Ins op=p->code[start+2];
                    if (op.op==ADD || op.op==SUB) {
                        fuse(p,start,op.op==ADD ? INCREMENT : DECREMENT,op.offset);
                        break;
                    }
                }
                emit(c,n,PUT,c->locals[slot]->type,(unsigned)slot);
                break;
            }
            case PRINT:
                for (Node *arg=n->a; arg && !c->out->error.message; arg=arg->next) {
                    Kind k=expression(c,arg);
                    if (k==KHAALI) error(c,arg,"Khaali kya bolun? Value do.");
                    emit(c,arg,SHOW,k,arg!=n->a);
                }
                emit(c,n,NEWLINE,END,0);
                break;
            case DISCARD:
                if (expression(c,n->a)!=KHAALI) emit(c,n,DROP,END,1);
                break;
            case RETURN:
                if (!c->result) error(c,n,"Wapas sirf jugaad mein lagao.");
                if (n->a ? (c->result==KHAALI || typed(c,n->a,c->result)!=c->result) : c->result!=KHAALI)
                    error(c,n,"Wapas ki value jugaad ke type se milao.");
                emit(c,n,RET,c->result,0);
                returns=1;
                break;
            case IF: {
                if (expression(c,n->a)!=PAKKA) error(c,n,"Agar ko pakka condition do.");
                unsigned other=emit(c,n,JUMP_FALSE,END,0);
                int yes=scope(c,n->b);
                unsigned end=yes ? 0 : emit(c,n,JUMP,END,0);
                patch(c,other);
                int no=scope(c,n->c);
                if (!yes) patch(c,end);
                returns |= yes && no;
                break;
            }
            case LOOP: loop(c,n); break;
            case BREAK: case CONTINUE:
                if (!c->loop) { error(c,n,"Pehle loop lagao! Yeh loop ke andar chalega."); break; }
                drop(c,n,c->loop->locals);
                if (n->form==CONTINUE) emit(c,n,JUMP,END,c->loop->start);
                else c->loop->exits=emit(c,n,JUMP,END,c->loop->exits);
                break;
            default: break; // Function bodies follow the top-level HALT.
        }
    }
    return returns;
}

Program compile(const char *src, size_t size) {
    Tree tree=parse(src,size);
    Program p={.error=tree.error};
    Compiler c={.out=&p,.src=src,.size=size};
    for (Node *n=tree.first; n && !p.error.message; n=n->next) {
        if (n->form!=FUNCTION) continue;
        if (c.funcs==MAX_FUNCS) { error(&c,n,"128 se zyada jugaad! Kuch kam karo."); break; }
        for (unsigned i=0; i<c.funcs; i++)
            if (same(&c,n,c.functions[i])) error(&c,n,"Jugaad ka naam badlo, pehle se hai.");
        c.functions[c.funcs++]=n;
    }
    sequence(&c,tree.first);
    Node end={0};
    emit(&c,&end,HALT,END,0);
    for (unsigned i=0; i<c.funcs && !p.error.message; i++) {
        Node *fn=c.functions[i];
        c.result=fn->type;
        c.count=0;
        for (Node *arg=fn->a; arg; arg=arg->next) declare(&c,arg);
        p.functions[i]=(Function){(uint16_t)p.count,(uint16_t)c.count};
        int returns=sequence(&c,fn->b);
        if (fn->type==KHAALI) emit(&c,fn,RET,KHAALI,0);
        else if (!returns) error(&c,fn,"Jugaad adhura hai! Har raaste pe wapas lagao.");
    }
    // Even unreachable control flow after a return has an in-range target.
    if (c.funcs) emit(&c,&end,HALT,END,0);
    free_tree(&tree);
    return p;
}

void free_program(Program *p) {
    free(p->code);
    free(p->constants);
    free(p->strings);
    *p=(Program){0};
}
