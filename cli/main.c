#include "vm.h"
#include "version.h"
#include <stdio.h>
#include <string.h>

static char source[SOURCE_LIMIT+1];
static Result result;

int main(int argc, char **argv) {
    if (argc==2 && !strcmp(argv[1],"--version")) {
        puts("Chinar " CHINAR_VERSION);
        return 0;
    }
    if (argc==2 && !strcmp(argv[1],"--help")) {
        puts("Chinar " CHINAR_VERSION "\n"
             "Usage: chinar [--stats] program.chn\n"
             "  --stats    Print bytecode and VM statistics\n"
             "  --version  Show the installed version\n"
             "  --help     Show this help\n"
             "Guide: https://github.com/AdityaDabgotra/Chinar#syntax-guide");
        return 0;
    }
    int stats=argc==3 && !strcmp(argv[1],"--stats");
    if (argc!=2 && !stats) {
        fputs("Usage: chinar [--stats] program.chn\n",stderr);
        return 2;
    }
    const char *path=argv[argc-1];
    size_t len=strlen(path);
    if (len<4 || strcmp(path+len-4,".chn")) {
        fputs("File ka extension .chn rakho.\n",stderr);
        return 2;
    }
    FILE *file=fopen(path,"rb");
    if (!file) { perror(path); return 2; }
    size_t size=fread(source,1,sizeof source,file);
    int failed=ferror(file);
    fclose(file);
    if (failed) { fputs("File padh nahi paaya. Path check karo.\n",stderr); return 2; }
    Program p=compile(source,size);
    Machine *vm=start_vm(&p,source,STEP_LIMIT,&result);
    const char *prompt=advance_vm(vm,NULL,0);
    unsigned printed=0;
    while (prompt) {
        fwrite(result.text+printed,1,result.length-printed,stdout);
        printed=result.length;
        printf("%s ",prompt);
        fflush(stdout);
        char line[INPUT_LIMIT+2];
        size_t n=0;
        int ch;
        while ((ch=getchar())!=EOF && ch!='\n') {
            line[n++]=(char)ch;
            if (n==sizeof line) break;
        }
        int eof=ch==EOF && !n;
        if (n && line[n-1]=='\r') n--;
        prompt=advance_vm(vm,eof ? NULL : line,n);
    }
    close_vm(vm);
    fwrite(result.text+printed,1,result.length-printed,stdout);
    if (result.error.message) {
        Token at=result.error.at;
        fprintf(stderr,"%s:%u:%u: %s\n",path,at.line,at.col,result.error.message);
    } else if (stats) {
        fprintf(stderr,"%u instructions, %zu bytecode bytes, %u steps, %u peak slots\n",
                p.count,p.count*sizeof(Ins),result.steps,result.peak);
    }
    free_program(&p);
    return result.error.message ? 1 : 0;
}
