#include <dlfcn.h>
#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>

static void show_map(const char *label, uintptr_t a) {
    Dl_info di;
    if (dladdr((void *)a, &di) && di.dli_fname)
        dprintf(2, "[CRASH] %s = %s +0x%lx (%s)\n", label, di.dli_fname,
                (unsigned long)(a - (uintptr_t)di.dli_fbase),
                di.dli_sname ? di.dli_sname : "?");
    char line[512];
    unsigned long lo, hi;
    FILE *f = fopen("/proc/self/maps", "r");
    if (!f) return;
    while (fgets(line, sizeof(line), f))
        if (sscanf(line, "%lx-%lx", &lo, &hi) == 2 && a >= lo && a < hi) {
            dprintf(2, "[CRASH] %s in: %s", label, line);
            break;
        }
    fclose(f);
}

static void on_crash(int sig, siginfo_t *si, void *ctx) {
    ucontext_t *u = ctx;
    unsigned long pc = u->uc_mcontext.arm_pc, lr = u->uc_mcontext.arm_lr;
    dprintf(2, "\n[CRASH] signal=%d code=%d addr=%p\n", sig, si->si_code, si->si_addr);
    dprintf(2, "[CRASH] pc=%08lx lr=%08lx sp=%08lx r0=%08lx cpsr=%08lx\n",
            pc, lr, (unsigned long)u->uc_mcontext.arm_sp,
            (unsigned long)u->uc_mcontext.arm_r0,
            (unsigned long)u->uc_mcontext.arm_cpsr);
    show_map("pc", pc);
    show_map("lr", lr);
    if (sig == SIGSYS) {
        dprintf(2, "[SIGSYS] syscall=%d\n", si->si_syscall);
        dprintf(2, "[SIGSYS] arch=0x%x\n", si->si_arch);
        dprintf(2, "[SIGSYS] call_addr=%p\n", si->si_call_addr);
    
        dprintf(2, "[SIGSYS] ARM r7=%08lx\n",
                (unsigned long)u->uc_mcontext.arm_r7);
    }
    _exit(128 + sig);
}

__attribute__((constructor)) static void install_crash_handler(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_crash;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    int sigs[] = { SIGSEGV, SIGBUS, SIGILL, SIGABRT, SIGSYS, SIGTRAP, SIGFPE };
    for (unsigned i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++)
        sigaction(sigs[i], &sa, NULL);
}
