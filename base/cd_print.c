#include "cd_print.h"

/* Adds the bytes written by 'call' to 'total', or returns its negative error
 * from the caller. */
#define CD_PRINT_ACCUMULATE(total, call)                                       \
    do {                                                                       \
        ssize cd_print_n = (call);                                             \
        if (cd_print_n < 0)                                                    \
            return cd_print_n;                                                 \
        (total) += cd_print_n;                                                 \
    } while (0)

/* Iron this out before putting it in platform. Think and research about streams
 * more. They can be more than STDOUT/$CONOUT */
#if defined(CD_PLATFORM_LINUX)

static const char* const g_cd_print_ansi_colors[CD_PRINT_COLOR_COUNT] = {
    [CD_PRINT_COLOR_DEFAULT] = "\033[0m",
    [CD_PRINT_COLOR_BRIGHT_RED] = "\033[1;31m",
    [CD_PRINT_COLOR_BRIGHT_YELLOW] = "\033[1;33m",
    [CD_PRINT_COLOR_BRIGHT_GREEN] = "\033[1;32m",
    [CD_PRINT_COLOR_BRIGHT_BLUE] = "\033[1;34m",
    [CD_PRINT_COLOR_BRIGHT_MAGENTA] = "\033[1;35m",
    [CD_PRINT_COLOR_WHITE_ON_RED] = "\033[0;41m"};

/* Keeps writing until everything is out. Returns count, or a negative CD_ERR_*
 * on failure. */
static ssize cd_print_write_all(cd_print_stream_t stream, const void* buf,
                                usize count) {
    const u8* bytes = (const u8*)buf;
    i32 fd = (i32)stream;
    usize written = 0;

    if (!buf)
        return 0;

    while (written < count) {
        ssize result = write(fd, bytes + written, count - written);
        if (result < 0) {
            if (errno == CD_ERR_INTR)
                continue; /* interrupted by a signal, retry */
            return -(ssize)errno;
        }
        if (result == 0)
            return -CD_ERR_IO; /* no progress, don't spin forever */
        written += (usize)result;
    }

    return (ssize)written;
}

ssize cd_print_set_color(cd_print_stream_t stream, cd_print_color_t color) {
    ssize result = cd_print_cstr(stream, g_cd_print_ansi_colors[color]);
    return (result < 0) ? result : 0;
}

#elif defined(CD_PLATFORM_WINDOWS)

/* Attributes for SetConsoleTextAttribute */
static const u16 g_cd_print_win_attributes[CD_PRINT_COLOR_COUNT] = {
    [CD_PRINT_COLOR_DEFAULT] = 0, /* never used, the attributes the console had
                                     originally are restored instead */
    [CD_PRINT_COLOR_BRIGHT_RED] = FOREGROUND_INTENSITY | FOREGROUND_RED,
    [CD_PRINT_COLOR_BRIGHT_YELLOW] =
        FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN,
    [CD_PRINT_COLOR_BRIGHT_GREEN] = FOREGROUND_INTENSITY | FOREGROUND_GREEN,
    [CD_PRINT_COLOR_BRIGHT_BLUE] = FOREGROUND_INTENSITY | FOREGROUND_BLUE,
    [CD_PRINT_COLOR_BRIGHT_MAGENTA] =
        FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_BLUE,
    [CD_PRINT_COLOR_WHITE_ON_RED] = FOREGROUND_INTENSITY | FOREGROUND_RED |
                                    FOREGROUND_GREEN | FOREGROUND_BLUE |
                                    BACKGROUND_RED};

enum {
    CD_PRINT_WIN_UNKNOWN = 0,
    CD_PRINT_WIN_CONSOLE,
    CD_PRINT_WIN_NOT_CONSOLE /* redirected to a file or a pipe,
                                SetConsoleTextAttribute would fail */
};

static i32 g_cd_print_win_state[CD_PRINT_STREAM_COUNT];
static u16 g_cd_print_win_default_attributes[CD_PRINT_STREAM_COUNT];

/* Returns 0 if the process has no such standard handle (e.g. GUI app without a
 * console) */
static void* cd_print_win_handle(cd_print_stream_t stream) {
    void* handle =
        GetStdHandle((stream == CD_PRINT_STREAM_STDERR) ? STD_ERROR_HANDLE
                                                        : STD_OUTPUT_HANDLE);
    if (handle == (void*)(sptr)-1)
        return 0;
    return handle;
}

/* Keeps writing until everything is out. Returns count, or a negative CD_ERR_*
 * on failure. */
static ssize cd_print_write_all(cd_print_stream_t stream, const void* buf,
                                usize count) {
    const u8* bytes = (const u8*)buf;
    usize written = 0;
    void* handle;

    if (!buf)
        return 0;

    handle = cd_print_win_handle(stream);
    if (!handle)
        return -CD_ERR_IO;

    static const u32 WRITE_CHUNK_MAX = CD_KILOBYTES(4);
    while (written < count) {
        usize remaining = count - written;
        u32 chunk =
            (remaining > WRITE_CHUNK_MAX) ? WRITE_CHUNK_MAX : (u32)remaining;
        u32 chunk_written = 0;

        if (!WriteFile(handle, bytes + written, chunk, (u32*)&chunk_written,
                       0))
            return -CD_ERR_IO;
        if (chunk_written == 0)
            return -CD_ERR_IO; /* no progress, don't spin forever */
        written += chunk_written;
    }

    return (ssize)written;
}

ssize cd_print_set_color(cd_print_stream_t stream, cd_print_color_t color) {
    void* handle = cd_print_win_handle(stream);
    u16 attributes;

    if (!handle)
        return 0;

    /* First use: find out if it's a console and remember what its colors were
     */
    if (g_cd_print_win_state[stream] == CD_PRINT_WIN_UNKNOWN) {
        cd_win32_console_screen_buffer_info_t info;
        if (GetConsoleScreenBufferInfo(handle, &info)) {
            g_cd_print_win_default_attributes[stream] = info.attributes;
            g_cd_print_win_state[stream] = CD_PRINT_WIN_CONSOLE;
        } else {
            g_cd_print_win_state[stream] = CD_PRINT_WIN_NOT_CONSOLE;
        }
    }
    if (g_cd_print_win_state[stream] != CD_PRINT_WIN_CONSOLE)
        return 0;

    attributes = (color == CD_PRINT_COLOR_DEFAULT)
                     ? g_cd_print_win_default_attributes[stream]
                     : g_cd_print_win_attributes[color];
    SetConsoleTextAttribute(handle,
                            attributes); /* cosmetic only, failing to color
                                            isn't worth failing the print */
    return 0;
}

#else
#error "Unsupported platform"
#endif

ssize cd_print_cstr(cd_print_stream_t stream, const char* cstr) {
    return cd_print_write_all(stream, cstr, cd_cstring_strlen(cstr));
}

ssize cd_print_str(cd_print_stream_t stream, cd_string8_t str) {
    return cd_print_write_all(stream, str.data, str.size);
}

ssize cd_print_reset_color(cd_print_stream_t stream) {
    return cd_print_set_color(stream, CD_PRINT_COLOR_DEFAULT);
}

ssize cd_print_cstrln(cd_print_stream_t stream, const char* cstr) {
    ssize total = 0;

    CD_PRINT_ACCUMULATE(total, cd_print_cstr(stream, cstr));
    CD_PRINT_ACCUMULATE(total, cd_print_cstr(stream, "\n"));
    return total;
}

ssize cd_print_strln(cd_print_stream_t stream, cd_string8_t str) {
    ssize total = 0;

    CD_PRINT_ACCUMULATE(total, cd_print_str(stream, str));
    CD_PRINT_ACCUMULATE(total, cd_print_cstr(stream, "\n"));
    return total;
}

/* TODO: Use scratch instead of heap alloc */
/* Caller frees the buffer given as argument */
static i32 cd_print_vf_common(const char* fmt, va_list ap, char** buffer_out,
                              usize* length_out) {
    va_list ap_copy;
    usize length;
    char* buffer;

    va_copy(ap_copy, ap);
    length = cd_fmt_vsnprintf(0, 0, fmt, ap_copy);
    va_end(ap_copy);

    /* TODO: Use scratch instead of heap alloc */
    /* Leave room for the null terminator and newline. */
    buffer = (char*)cd_heap_thread_alloc(length + 2);
    if (!buffer)
        return -CD_ERR_NOMEM;

    cd_fmt_vsnprintf(buffer, length + 1, fmt, ap);

    *buffer_out = buffer;
    *length_out = length;
    return 0;
}

ssize cd_print_vf(cd_print_stream_t stream, const char* fmt, va_list ap) {
    char* buffer;
    usize length;
    ssize result;

    if (cd_print_vf_common(fmt, ap, &buffer, &length) < 0)
        return -CD_ERR_NOMEM;

    result = cd_print_write_all(stream, buffer, length);
    cd_heap_thread_free(buffer);
    return result;
}

ssize cd_print_vfln(cd_print_stream_t stream, const char* fmt, va_list ap) {
    char* buffer;
    usize length;
    ssize result;

    if (cd_print_vf_common(fmt, ap, &buffer, &length) < 0)
        return -CD_ERR_NOMEM;

    buffer[length++] = '\n';
    result = cd_print_write_all(stream, buffer, length);
    cd_heap_thread_free(buffer);
    return result;
}

ssize cd_print_f(cd_print_stream_t stream, const char* fmt, ...) {
    va_list ap;
    ssize result;

    va_start(ap, fmt);
    result = cd_print_vf(stream, fmt, ap);
    va_end(ap);
    return result;
}

ssize cd_print_fln(cd_print_stream_t stream, const char* fmt, ...) {
    va_list ap;
    ssize result;

    va_start(ap, fmt);
    result = cd_print_vfln(stream, fmt, ap);
    va_end(ap);
    return result;
}
#undef CD_PRINT_ACCUMULATE
