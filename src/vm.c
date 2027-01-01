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
    char text[];
} Object;
enum { HEAP_LIMIT=4*1024*1024, INITIAL_GC=65536 };
typedef struct {
    Object *head;
    size_t used, threshold;
    Value *stack;
    uint8_t tags[SLOTS];
} Heap;

// A literal lives in the compiled program. Only mark dynamically allocated text.
static void mark_text(const char *s) {
    if (s[-1]) ((char *)s)[-1]=2;
}

static void collect(Heap *h, unsigned sp) {
    for (unsigned i=0;i<sp;i++) {
        if (h->tags[i]==LAFZ) mark_text(h->stack[i].s);
        if (!array_type(h->tags[i])) continue;
        Object *a=h->stack[i].obj;
        if (!a->marked && a->type==ARRAY_TEXT)
            for (unsigned j=0;j<a->length;j++) mark_text(a->items[j].s);
        a->marked=1;
    }
    Object **link=&h->head;
    while (*link) {
        Object *o=*link;
        if (o->type==LAFZ) {
            o->marked=o->text[0]==2;
            o->text[0]=1;
        }
        if (o->marked) {
            o->marked=0;
            link=&o->next;
        } else {
            *link=o->next;
            h->used-=sizeof *o+(o->type==LAFZ ? o->length+2 : o->capacity*sizeof(Value));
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

static char *text_new(Heap *h, unsigned sp, unsigned length) {
    size_t bytes=sizeof(Object)+length+2;
    if (!room(h,sp,bytes)) return NULL;
    Object *o=malloc(bytes);
    if (!o) return NULL;
    *o=(Object){.next=h->head,.type=LAFZ,.length=length};
    h->head=o;
    h->used+=bytes;
    o->text[0]=1;
    o->text[length+1]=0;
    return o->text+1;
}

// Count Unicode code points. The lexer and input reader validate UTF-8 first.
static unsigned characters(const char *s, unsigned bytes) {
    unsigned count=0;
    for (unsigned i=0;i<bytes;i++) count+=((unsigned char)s[i]&0xc0)!=0x80;
    return count;
}

static int space(char c) { return c==' ' || (c>='\t' && c<='\r'); }

// KMP keeps search and replace linear even for repeated prefixes.
// For replacements, record non-overlapping byte positions before allocating.
static int matches(const char *s, unsigned n, const char *key, unsigned m,
                   uint16_t *positions, unsigned *count) {
    *count=0;
    if (m>n) return 1;
    uint16_t *prefix=malloc(m*sizeof *prefix);
    if (!prefix) return 0;
    prefix[0]=0;
    for (unsigned i=1,j=0;i<m;i++) {
        while (j && key[i]!=key[j]) j=prefix[j-1];
        if (key[i]==key[j]) j++;
        prefix[i]=(uint16_t)j;
    }
    for (unsigned i=0,j=0;i<n;i++) {
        while (j && s[i]!=key[j]) j=prefix[j-1];
        if (s[i]==key[j]) j++;
        if (j==m) {
            positions[(*count)++]=(uint16_t)(i+1-m);
            j=0;
        }
    }
    free(prefix);
    return 1;
}

static const char *text_op(Heap *h, unsigned sp, Ins in, Result *r, unsigned budget) {
    unsigned base=sp-in.arg;
    Value *v=h->stack+base;
    Op op=(Op)in.op;
    const char *s=v[0].s;
    unsigned n=(unsigned)strlen(s);
    unsigned m=in.arg>=2 && op!=SLICE_TEXT ? (unsigned)strlen(v[1].s) : 0;
    unsigned k=op==REPLACE_TEXT ? (unsigned)strlen(v[2].s) : 0;
    unsigned cost=(n+m+k)/16;
    if (cost>budget-r->steps) return "Lafz pe limit aa gayi! Loop chhota karo.";
    r->steps+=cost;
    const char *memory="Memory kam hai! Chhote lafz rakho.";
    const char *limit="Lafz bahut lamba hai! 64 KiB tak rakho.";
    char *out;
    if (op==LENGTH) {
        v->i=(int32_t)characters(s,n);
        h->tags[base]=GINTI;
        return NULL;
    }
    if (op==FIND_TEXT || op==REPLACE_TEXT) {
        if (!m) {
            if (op==REPLACE_TEXT) return "Kya badlu? Doosra lafz khaali mat rakho.";
            v->i=0;
            h->tags[base]=GINTI;
            return NULL;
        }
        unsigned count=0;
        uint16_t *at=malloc((1+n/m)*sizeof *at);
        if (!at || !matches(s,n,v[1].s,m,at,&count)) { free(at); return memory; }
        if (op==FIND_TEXT) {
            v->i=count ? (int32_t)characters(s,at[0]) : -1;
            h->tags[base]=GINTI;
            free(at);
            return NULL;
        }
        if (!count) { free(at); return NULL; }
        unsigned keep=n-count*m;
        if (k>(SOURCE_LIMIT-keep)/count) { free(at); return limit; }
        out=text_new(h,sp,keep+count*k);
        if (!out) { free(at); return memory; }
        unsigned from=0, pos=0;
        for (unsigned i=0;i<count;i++) {
            unsigned len=at[i]-from;
            memcpy(out+pos,s+from,len);
            memcpy(out+pos+len,v[2].s,k);
            pos+=len+k;
            from=at[i]+m;
        }
        memcpy(out+pos,s+from,n-from);
        free(at);
    } else if (op==JOIN_TEXT) {
        if (n+m>SOURCE_LIMIT) return limit;
        out=text_new(h,sp,n+m);
        if (!out) return memory;
        memcpy(out,s,n);
        memcpy(out+n,v[1].s,m);
    } else {
        unsigned start=0, end=n;
        if (op==SLICE_TEXT) {
            int32_t lo=v[1].i, hi=v[2].i;
            if (lo<0 || hi<lo || (unsigned)hi>characters(s,n))
                return "Kaato mein 0 <= shuru <= ant <= lambai rakho.";
            int32_t index=0;
            for (unsigned i=0;i<=n;i++) {
                if (((unsigned char)s[i]&0xc0)==0x80) continue;
                if (index==lo) start=i;
                if (index==hi) { end=i; break; }
                index++;
            }
        } else if (op==TRIM_TEXT) {
            while (start<end && space(s[start])) start++;
            while (end>start && space(s[end-1])) end--;
        }
        out=text_new(h,sp,end-start);
        if (!out) return memory;
        for (unsigned i=start;i<end;i++) {
            char ch=s[i];
            if (op==UPPER_TEXT && ch>='a' && ch<='z') ch-='a'-'A';
            if (op==LOWER_TEXT && ch>='A' && ch<='Z') ch+='a'-'A';
            out[i-start]=ch;
        }
    }
    v->s=out;
    return NULL;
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

struct Machine {
    const Program *p;
    const char *src;
    Result *result;
    unsigned budget, pc, sp, base, depth;
    int done;
    Value stack[SLOTS];
    Frame frames[CALLS];
    Heap heap;
};

Machine *start_vm(const Program *p, const char *src, unsigned budget, Result *r) {
    r->length=r->steps=r->peak=0;
    r->text[0]=0;
    r->error=p->error;
    if (r->error.message) return NULL;
    Machine *m=calloc(1,sizeof *m);
    if (!m) { r->error=(Error){position(src,0),"Memory kam hai! Phir koshish karo."}; return NULL; }
    m->p=p;
    m->src=src;
    m->budget=budget;
    m->result=r;
    m->heap.stack=m->stack;
    m->heap.threshold=INITIAL_GC;
    return m;
}

void close_vm(Machine *m) {
    if (!m) return;
    collect(&m->heap,0);
    free(m);
}

// Input is data only. Validate decimal syntax before conversion to reject
// partial parses, embedded NULs, exponents, hex numbers, infinities and NaNs.
static const char *read_value(Machine *m, Kind k, const char *line, size_t size) {
    if (!line) return "Jawab nahi mila! Pucho ko ek line do.";
    if (size>INPUT_LIMIT) return "Jawab lamba hai! 4096 bytes tak rakho.";
    if (!valid_utf8(line,size) || memchr(line,'\r',size) || memchr(line,'\n',size))
        return "Ek saaf UTF-8 line do.";
    Value *v=m->stack+m->sp-1;
    if (k==LAFZ) {
        char *s=text_new(&m->heap,m->sp,(unsigned)size);
        if (!s) return "Memory kam hai! Jawab chhota karo.";
        memcpy(s,line,size);
        v->s=s;
        return NULL;
    }
    while (size && space(*line)) { line++; size--; }
    while (size && space(line[size-1])) size--;
    if (k==PAKKA) {
        if (size==4 && !memcmp(line,"haan",4)) v->i=1;
        else if (size==2 && !memcmp(line,"na",2)) v->i=0;
        else return "Faisla karo! haan ya na likho.";
        return NULL;
    }
    const char *bad=k==GINTI ? "Ginti chahiye! 42 jaisa poora number do." :
                              "Dashamlav chahiye! 12.5 jaisa number do.";
    if (!size || size>=128) return bad;
    char buf[128];
    memcpy(buf,line,size);
    buf[size]=0;
    unsigned i=buf[0]=='+' || buf[0]=='-';
    int dot=0;
    if (i==size || buf[i]=='.') return bad;
    for (;i<size;i++) {
        if (buf[i]=='.' && k==DASHAMLAV && !dot && i+1<size) dot=1;
        else if (buf[i]<'0' || buf[i]>'9') return bad;
    }
    double x=strtod(buf,NULL);
    if (!isfinite(x)) return bad;
    if (k==GINTI) {
        if (x<INT32_MIN || x>INT32_MAX) return bad;
        v->i=(int32_t)x;
    } else v->f=x;
    return NULL;
}

const char *advance_vm(Machine *m, const char *line, size_t size) {
    if (!m || m->done) return NULL;
    const Program *p=m->p;
    const char *src=m->src;
    Result *r=m->result;
    Heap *heap=&m->heap;
    Value *stack=m->stack;
    Frame *frames=m->frames;
    unsigned pc=m->pc, sp=m->sp, base=m->base, depth=m->depth, budget=m->budget;
    const char *why;
    Ins in={0};
    if (pc) {
        in=p->code[pc-1];
        why=read_value(m,in.type,line,size);
        if (why) goto fail;
        heap->tags[sp-1]=in.type;
    }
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
            case ASK:
                if (sp==base) goto invalid;
                if (strlen(stack[sp-1].s)>INPUT_LIMIT) {
                    why="Sawaal lamba hai! 4096 bytes tak rakho.";
                    goto fail;
                }
                m->pc=pc;
                m->sp=sp;
                m->base=base;
                m->depth=depth;
                return stack[sp-1].s;
            case NEW_ARRAY: {
                if (arg>sp-base) goto invalid;
                if (!arg && sp==SLOTS) goto stack_full;
                Object *o=array_new(heap,sp,in.type,arg);
                if (!o) goto memory;
                sp-=arg;
                heap->tags[sp]=in.type;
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
                    heap->tags[sp]=in.type;
                    stack[sp++]=o->items[index];
                }
                break;
            }
            case JOIN_TEXT: case SLICE_TEXT: case FIND_TEXT: case REPLACE_TEXT:
            case UPPER_TEXT: case LOWER_TEXT: case TRIM_TEXT:
            case LENGTH:
                if (in.type==LAFZ) {
                    if (!arg || arg>sp-base) goto invalid;
                    why=text_op(heap,sp,in,r,budget);
                    if (why) goto fail;
                    sp=sp-arg+1;
                    break;
                }
                if (sp==base) goto invalid;
                stack[sp-1].i=(int32_t)stack[sp-1].obj->length;
                heap->tags[sp-1]=GINTI;
                break;
            case PUSH_ITEM:
                if (sp-base<2) goto invalid;
                if (!push_item(heap,sp,stack[sp-2].obj,stack[sp-1])) goto memory;
                sp-=2;
                break;
            case POP_ITEM: {
                if (sp==base) goto invalid;
                Object *o=stack[sp-1].obj;
                if (!o->length) { why="Dabba khaali hai! Pehle daalo se value rakho."; goto fail; }
                stack[sp-1]=o->items[--o->length];
                heap->tags[sp-1]=(uint8_t)element(in.type);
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
                heap->tags[sp]=PAKKA;
                stack[sp++].i=in.op==LOCAL_LT ? x<y : in.op==LOCAL_LE ? x<=y :
                              in.op==LOCAL_GT ? x>y : x>=y;
                if (sp>r->peak) r->peak=sp;
                break;
            }
            case CONST_VAL: case GET:
                if (sp==SLOTS) goto stack_full;
                if (in.op==GET && arg>=sp-base) goto invalid;
                heap->tags[sp]=in.type;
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
                heap->tags[sp-1]=PAKKA;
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
                    heap->tags[base]=in.type;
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
            case HALT: m->done=1; return NULL;
            default: goto invalid;
        }
    }
memory: why="Memory bhar gayi! Chhote dabbe aur lafz rakho."; goto fail;
invalid: why="Bytecode gadbad hai! Compiler ko report karo."; goto fail;
stack_full: why="Stack bhar gaya! Variables ya calls kam karo."; goto fail;
zero: why="Zero se divide? Doosra divisor lagao."; goto fail;
overflow: why="Number range se bahar! Chhoti value lagao."; goto fail;
full: why="Bahut bol liya! Output 64 KiB tak rakho.";
fail:
    m->done=1;
    r->error=(Error){position(src,in.offset),why};
    return NULL;
}

void execute(const Program *p, const char *src, unsigned budget, Result *r) {
    Machine *m=start_vm(p,src,budget,r);
    if (advance_vm(m,NULL,0)) advance_vm(m,NULL,0);
    close_vm(m);
}
