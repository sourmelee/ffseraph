#include "console_crash.h"
#if defined(__3DS__)
#include <3ds.h>
#elif defined(__SWITCH__)
#include <switch.h>
#endif
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <unistd.h>

namespace seraph {
#if defined(__3DS__) || defined(__SWITCH__)
namespace {
std::atomic<bool> reporting{false};
// No allocation and no stdio locks: the crashed thread may hold them.
// newlib: the descriptor freopen() gave stderr (the log).
void put(const char* text){(void)!write(stderr->_file,text,std::strlen(text));}
void hex(unsigned long long value,int digits,char* out){
    for(int i=digits-1;i>=0;--i){out[i]="0123456789abcdef"[value&15];value>>=4;}
    out[digits]=0;
}
void field(const char* name,unsigned long long value,int digits){
    char text[24];hex(value,digits,text);put(name);put(text);
}
}
#endif

#if defined(__3DS__)
namespace {
alignas(8) unsigned char handlerStack[0x4000];
[[noreturn]] __attribute__((target("arm"))) void report(ERRF_ExceptionInfo* exception,CpuRegisters* regs) {
    if(reporting.exchange(true))svcExitProcess();
    static const char* const kinds[]{"prefetch abort","data abort","undefined instruction","floating-point exception"};
    put("\nCrash: ");put(exception->type<=3?kinds[exception->type]:"exception");
    put(threadGetCurrent()?" on a worker thread":" on the main thread");
    field("\n  pc ",regs->pc,8);field(" lr ",regs->lr,8);field(" sp ",regs->sp,8);
    field(" fault address ",exception->far,8);field(" status ",exception->fsr,8);
    for(int i=0;i<13;++i){if(i%7==0)put("\n ");char name[8]={' ','r',char(i<10?'0'+i:'1'),char(i<10?' ':'0'+i-10),' ',0};field(name,regs->r[i],8);}
    MemInfo code{},stack{};PageInfo page{};
    const bool haveCode=R_SUCCEEDED(svcQueryMemory(&code,&page,regs->pc))&&(code.perm&MEMPERM_EXECUTE);
    const bool haveStack=R_SUCCEEDED(svcQueryMemory(&stack,&page,regs->sp))&&(stack.perm&MEMPERM_READ);
    put("\n  return addresses on the stack:");
    if(haveCode&&haveStack){
        const u32 end=std::min<u32>(stack.base_addr+stack.size,regs->sp+0x2000);
        int found=0;
        for(u32 at=regs->sp&~3U;at+4<=end&&found<24;at+=4){
            const u32 word=*reinterpret_cast<const volatile u32*>(at);
            if(word>=code.base_addr&&word<code.base_addr+code.size){field(" ",word,8);++found;}
        }
        if(!found)put(" none");
    }else put(" stack unreadable");
    put("\n  Match these with the symbols-New-3DS artifact of this build.\n");
    svcBreak(USERBREAK_PANIC);
    for(;;)svcExitProcess();
}
}
void installConsoleCrashReport(){installConsoleCrashReportOnThread();}
void installConsoleCrashReportOnThread(){
    threadOnException(report,handlerStack+sizeof handlerStack,WRITE_DATA_TO_HANDLER_STACK);
}
#elif defined(__SWITCH__)
void installConsoleCrashReport(){}
void installConsoleCrashReportOnThread(){}
}
extern "C" {
// libnx calls this on a CPU exception; returning lets the system finish
// (Atmosphere writes its own crash report as well).
alignas(16) u8 __nx_exception_stack[0x4000];
u64 __nx_exception_stack_size=sizeof(__nx_exception_stack);
void __libnx_exception_handler(ThreadExceptionDump* context) {
    using namespace seraph;
    if(reporting.exchange(true))return;
    MemoryInfo code{};u32 page=0;
    const bool haveCode=R_SUCCEEDED(svcQueryMemory(&code,&page,context->pc.x));
    const u64 base=haveCode?code.addr:0;
    put("\nCrash: exception ");field("",context->error_desc,4);
    field("\n  module base ",base,16);
    field("\n  pc +",context->pc.x-base,8);field(" lr +",context->lr.x-base,8);
    field(" sp ",context->sp.x,16);field(" fault address ",context->far.x,16);
    for(int i=0;i<29;++i){if(i%4==0)put("\n ");char name[8]={' ','x',char(i<10?'0'+i:'0'+i/10),char(i<10?' ':'0'+i%10),' ',0};field(name,context->cpu_gprs[i].x,16);}
    MemoryInfo stack{};
    put("\n  return addresses on the stack (module offsets):");
    if(haveCode&&R_SUCCEEDED(svcQueryMemory(&stack,&page,context->sp.x))&&(stack.perm&Perm_R)){
        const u64 end=std::min<u64>(stack.addr+stack.size,context->sp.x+0x2000);
        int found=0;
        for(u64 at=context->sp.x&~7ULL;at+8<=end&&found<24;at+=8){
            const u64 word=*reinterpret_cast<const volatile u64*>(at);
            if(word>=code.addr&&word<code.addr+code.size){field(" +",word-base,8);++found;}
        }
        if(!found)put(" none");
    }else put(" stack unreadable");
    put("\n  Match these with the symbols-Switch artifact of this build.\n");
}
}
namespace seraph {
#else
void installConsoleCrashReport(){}
void installConsoleCrashReportOnThread(){}
#endif
}
