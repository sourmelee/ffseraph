#pragma once
// A short crash report in ffseraph.log on New 3DS, Switch, Wii U, PS3 and PS4: what failed,
// the registers and the return addresses found on the stack. The program
// with symbols (Actions artifact symbols-<platform>) turns the addresses
// into functions: addr2line -f -C -e FFSeraph-<version>-<platform>.elf ADDRESS.
namespace seraph {
// Call once early on the main thread, after the log is open. The PS4 writes
// through a descriptor of its own for `log`; the others use stderr's.
void installConsoleCrashReport(const char* log);
// Called for each new thread (console_threads.cpp).
void installConsoleCrashReportOnThread();
}
