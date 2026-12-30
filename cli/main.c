#include "vm.h"
#include <stdio.h>
#include <string.h>

static char source[SOURCE_LIMIT+1];
static Result result;

int main(int argc, char **argv) {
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
    execute(&p,source,STEP_LIMIT,&result);
    fwrite(result.text,1,result.length,stdout);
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
