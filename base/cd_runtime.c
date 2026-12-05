/* This entire thing is so tight knit with the platform itself, should probably
 * be a part of platform files but keep it here for now. */
/* TODO: set up TLS */
/* static CD_THREAD_LOCAL struct { */
static struct {
    cd_heap_t heap;
} g_cd_thread_context;

static struct {
    usize page_size;
} g_platform_info;

#ifndef CD_RUNTIME_STDLIB
int errno; /* I hate this guy */

#if defined(CD_PLATFORM_LINUX)
#if defined(CD_ARCHITECTURE_AMD64)

#define AT_NULL 0
#define AT_PAGESZ 6

CD_NORETURN void exit(int status);

/* I had no idea this is how it works until now
 * https://refspecs.linuxbase.org/elf/x86_64-abi-0.99.pdf section 3.4.3 */
typedef struct auxv_entry_s {
    int type;
    union {
        long value;
        void* pointer;
        /* Procedures aren't used for anything + I would prefer reading them as
         * pointers and cast them manually anyway */
    } as;
} auxv_entry_t;

CD_NORETURN void cd_start(long argc, char** argv) {
    char** envp = argv + argc + 1; /* +1 to skip argv's terminating NULL */
    while (*envp != 0) {           /* Ignore envp for now, hate this guy too */
        ++envp;
    }

    const auxv_entry_t* auxv = (void*)(envp + 1);

    for (; auxv->type != AT_NULL; ++auxv) {
        if (auxv->type == AT_PAGESZ) {
            g_platform_info.page_size = (usize)auxv->as.value;
            break;
        }
    }

    /* Inline asm to support both main(void) and main(int argc, char **argv) */
    int return_code;
    __asm__ __volatile__("call main"
                         : "=a"(return_code)
                         : "D"(argc), "S"(argv)
                         /* I don't really think I need all of this clobber
                            since it's the end of the program but w/e */
                         : "rcx", "rdx", "r8", "r9", "r10", "r11", "xmm0",
                           "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6",
                           "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12",
                           "xmm13", "xmm14", "xmm15", "memory", "cc");
    exit(return_code);
    CD_UNREACHABLE();
    cd_start(0, 0); /* Will never reach here, it's to shut up the compiler. */
}

/* https://refspecs.linuxbase.org/elf/x86_64-abi-0.99.pdf section 3.4 */
CD_NAKED CD_NORETURN void _start(void) {
    /* Why we 0 initialize rbp and align rsp is at the end of 3.4.1 */
    __asm__ __volatile__("xor %rbp, %rbp\n"    /* Set frame pointer to 0 */
                         "mov (%rsp), %rdi\n"  /* argc */
                         "lea 8(%rsp), %rsi\n" /* argv */
                         "and $-16, %rsp\n"    /* 16 byte align */
                         "call cd_start\n"
                         "ud2\n");
}
#else
#error                                                                         \
    "Architecture not supported for the platform, consider using C runtime of the platform."
#endif
#else
#error "Platform not supported, consider using C runtime of the platform."
#endif
/* temporary */
void cd_initialize(void) {}
#else /* CD_RUNTIME_STDLIB */
/* TODO: initialize function for builds with libc (Currently only pagesize) */
void cd_initialize(void) {
    if (0 == g_platform_info.page_size) {
        g_platform_info.page_size = 4096; // lol
    }
}
#endif
