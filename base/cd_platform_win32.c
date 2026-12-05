#if defined(CD_PLATFORM_WINDOWS)
/* We're doing arithmetic with fractional numbers, if we don't export this
 * symbol the linker starts screaming at us. */
int _fltused;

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

#define STD_OUTPUT_HANDLE ((u32)-11)
#define STD_ERROR_HANDLE  ((u32)-12)

/* Console attribute bits */
#define FOREGROUND_BLUE  (0x0001)
#define FOREGROUND_GREEN (0x0002)
#define FOREGROUND_RED   (0x0004)

#define FOREGROUND_INTENSITY (0x0008)

#define BACKGROUND_RED   (0x0040)

/* TODO: switch to vectors? */
typedef struct cd_win32_console_screen_buffer_info_s {
    i16 width;
    i16 height;
    i16 cursor_x;
    i16 cursor_y;
    u16 attributes;
    i16 left;
    i16 top;
    i16 right;
    i16 bottom;
    i16 max_size_x;
    i16 max_size_y;
} cd_win32_console_screen_buffer_info_t;

void* WINAPI GetStdHandle(u32 std_handle);
i32 WINAPI WriteFile(void* file, const void* buffer, u32 bytes_to_write,
                     u32* bytes_written, void* overlapped);
i32 WINAPI GetConsoleScreenBufferInfo(void* console_output,
                     cd_win32_console_screen_buffer_info_t* info);
i32 WINAPI SetConsoleTextAttribute(void* console_output, u16 attributes);

#define MEM_COMMIT  ((u32)0x01000)
#define MEM_RESERVE ((u32)0x02000)
#define MEM_RELEASE ((u32)0x08000)

#define PAGE_NOACCESS  ((u32)0x01)
#define PAGE_READWRITE ((u32)0x04)

void* WINAPI VirtualAlloc(void* address, usize size, u32 allocation_type,
                          u32 protect);
i32 WINAPI VirtualFree(void* address, usize size, u32 free_type);

static void* cd_platform_map_memory(usize size) {
    return VirtualAlloc(0, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
}

static void cd_platform_unmap_memory(void* ptr, usize size) {
    CD_UNUSED(size);
    VirtualFree(ptr, 0, MEM_RELEASE);
}

static void* cd_platform_map_memory_aligned(usize size, usize alignment) {
    u8* probe = (u8*)VirtualAlloc(0, size + alignment, MEM_RESERVE,
            PAGE_NOACCESS);
    u8* aligned;
    void* result;

    if (!probe)
        return 0;

    aligned = (u8*)CD_ALIGN_UP(probe, alignment);
    VirtualFree(probe, 0, MEM_RELEASE);

    /* Fails if another thread took the range in between, retry */
    result = VirtualAlloc(aligned, size, MEM_COMMIT | MEM_RESERVE,
            PAGE_READWRITE);

    return result;
}

#endif /* CD_PLATFORM_WINDOWS */
