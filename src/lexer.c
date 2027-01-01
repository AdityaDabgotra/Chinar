#include "lexer.h"
#include <string.h>

int valid_utf8(const char *src, size_t size) {
    const unsigned char *s=(const unsigned char *)src;
    for (size_t i=0;i<size;) {
        unsigned a=s[i++];
        if (!a) return 0;
        if (a<0x80) continue;
        if (a<0xc2 || a>0xf4) return 0;
        unsigned n=a<0xe0 ? 1 : a<0xf0 ? 2 : 3;
        if (n>size-i) return 0;
        unsigned b=s[i];
        if ((a==0xe0 && b<0xa0) || (a==0xed && b>=0xa0) ||
            (a==0xf0 && b<0x90) || (a==0xf4 && b>=0x90)) return 0;
        while (n--) if ((s[i++]&0xc0)!=0x80) return 0;
    }
    return 1;
}

Lexer lexer(const char *src, size_t size) {
    if (size > SOURCE_LIMIT)
        return (Lexer){.line=1, .col=1, .error="File moti ho gayi! 64 KiB tak rakho."};
    return (Lexer){.src=src, .size=(uint32_t)size, .line=1, .col=1};
}

static char peek(const Lexer *l) {
    return l->pos < l->size ? l->src[l->pos] : '\0';
}

static char take(Lexer *l) {
    char c = l->src[l->pos++];
    if (c == '\r' || c == '\n') {
        if (c == '\r' && peek(l) == '\n') l->pos++;
        l->line++;
        l->col = 1;
    } else l->col++;
    return c;
}

static int digit(char c) { return c >= '0' && c <= '9'; }
static int letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static Kind word(const char *s, uint32_t n) {
    static const struct { const char *name; Kind kind; } words[] = {
        {"chakkar",CHAKKAR}, {"ghoomo",GHOOMO}, {"se",SE}, {"tak",TAK},
        {"dabba",DABBA}, {"maan",MAAN}, {"jugaad",JUGAAD}, {"wapas",WAPAS}, {"bol",BOL},
        {"agar",AGAR}, {"warna",WARNA}, {"jabtak",JABTAK}, {"bas",BAS},
        {"agla",AGLA}, {"haan",HAAN}, {"na",NA}, {"aur",AUR}, {"ya",YA},
        {"nahi",NAHI}, {"ginti",GINTI}, {"dashamlav",DASHAMLAV},
        {"pakka",PAKKA}, {"lafz",LAFZ}, {"khaali",KHAALI}
    };
    for (size_t i=0; i < sizeof words / sizeof *words; i++)
        if (strlen(words[i].name) == n && !memcmp(s, words[i].name, n))
            return words[i].kind;
    return ID;
}

Token scan(Lexer *l) {
    while (l->pos < l->size) {
        char c = peek(l);
        if (c == '/' && l->pos+1 < l->size && l->src[l->pos+1] == '/') {
            while (peek(l) && peek(l) != '\n' && peek(l) != '\r') take(l);
        } else if (c == ' ' || c == '\n' || c == '\r' || c == '\t') take(l);
        else break;
    }
    Token t = {END, l->pos, 0, l->line, l->col};
    if (l->error) { t.kind = BAD; return t; }
    if (l->pos == l->size) return t;
    char c = take(l);
    if (letter(c)) {
        while (letter(peek(l)) || digit(peek(l))) take(l);
        t.kind = word(l->src + t.start, l->pos - t.start);
    } else if (digit(c)) {
        t.kind = INTEGER;
        while (digit(peek(l))) take(l);
        if (peek(l) == '.' && l->pos+1 < l->size && digit(l->src[l->pos+1])) {
            take(l);
            while (digit(peek(l))) take(l);
            t.kind = REAL;
        }
    } else if (c == '"') {
        t.kind = TEXT;
        while (peek(l) && peek(l) != '"' && peek(l) != '\n' && peek(l) != '\r') {
            if (take(l) == '\\') {
                if (!peek(l) || !strchr("nrt\"\\", peek(l))) {
                    l->error = "Escape galat hai! \\n, \\t, \\r, \\\\ ya \\\" lagao.";
                    break;
                }
                take(l);
            }
        }
        if (!l->error) {
            if (peek(l) == '"') {
                take(l);
                if (!valid_utf8(l->src+t.start,l->pos-t.start))
                    l->error="Lafz ko UTF-8 mein save karo.";
            }
            else l->error = "Lafz adhura hai! Aakhir mein \" lagao.";
        }
    } else {
        switch (c) {
            case '[': t.kind=LS; break;
            case ']': t.kind=RS; break;
            case '(': t.kind=LP; break;
            case ')': t.kind=RP; break;
            case '{': t.kind=LB; break;
            case '}': t.kind=RB; break;
            case ',': t.kind=COMMA; break;
            case ';': t.kind=SEMI; break;
            case '+': t.kind=PLUS; break;
            case '-': t.kind=MINUS; break;
            case '*': t.kind=STAR; break;
            case '/': t.kind=SLASH; break;
            case '%': t.kind=MOD; break;
            case '=': case '!': case '>': case '<':
                if (peek(l) == '=') {
                    take(l);
                    t.kind = c=='=' ? EQ : c=='!' ? NE : c=='>' ? GE : LE;
                } else if (c == '!') l->error = "Arre! ! ki jagah nahi likho.";
                else t.kind = c=='=' ? SET : c=='>' ? GT : LT;
                break;
            default: l->error = "Yeh kya hai? Anjaan character hatao.";
        }
    }
    if (l->error) t.kind=BAD;
    t.length = l->pos - t.start;
    return t;
}
