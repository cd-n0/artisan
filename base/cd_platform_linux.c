#if defined(CD_PLATFORM_LINUX)
#if defined(CD_RUNTIME_STDLIB)
#include <errno.h>
#include <sys/mman.h>
#include <unistd.h>
#else /* !CD_RUNTIME_STDLIB */
/*
 * From syscall(2):
 * The first table lists the instruction used to transition to kernel mode
 * (which might not be the fastest or best way to transition to the kernel, so
 * you might have to refer  to  vdso(7)),  the register  used  to  indicate  the
 * system call number, the register(s) used to return the system call result,
 * and the register used to signal an error. Arch/ABI    Instruction System  Ret
 * Ret  Error    Notes call #  val  val2
 *   ───────────────────────────────────────────────────────────────────
 *   x86-64      syscall               eax     rax  rdx  -        5
 *   x32         syscall               eax     rax  rdx  -        5
 *   xtensa      syscall               a2      a2   -    -
 *
 * The second table shows the registers used to pass the system call arguments.
 *   Arch/ABI      arg1  arg2  arg3  arg4  arg5  arg6  arg7  Notes
 *   ──────────────────────────────────────────────────────────────
 *   x86-64        rdi   rsi   rdx   r10   r8    r9    -
 *   x32           rdi   rsi   rdx   r10   r8    r9    -
 *   xtensa        a6    a3    a4    a5    a8    a9    -
 */
/* TODO: syscall(2) has these as long, see if they're fixed length or platform
 * dependent */
/* TODO: I never did one but think of an inline assembler macro, idk how it
 * would work or if it's even possible since MSVC has more of an expression
 * based inline assembler */
#if defined(CD_ARCHITECTURE_AMD64)
long syscall0(long number) {
    long res;
    __asm__ __volatile__("syscall"
                         : "=a"(res)
                         : "0"(number)
                         : "rcx", "r11", "memory");
    return res;
}

long syscall1(long number, long arg1) {
    long res;
    __asm__ __volatile__("syscall"
                         : "=a"(res)
                         : "0"(number), "D"(arg1)
                         : "rcx", "r11", "memory");
    return res;
}

long syscall2(long number, long arg1, long arg2) {
    long res;
    __asm__ __volatile__("syscall"
                         : "=a"(res)
                         : "0"(number), "D"(arg1), "S"(arg2)
                         : "rcx", "r11", "memory");
    return res;
}

long syscall3(long number, long arg1, long arg2, long arg3) {
    long res;
    __asm__ __volatile__("syscall"
                         : "=a"(res)
                         : "0"(number), "D"(arg1), "S"(arg2), "d"(arg3)
                         : "rcx", "r11", "memory");
    return res;
}

long syscall4(long number, long arg1, long arg2, long arg3, long arg4) {
    long res;
    register long r10 __asm__("r10") = arg4;
    __asm__ __volatile__("syscall"
                         : "=a"(res)
                         : "0"(number), "D"(arg1), "S"(arg2), "d"(arg3),
                           "r"(r10)
                         : "rcx", "r11", "memory");
    return res;
}

long syscall5(long number, long arg1, long arg2, long arg3, long arg4,
              long arg5) {
    long res;
    register long r10 __asm__("r10") = arg4;
    register long r8 __asm__("r8") = arg5;
    __asm__ __volatile__("syscall"
                         : "=a"(res)
                         : "0"(number), "D"(arg1), "S"(arg2), "d"(arg3),
                           "r"(r10), "r"(r8)
                         : "rcx", "r11", "memory");
    return res;
}

long syscall6(long number, long arg1, long arg2, long arg3, long arg4,
              long arg5, long arg6) {
    long res;
    register long r10 __asm__("r10") = arg4;
    register long r8 __asm__("r8") = arg5;
    register long r9 __asm__("r9") = arg6;
    __asm__ __volatile__("syscall"
                         : "=a"(res)
                         : "0"(number), "D"(arg1), "S"(arg2), "d"(arg3),
                           "r"(r10), "r"(r8), "r"(r9)
                         : "rcx", "r11", "memory");
    return res;
}

#define CD_SYS_write 1
#define CD_SYS_mmap 9
#define CD_SYS_munmap 11
#define CD_SYS_exit 60

#else
#error "Architecture not supported"
#endif

ssize write(i32 fd, const void* buf, usize count) {
    long res = syscall3(CD_SYS_write, fd, (long)buf, (long)count);
    if (res < 0 && res >= -4095) {
        errno = (int)-res;
        return -1;
    }
    return (ssize)res;
}

#define PROT_READ 0x1
#define PROT_WRITE 0x2
#define MAP_PRIVATE 0x02
#define MAP_ANONYMOUS 0x20
#define MAP_ANON MAP_ANONYMOUS
#define MAP_FAILED ((void*)-1)

void* mmap(void* addr, usize length, int prot, int flags, int fd, sptr offset) {
    long res = syscall6(CD_SYS_mmap, (long)(uptr)addr, (long)length, (long)prot,
                        (long)flags, (long)fd, (long)offset);

    if (res < 0 && res >= -4095) {
        errno = (int)-res;
        return MAP_FAILED;
    }

    return (void*)(uptr)res;
}

int munmap(void* addr, usize length) {
    long res = syscall2(CD_SYS_munmap, (long)(uptr)addr, (long)length);

    if (res < 0 && res >= -4095) {
        errno = (int)-res;
        return -1;
    }

    return (int)res; /* 0 on success */
}

void exit(int code) {
    syscall1(CD_SYS_exit, code);
    /* TODO: change with unreachable macro */
    for (;;) {
    }
}
#endif /* CD_RUNTIME_STDLIB */

static void* cd_platform_map_memory(usize size) {
    void* p = mmap(0, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS,
                   -1, 0);
    return (p == MAP_FAILED) ? 0 : p;
}

static void cd_platform_unmap_memory(void* ptr, usize size) {
    munmap(ptr, size);
}

static void* cd_platform_map_memory_aligned(usize size, usize alignment) {
    usize total = size + alignment;
    u8* base = (u8*)cd_platform_map_memory(total);
    u8* aligned;
    usize head;
    usize tail;

    if (!base)
        return 0;

    aligned = (u8*)CD_ALIGN_UP(base, alignment);
    head = (usize)(aligned - base);
    tail = total - head - size;

    if (head)
        cd_platform_unmap_memory(base, head);
    if (tail)
        cd_platform_unmap_memory(aligned + size, tail);
    return aligned;
}

#endif /* CD_PLATFORM_LINUX */
