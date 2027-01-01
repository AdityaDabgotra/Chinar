#include "vm.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned pc, base; } Frame;

// Objects never move. Only the backing storage grows, so aliases stay valid.
// Stack tags keep numeric values compact and identify roots at allocation time.
typedef struct Object {
    struct Object *next;
    unsigned length, capacity;
    Kind type;
    int marked;
    Value *items;
} Object;
enum { HEAP_LIMIT=4*1024*1024, INITIAL_GC=65536 };
typedef struct {
    Object *head;
    size_t used, threshold;
    Value *stack;
    uint8_t tags[SLOTS];
} Heap;

static void collect(Heap *h, unsigned sp) {
    for (unsigned i=0;i<sp;i++) {
        if (array_type(h->tags[i])) h->stack[i].obj->marked=1;
    }
    Object **link=&h->head;
    while (*link) {
        Object *o=*link;
        if (o->marked) {
            o->marked=0;
            link=&o->next;
        } else {
            *link=o->next;
            h->used-=sizeof *o+o->capacity*sizeof(Value);
            free(o->items);
            free(o);
        }
    }
    h->threshold=INITIAL_GC+2*h->used;
}

static int room(Heap *h, unsigned sp, size_t extra) {
    if (h->used+extra>h->threshold || h->used+extra>HEAP_LIMIT) collect(h,sp);
    return extra<=HEAP_LIMIT-h->used;
}

static Object *array_new(Heap *h, unsigned sp, Kind type, unsigned count) {
    size_t bytes=count*sizeof(Value);
    if (!room(h,sp,sizeof(Object)+bytes)) return NULL;
    Object *o=calloc(1,sizeof *o);
    if (!o) return NULL;
    if (count) {
        o->items=malloc(bytes);
        if (!o->items) { free(o); return NULL; }
        memcpy(o->items,h->stack+sp-count,bytes);
    }
    o->type=type;
    o->capacity=o->length=count;
    o->next=h->head;
    h->head=o;
    h->used+=sizeof *o+bytes;
    return o;
}

static int push_item(Heap *h, unsigned sp, Object *o, Value v) {
    if (o->length==o->capacity) {
        unsigned capacity=o->capacity ? o->capacity*2 : 4;
        size_t extra=(capacity-o->capacity)*sizeof(Value);
        if (!room(h,sp,extra)) return 0;
        Value *items=realloc(o->items,capacity*sizeof(Value));
        if (!items) return 0;
        o->items=items;
        o->capacity=capacity;
        h->used+=extra;
    }
    o->items[o->length++]=v;
    return 1;
}

static int append(Result *r, const char *s) {
    size_t n=strlen(s);
    if (n>OUTPUT_LIMIT-r->length) return 0;
    memcpy(r->text+r->length,s,n+1);
    r->length+=(unsigned)n;
    return 1;
}

static int show(Result *r, Kind k, Value v) {
    char buf[64];
    if (array_type(k)) {
        if (!append(r,"[")) return 0;
        for (unsigned i=0;i<v.obj->length;i++) {
            if ((i && !append(r,", ")) || !show(r,element(k),v.obj->items[i])) return 0;
        }
        return append(r,"]");
    }
    if (k==LAFZ) return append(r,v.s);
    if (k==PAKKA) return append(r,v.i ? "haan" : "na");
    if (k==GINTI) snprintf(buf,sizeof buf,"%ld",(long)v.i);
    else snprintf(buf,sizeof buf,"%.15g",v.f);
    return append(r,buf);
}

static Token position(const char *src, unsigned offset) {
    Token t={.start=offset,.line=1,.col=1};
    for (unsigned i=0;i<offset;i++) {
        if (src[i]=='\n' || src[i]=='\r') {
            if (src[i]=='\r' && i+1<offset && src[i+1]=='\n') i++;
            t.line++;
            t.col=1;
        } else t.col++;
    }
    return t;
}

static int compare(Op op, Kind kind, Value a, Value b) {
    int cmp;
    if (kind==LAFZ) cmp=strcmp(a.s,b.s);
    else if (kind==DASHAMLAV) cmp=(a.f>b.f)-(a.f<b.f);
    else cmp=(a.i>b.i)-(a.i<b.i);
    switch (op) {
        case EQUAL: return cmp==0;
        case UNEQUAL: return cmp!=0;
        case LESS: return cmp<0;
        case LESS_EQ: return cmp<=0;
        case GREATER: return cmp>0;
        default: return cmp>=0;
    }
}

void execute(const Program *p, const char *src, unsigned budget, Result *r) {
    r->length=r->steps=r->peak=0;
    r->text[0]=0;
    r->error=p->error;
    if (r->error.message) return;
    Value stack[SLOTS];
    Heap heap={.stack=stack,.threshold=INITIAL_GC};
    Frame frames[CALLS];
    unsigned pc=0, sp=0, base=0, depth=0;
    const char *why;
    Ins in={0};
    // The compiler fixes the operand types. All values occupy one slot.
    while (pc<p->count) {
        in=p->code[pc++];
        if (r->steps>=budget) {
            why="Bas karo! Instruction limit aa gayi. Loop ki condition dekho.";
            goto fail;
        }
        r->steps++;
        unsigned arg=in.arg;
        Value a,b;
        switch ((Op)in.op) {
            case NEW_ARRAY: {
                if (arg>sp-base) goto invalid;
                if (!arg && sp==SLOTS) goto stack_full;
                Object *o=array_new(&heap,sp,in.type,arg);
                if (!o) goto memory;
                sp-=arg;
                heap.tags[sp]=in.type;
                stack[sp++].obj=o;
                if (sp>r->peak) r->peak=sp;
                break;
            }
            case LOAD_AT: case SAVE_AT: {
                unsigned size=in.op==LOAD_AT ? 2 : 3;
                if (sp-base<size) goto invalid;
                sp-=size;
                Object *o=stack[sp].obj;
                unsigned index=(unsigned)stack[sp+1].i;
                if (index>=o->length) {
                    why="Index bahar hai! 0 se lambai(dabba) - 1 tak rakho.";
                    goto fail;
                }
                if (in.op==SAVE_AT) o->items[index]=stack[sp+2];
                else {
                    heap.tags[sp]=in.type;
                    stack[sp++]=o->items[index];
                }
                break;
            }
            case LENGTH:
                if (sp==base) goto invalid;
                stack[sp-1].i=(int32_t)stack[sp-1].obj->length;
                heap.tags[sp-1]=GINTI;
                break;
            case PUSH_ITEM:
                if (sp-base<2) goto invalid;
                if (!push_item(&heap,sp,stack[sp-2].obj,stack[sp-1])) goto memory;
                sp-=2;
                break;
            case POP_ITEM: {
                if (sp==base) goto invalid;
                Object *o=stack[sp-1].obj;
                if (!o->length) { why="Dabba khaali hai! Pehle daalo se value rakho."; goto fail; }
                stack[sp-1]=o->items[--o->length];
                heap.tags[sp-1]=(uint8_t)element(in.type);
                break;
            }
            case INCREMENT: case DECREMENT: {
                if (in.slot>=sp-base || arg>=p->values) goto invalid;
                int64_t x=stack[base+in.slot].i, y=p->constants[arg].i;
                int64_t v=in.op==INCREMENT ? x+y : x-y;
                if (v<INT32_MIN || v>INT32_MAX) goto overflow;
                stack[base+in.slot].i=(int32_t)v;
                break;
            }
            case LOCAL_LT: case LOCAL_LE: case LOCAL_GT: case LOCAL_GE: {
                if (in.slot>=sp-base || arg>=p->values) goto invalid;
                if (sp==SLOTS) goto stack_full;
                int32_t x=stack[base+in.slot].i, y=p->constants[arg].i;
                heap.tags[sp]=PAKKA;
                stack[sp++].i=in.op==LOCAL_LT ? x<y : in.op==LOCAL_LE ? x<=y :
                              in.op==LOCAL_GT ? x>y : x>=y;
                if (sp>r->peak) r->peak=sp;
                break;
            }
            case CONST_VAL: case GET:
                if (sp==SLOTS) goto stack_full;
                if (in.op==GET && arg>=sp-base) goto invalid;
                heap.tags[sp]=in.type;
                stack[sp]=in.op==GET ? stack[base+arg] : p->constants[arg];
                if (++sp>r->peak) r->peak=sp;
                break;
            case PUT:
                if (arg>=sp-base || sp-base<2) goto invalid;
                sp--;
                stack[base+arg]=stack[sp];
                break;
            case DROP:
                if (arg>sp-base) goto invalid;
                sp-=arg;
                break;
            case NOT: case NEG:
                if (sp==base) goto invalid;
                if (in.op==NOT) stack[sp-1].i=!stack[sp-1].i;
                else if (in.type==DASHAMLAV) stack[sp-1].f=-stack[sp-1].f;
                else {
                    if (stack[sp-1].i==INT32_MIN) goto overflow;
                    stack[sp-1].i=-stack[sp-1].i;
                }
                break;
            case EQUAL: case UNEQUAL: case LESS: case LESS_EQ: case GREATER: case GREATER_EQ:
                if (sp-base<2) goto invalid;
                b=stack[--sp];
                heap.tags[sp-1]=PAKKA;
                stack[sp-1].i=compare((Op)in.op,(Kind)in.type,stack[sp-1],b);
                break;
            case ADD: case SUB: case MUL: case DIVIDE: case REM:
                if (sp-base<2) goto invalid;
                b=stack[--sp];
                a=stack[sp-1];
                if (in.type==DASHAMLAV) {
                    if (in.op==DIVIDE && b.f==0) goto zero;
                    double v=in.op==ADD ? a.f+b.f : in.op==SUB ? a.f-b.f :
                             in.op==MUL ? a.f*b.f : a.f/b.f;
                    if (!isfinite(v)) goto overflow;
                    stack[sp-1].f=v;
                } else {
                    int64_t x=a.i, y=b.i;
                    if ((in.op==DIVIDE || in.op==REM) && !y) goto zero;
                    int64_t v=in.op==ADD ? x+y : in.op==SUB ? x-y :
                              in.op==MUL ? x*y : in.op==DIVIDE ? x/y : x%y;
                    if (v<INT32_MIN || v>INT32_MAX) goto overflow;
                    stack[sp-1].i=(int32_t)v;
                }
                break;
            case JUMP: pc=arg; break;
            case JUMP_FALSE:
                if (sp==base) goto invalid;
                if (!stack[--sp].i) pc=arg;
                break;
            case AND_THEN: case OR_ELSE:
                if (sp==base) goto invalid;
                if (stack[sp-1].i==(in.op==OR_ELSE)) pc=arg;
                else sp--;
                break;
            case INVOKE: {
                if (depth==CALLS) {
                    why="Jugaad pe jugaad! Recursion ka base case check karo.";
                    goto fail;
                }
                if (arg>=MAX_FUNCS) goto invalid;
                Function fn=p->functions[arg];
                if (fn.arity>sp-base) goto invalid;
                frames[depth++]=(Frame){pc,base};
                base=sp-fn.arity;
                pc=fn.entry;
                break;
            }
            case RET:
                if (!depth) goto invalid;
                if (in.type!=KHAALI) {
                    if (sp==base) goto invalid;
                    heap.tags[base]=in.type;
                    stack[base]=stack[sp-1];
                    sp=base+1;
                } else sp=base;
                pc=frames[--depth].pc;
                base=frames[depth].base;
                break;
            case SHOW:
                if (sp==base) goto invalid;
                if ((arg && !append(r," ")) || !show(r,(Kind)in.type,stack[--sp])) goto full;
                break;
            case NEWLINE:
                if (!append(r,"\n")) goto full;
                break;
            case HALT: collect(&heap,0); return;
            default: goto invalid;
        }
    }
memory: why="Memory bhar gayi! Chhote dabbe rakho."; goto fail;
invalid: why="Bytecode gadbad hai! Compiler ko report karo."; goto fail;
stack_full: why="Stack bhar gaya! Variables ya calls kam karo."; goto fail;
zero: why="Zero se divide? Doosra divisor lagao."; goto fail;
overflow: why="Number range se bahar! Chhoti value lagao."; goto fail;
full: why="Bahut bol liya! Output 64 KiB tak rakho.";
fail:
    collect(&heap,0);
    r->error=(Error){position(src,in.offset),why};
}
