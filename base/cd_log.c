#include "cd_log.h"

/* TODO: File output */

static const cd_print_color_t g_cd_log_level_colors[CD_LOG_LEVEL_COUNT] = {
    [CD_LOG_LEVEL_FATAL] = CD_PRINT_COLOR_WHITE_ON_RED,
    [CD_LOG_LEVEL_ERROR] = CD_PRINT_COLOR_BRIGHT_RED,
    [CD_LOG_LEVEL_WARNING] = CD_PRINT_COLOR_BRIGHT_YELLOW,
    [CD_LOG_LEVEL_INFO] = CD_PRINT_COLOR_BRIGHT_GREEN,
    [CD_LOG_LEVEL_DEBUG] = CD_PRINT_COLOR_BRIGHT_BLUE,
    [CD_LOG_LEVEL_TRACE] = CD_PRINT_COLOR_BRIGHT_MAGENTA};

static const char* const g_cd_log_level_prefixes[CD_LOG_LEVEL_COUNT] = {
    [CD_LOG_LEVEL_FATAL] = "[FATAL]:  ",   [CD_LOG_LEVEL_ERROR] = "[ERROR]:  ",
    [CD_LOG_LEVEL_WARNING] = "[WARNING]:", [CD_LOG_LEVEL_INFO] = "[INFO]:   ",
    [CD_LOG_LEVEL_DEBUG] = "[DEBUG]:  ",   [CD_LOG_LEVEL_TRACE] = "[TRACE]:  "};

/* It's not thread safe bla bla bla, I know and I don't care how many times are
 * you setting the log level at runtime chill out */
static cd_log_level_t g_cd_log_ignore_level_above =
#ifndef NDEBUG
    CD_LOG_LEVEL_TRACE;
#else
    CD_LOG_LEVEL_INFO;
#endif

void cd_log_set_level(cd_log_level_t log_level) {
    g_cd_log_ignore_level_above = log_level;
}

/* Adds the bytes written by 'call' to 'total', or returns its negative error
 * from the caller. */
#define CD_LOG_ACCUMULATE(total, call)                                         \
    do {                                                                       \
        ssize cd_log_n = (call);                                               \
        if (cd_log_n < 0)                                                      \
            return cd_log_n;                                                   \
        (total) += cd_log_n;                                                   \
    } while (0)

/* Fatal, error and warning go to stderr, the rest to stdout */
static cd_print_stream_t cd_log_stream_for_level(cd_log_level_t level) {
    return (level <= CD_LOG_LEVEL_WARNING) ? CD_PRINT_STREAM_STDERR
                                           : CD_PRINT_STREAM_STDOUT;
}

/* Prints the colored prefix, the color is always reset even if printing the
 * prefix failed */
static ssize cd_log_print_prefix(cd_print_stream_t stream,
                                 cd_log_level_t level) {
    ssize result = cd_print_set_color(stream, g_cd_log_level_colors[level]);
    ssize written;
    ssize reset;

    if (result < 0)
        return result;

    written = cd_print_cstr(stream, g_cd_log_level_prefixes[level]);
    reset = cd_print_reset_color(stream);
    if (written < 0)
        return written;
    if (reset < 0)
        return reset;
    return written;
}

ssize cd_log(cd_log_level_t level, cd_string8_t message) {
    if (level > g_cd_log_ignore_level_above)
        return 0;
    cd_print_stream_t stream = cd_log_stream_for_level(level);
    ssize total = 0;

    CD_LOG_ACCUMULATE(total, cd_log_print_prefix(stream, level));
    CD_LOG_ACCUMULATE(total, cd_print_str(stream, message));
    return total;
}

ssize cd_logln(cd_log_level_t level, cd_string8_t message) {
    if (level > g_cd_log_ignore_level_above)
        return 0;
    cd_print_stream_t stream = cd_log_stream_for_level(level);
    ssize total = 0;

    CD_LOG_ACCUMULATE(total, cd_log_print_prefix(stream, level));
    CD_LOG_ACCUMULATE(total, cd_print_strln(stream, message));
    return total;
}

ssize cd_vlogf(cd_log_level_t level, const char* fmt, va_list ap) {
    if (level > g_cd_log_ignore_level_above)
        return 0;
    cd_print_stream_t stream = cd_log_stream_for_level(level);
    ssize total = 0;

    CD_LOG_ACCUMULATE(total, cd_log_print_prefix(stream, level));
    CD_LOG_ACCUMULATE(total, cd_print_vf(stream, fmt, ap));
    return total;
}

ssize cd_vlogfln(cd_log_level_t level, const char* fmt, va_list ap) {
    if (level > g_cd_log_ignore_level_above)
        return 0;
    cd_print_stream_t stream = cd_log_stream_for_level(level);
    ssize total = 0;

    CD_LOG_ACCUMULATE(total, cd_log_print_prefix(stream, level));
    CD_LOG_ACCUMULATE(total, cd_print_vfln(stream, fmt, ap));
    return total;
}

ssize cd_logf(cd_log_level_t level, const char* fmt, ...) {
    va_list ap;
    ssize result;

    va_start(ap, fmt);
    result = cd_vlogf(level, fmt, ap);
    va_end(ap);
    return result;
}

ssize cd_logfln(cd_log_level_t level, const char* fmt, ...) {
    va_list ap;
    ssize result;

    va_start(ap, fmt);
    result = cd_vlogfln(level, fmt, ap);
    va_end(ap);
    return result;
}
#undef CD_LOG_ACCUMULATE
