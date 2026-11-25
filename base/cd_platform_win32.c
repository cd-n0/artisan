#if defined(CD_PLATFORM_WINDOWS)

#if defined(CD_RUNTIME_STDLIB)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else /* !CD_RUNTIME_STDLIB */
/* x64 has a single calling convention, only 32 bit x86 needs stdcall spelled
 * out */
#if defined(CD_ARCHITECTURE_X86)
#if defined(CD_COMPILER_MSVC)
#define WINAPI __stdcall
#elif defined(CD_COMPILER_GCC) || defined(CD_COMPILER_CLANG) ||                \
    defined(CD_COMPILER_TCC)
#define WINAPI __attribute__((stdcall))
#else
#error "Compiler not supported"
#endif
#else
#define WINAPI
#endif

/* (DWORD)-11 and (DWORD)-12 */
#define STD_OUTPUT_HANDLE ((u32) - 11)
#define STD_ERROR_HANDLE ((u32) - 12)

/* WriteFile takes a DWORD, write in chunks that always fit */
#define WRITE_CHUNK_MAX ((u32)0x40000000)

/* Console attribute bits */
#define FOREGROUND_BLUE (0x0001)
#define FOREGROUND_GREEN (0x0002)
#define FOREGROUND_RED (0x0004)
#define FOREGROUND_INTENSITY (0x0008)
#define BACKGROUND_RED (0x0040)

typedef struct _COORD {
    SHORT X;
    SHORT Y;
} COORD;

typedef struct _SMALL_RECT {
    SHORT Left;
    SHORT Top;
    SHORT Right;
    SHORT Bottom;
} SMALL_RECT;

typedef struct _CONSOLE_SCREEN_BUFFER_INFO {
    COORD dwSize;
    COORD dwCursorPosition;
    WORD wAttributes;
    SMALL_RECT srWindow;
    COORD dwMaximumWindowSize;
} CONSOLE_SCREEN_BUFFER_INFO;

void* WINAPI GetStdHandle(u32 std_handle);
i32 WINAPI WriteFile(void* file, const void* buffer, u32 bytes_to_write,
                     u32* bytes_written, void* overlapped);
i32 WINAPI GetConsoleScreenBufferInfo(void* console_output,
                                      CONSOLE_SCREEN_BUFFER_INFO* info);
i32 WINAPI SetConsoleTextAttribute(void* console_output, u16 attributes);

#define MEM_COMMIT ((u32)0x00001000)
#define MEM_RESERVE ((u32)0x00002000)
#define MEM_RELEASE ((u32)0x00008000)
#define PAGE_READWRITE ((u32)0x04)

void* WINAPI VirtualAlloc(void* address, usize size, u32 allocation_type,
                          u32 protect);
i32 WINAPI VirtualFree(void* address, usize size, u32 free_type);

#endif /* !CD_RUNTIME_STDLIB */

static void* cd_platform_map_memory(usize size) {
    return VirtualAlloc(0, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
}

static void cd_platform_unmap_memory(void* ptr, usize size) {
    (void)size;
    VirtualFree(ptr, 0, MEM_RELEASE);
}

#endif /* CD_PLATFORM_WINDOWS */
