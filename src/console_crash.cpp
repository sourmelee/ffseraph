#include "console_crash.h"
#if defined(__3DS__)
#include <3ds.h>
#elif defined(__SWITCH__)
#include <switch.h>
#elif defined(__WIIU__)
#include <coreinit/context.h>
#include <coreinit/exception.h>
#include <coreinit/thread.h>
#include <proc_ui/procui.h>
#include <sysapp/launch.h>
#include <cstdint>
#include <cstdlib>
// wut's linker script puts .syscall at the start of the program's code and
// .fini at its end; build-wiiu.sh checks the first.
extern "C" __attribute__((section(".syscall"),used)) void ffseraphCodeStart(){}
extern "C" __attribute__((section(".fini"),used)) void ffseraphCodeEnd(){}
#elif defined(__PS3__)
#include <ppu-asm.h>
#include <sys/dbg.h>
#include <sys/process.h>
#include <sysmodule/sysmodule.h>
#include <cstdint>
#elif defined(__PS4__)
#include <orbis/libkernel.h>
#include <cstdint>
extern "C" char __text_start[],__eh_frame_start[]; // OpenOrbis link.x: the program's first byte, and past its code and constants
// libkernel exports these; OpenOrbis 0.5.4 does not declare them.
extern "C" int sceKernelInstallExceptionHandler(int signal,void(*handler)(int,void*));
extern "C" int sceKernelRemoveExceptionHandler(int signal);
#endif
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <unistd.h>

namespace seraph {
#if defined(__3DS__) || defined(__SWITCH__) || defined(__PS4__) || defined(__WIIU__) || defined(__PS3__)
namespace {
std::atomic<bool> reporting{false};
// No allocation and no stdio locks: the crashed thread may hold them.
#if defined(__PS4__)
int logFile=-1; // a descriptor of its own for the log, opened before anything can fail
void put(const char* text){if(logFile>=0)sceKernelWrite(logFile,text,std::strlen(text));}
#else
// newlib: the descriptor freopen() gave stderr (the log).
void put(const char* text){(void)!write(stderr->_file,text,std::strlen(text));}
#endif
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
void installConsoleCrashReport(const char*){installConsoleCrashReportOnThread();}
void installConsoleCrashReportOnThread(){
    threadOnException(report,handlerStack+sizeof handlerStack,WRITE_DATA_TO_HANDLER_STACK);
}
#elif defined(__SWITCH__)
void installConsoleCrashReport(const char*){}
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
#elif defined(__WIIU__)
namespace {
// The exception callback runs with interrupts off and cannot reach the file
// system. It keeps the registers and sends the thread on to finishReport(),
// which writes the log as ordinary code on a stack of its own.
OSContext crashed;
const char* kind="";
alignas(16) unsigned char reportStack[0x4000];
bool readable(std::uint32_t at){return at>=0x10000000U&&at<0x50000000U;} // the program's data and heap
[[noreturn]] void finishReport() {
    const auto base=reinterpret_cast<std::uint32_t>(&ffseraphCodeStart),end=reinterpret_cast<std::uint32_t>(&ffseraphCodeEnd);
    const std::uint32_t pc=crashed.srr0,sp=crashed.gpr[1];
    const auto address=[&](const char* name,std::uint32_t value){
        const bool own=value>=base&&value<end;
        put(name);if(own)put("+");field("",own?value-base:value,8);
    };
    put("\nCrash: ");put(kind);
    field("\n  module base ",base,8);
    address("\n  pc ",pc);address(" lr ",crashed.lr);
    field(" sp ",sp,8);field(" fault address ",crashed.dar,8);field(" status ",crashed.dsisr,8);
    for(int i=0;i<32;++i){if(i%8==0)put("\n ");char name[8]={' ','r',char(i<10?'0'+i:'0'+i/10),char(i<10?' ':'0'+i%10),' ',0};field(name,crashed.gpr[i],8);}
    put("\n  return addresses on the stack (module offsets):");
    // Every PowerPC frame starts with the caller's stack pointer; the return
    // address is in the word after it.
    int found=0;
    for(std::uint32_t frame=sp;found<24&&readable(frame)&&!(frame&3);){
        const auto* words=reinterpret_cast<const volatile std::uint32_t*>(frame);
        const std::uint32_t caller=words[0],back=words[1];
        if(back>=base&&back<end){field(" +",back-base,8);++found;}
        if(caller<=frame)break;
        frame=caller;
    }
    if(!found)put(" none");
    put("\n  Match these with the symbols-Wii-U artifact of this build.\n");
    fsync(stderr->_file);
    // Back to the Wii U Menu.
    _Exit(1);
}
BOOL caught(OSContext* context,const char* what) {
    if(reporting.exchange(true))return FALSE;
    crashed=*context;kind=what;
    context->srr0=reinterpret_cast<std::uint32_t>(&finishReport);
    context->gpr[1]=reinterpret_cast<std::uint32_t>(reportStack+sizeof reportStack-64);
    return TRUE;
}
}
void installConsoleCrashReport(const char*) {
    OSSetExceptionCallbackEx(OS_EXCEPTION_MODE_GLOBAL_ALL_CORES,OS_EXCEPTION_TYPE_DSI,[](OSContext* c)->BOOL{return caught(c,"invalid memory access");});
    OSSetExceptionCallbackEx(OS_EXCEPTION_MODE_GLOBAL_ALL_CORES,OS_EXCEPTION_TYPE_ISI,[](OSContext* c)->BOOL{return caught(c,"invalid code address");});
    OSSetExceptionCallbackEx(OS_EXCEPTION_MODE_GLOBAL_ALL_CORES,OS_EXCEPTION_TYPE_PROGRAM,[](OSContext* c)->BOOL{return caught(c,"illegal instruction");});
#ifdef SERAPH_CRASH_REPORT_TEST
    *reinterpret_cast<volatile int*>(std::uintptr_t(0x10))=1; // a build that only tests the report
#endif
}
void installConsoleCrashReportOnThread(){}
#elif defined(__PS3__)
namespace {
// The system's debugging library calls this on a thread of its own. Not every
// firmware has it switched on; without it there is no report.
void report(u64 cause,sys_ppu_thread_t thread,u64 faultAddress) {
    if(reporting.exchange(true))return;
    sys_dbg_ppu_thread_context_t context{};
    put("\nCrash: exception ");field("",cause,16);
    if(sysDbgReadPPUThreadContext(thread,&context)==0){
        // The program always starts at the same address: no module base.
        field("\n  pc ",context.pc,8);field(" lr ",context.lr,8);
        field(" sp ",context.gpr[1],16);field(" fault address ",faultAddress,16);
        for(int i=0;i<32;++i){if(i%4==0)put("\n ");char name[8]={' ','r',char(i<10?'0'+i:'0'+i/10),char(i<10?' ':'0'+i%10),' ',0};field(name,context.gpr[i],16);}
        fsync(stderr->_file);
        put("\n  return addresses on the stack:");
        // Every frame starts with the caller's stack pointer, and the caller's
        // frame keeps the return address 16 bytes in.
        int found=0;
        for(std::uint64_t frame=context.gpr[1];found<24&&!(frame&7)&&frame>=0x10000&&frame<0xf0000000U;++found){
            const auto caller=*reinterpret_cast<const volatile std::uint64_t*>(frame);
            if(caller<=frame||caller-frame>0x400000||(caller&7))break;
            field(" ",*reinterpret_cast<const volatile std::uint64_t*>(caller+16),8);
            frame=caller;
        }
        if(!found)put(" none");
    }else put("; its registers are not available");
    put("\n  Match these with the symbols-PS3 artifact of this build.\n");
    fsync(stderr->_file);
    sysProcessExit(1);
}
}
void installConsoleCrashReport(const char*) {
    if(sysModuleLoad(SYSMODULE_LV2DBG)==0&&sysDbgInitializePPUExceptionHandler(100)==0)
        sysDbgRegisterPPUExceptionHandler(reinterpret_cast<dbg_exception_handler_t>(__get_opd32(report)),0);
#ifdef SERAPH_CRASH_REPORT_TEST
    *reinterpret_cast<volatile int*>(std::uintptr_t(0x10))=1; // a build that only tests the report
#endif
}
void installConsoleCrashReportOnThread(){}
#elif defined(__PS4__)
namespace {
// The system's signal numbers; the SDK's musl headers number SIGBUS 7.
constexpr int illegalInstruction=4,arithmetic=8,busError=10,segmentFault=11;
// The registers in the handler's context, as 64-bit words: the FreeBSD amd64
// mcontext, which the system puts 0x40 bytes into its ucontext.
// MEDIUM: the layout is the one emulators and homebrew use; no console run yet.
enum Word {rdi=9,rsi,rdx,rcx,r8,r9,rax,rbx,rbp,r10,r11,r12,r13,r14,r15,trap,faultAddress,flags_,errorCode,rip,cs_,rflags,rsp};
void report(int signal,void* context) {
    // Returning runs the failed instruction again: with the handlers gone
    // the system ends the program and shows its own error.
    const auto finish=[]{for(int s:{illegalInstruction,arithmetic,busError,segmentFault})sceKernelRemoveExceptionHandler(s);};
    if(reporting.exchange(true)){finish();return;}
    const auto* words=static_cast<const std::uint64_t*>(context);
    const auto base=reinterpret_cast<std::uint64_t>(__text_start);
    std::uint64_t codeEnd=reinterpret_cast<std::uint64_t>(__eh_frame_start);
    sceKernelLseek(logFile,0,2); // the end: the log's own stream has written since
    put("\nCrash: ");
    put(signal==segmentFault?"invalid memory access":signal==busError?"bus error":signal==illegalInstruction?"illegal instruction":
        signal==arithmetic?"arithmetic exception":"exception");
    field("\n  module base ",base,16);
    const std::uint64_t pc=words[rip],sp=words[rsp];
    const bool own=pc>=base&&pc<codeEnd;
    field(own?"\n  pc +":"\n  pc (outside the program) ",own?pc-base:pc,own?8:16);
    field(" sp ",sp,16);field(" fault address ",words[faultAddress],16);
    field(" trap ",words[trap]&0xffffffffULL,4);field(" error ",words[errorCode],4);
    static constexpr struct {const char* name;Word word;} registers[]{{" rax ",rax},{" rbx ",rbx},{" rcx ",rcx},{" rdx ",rdx},{" rsi ",rsi},{" rdi ",rdi},
        {" rbp ",rbp},{" r8  ",r8},{" r9  ",r9},{" r10 ",r10},{" r11 ",r11},{" r12 ",r12},{" r13 ",r13},{" r14 ",r14},{" r15 ",r15}};
    int column=0;
    for(const auto& r:registers){if(column++%4==0)put("\n ");field(r.name,words[r.word],16);}
    // The mappings that hold the code and this thread's stack.
    OrbisKernelVirtualQueryInfo code{},stack{};
    if(sceKernelVirtualQuery(__text_start,0,&code,sizeof code)==0&&reinterpret_cast<std::uint64_t>(code.unk02)>base)
        codeEnd=reinterpret_cast<std::uint64_t>(code.unk02);
    put("\n  return addresses on the stack (module offsets):");
    if(sceKernelVirtualQuery(reinterpret_cast<const void*>(sp),0,&stack,sizeof stack)==0){
        const auto top=reinterpret_cast<std::uint64_t>(stack.unk02);
        const std::uint64_t end=std::min<std::uint64_t>(top,sp+0x2000);
        int found=0;
        for(std::uint64_t at=sp&~7ULL;at+8<=end&&found<24;at+=8){
            const auto word=*reinterpret_cast<const volatile std::uint64_t*>(at);
            if(word>=base&&word<codeEnd){field(" +",word-base,8);++found;}
        }
        if(!found)put(" none");
    }else put(" stack unreadable");
    put("\n  Match these with the symbols-PS4 artifact of this build.\n");
    finish();
}
}
void installConsoleCrashReport(const char* log) {
    // Without a descriptor there is nowhere to write: leave the system's own handling.
    logFile=sceKernelOpen(log,1 /* write only */,0);
    if(logFile<0)return;
    for(int signal:{illegalInstruction,arithmetic,busError,segmentFault})sceKernelInstallExceptionHandler(signal,report);
#ifdef SERAPH_CRASH_REPORT_TEST
    *reinterpret_cast<volatile int*>(std::uintptr_t(0x10))=1; // a build that only tests the report
#endif
}
void installConsoleCrashReportOnThread(){}
#else
void installConsoleCrashReport(const char*){}
void installConsoleCrashReportOnThread(){}
#endif
}
