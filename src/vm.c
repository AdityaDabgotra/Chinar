#include "vm.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct { unsigned pc, base; } Frame;

static int append(Result *r, const char *s) {
    size_t n=strlen(s);
    if (n>OUTPUT_LIMIT-r->length) return 0;
    memcpy(r->text+r->length,s,n+1);
    r->length+=(unsigned)n;
    return 1;
}

static int show(Result *r, Kind k, Value v) {
    char buf[64];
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
                stack[sp++].i=in.op==LOCAL_LT ? x<y : in.op==LOCAL_LE ? x<=y :
                              in.op==LOCAL_GT ? x>y : x>=y;
                if (sp>r->peak) r->peak=sp;
                break;
            }
            case CONST_VAL: case GET:
                if (sp==SLOTS) goto stack_full;
                if (in.op==GET && arg>=sp-base) goto invalid;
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
            case HALT: return;
            default: goto invalid;
        }
    }
invalid: why="Bytecode gadbad hai! Compiler ko report karo."; goto fail;
stack_full: why="Stack bhar gaya! Variables ya calls kam karo."; goto fail;
zero: why="Zero se divide? Doosra divisor lagao."; goto fail;
overflow: why="Number range se bahar! Chhoti value lagao."; goto fail;
full: why="Bahut bol liya! Output 64 KiB tak rakho.";
fail:
    r->error=(Error){position(src,in.offset),why};
}
