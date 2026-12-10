#include <stdio.h>
#include <string.h>
#include "../platform/thread_context.h"
int main(void)
{
    union { uint32_t words[80]; PsplinkModernThreadContext ctx; } saved;
    memset(&saved,0,sizeof(saved));
    saved.words[14]=0x08810128;
    saved.words[47]=0x0880fd90;
    saved.words[68]=0x7f800001; /* Legacy EPC offset lands in the FPR bank. */
    if(psplinkModernContextPc(&saved.ctx)!=0x08810128)return 1;
    saved.ctx.type=1;
    if(psplinkModernContextPc(&saved.ctx)!=0x0880fd90)return 2;
    saved.ctx.type=3;
    if(psplinkModernContextPc(&saved.ctx)!=0x08810128)return 3;
    puts("Modern full/callee context PC and legacy-NaN regression passed");
    return 0;
}
