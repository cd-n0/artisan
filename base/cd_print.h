#ifndef CD_PRINT_H_
#define CD_PRINT_H_

/* Windows gets the handle with GetStdHandle inside the platform abstraction */
typedef enum cd_print_stream_e {
    CD_PRINT_STREAM_STDIN = 0,
    CD_PRINT_STREAM_STDOUT,
    CD_PRINT_STREAM_STDERR,
    CD_PRINT_STREAM_COUNT
} cd_print_stream_t;

typedef enum cd_print_color_e {
    CD_PRINT_COLOR_DEFAULT = 0,
    CD_PRINT_COLOR_BRIGHT_RED,
    CD_PRINT_COLOR_BRIGHT_YELLOW,
    CD_PRINT_COLOR_BRIGHT_GREEN,
    CD_PRINT_COLOR_BRIGHT_BLUE,
    CD_PRINT_COLOR_BRIGHT_MAGENTA,
    CD_PRINT_COLOR_WHITE_ON_RED,
    CD_PRINT_COLOR_COUNT
} cd_print_color_t;

/* All print functions return the bytes written, or a negative CD_ERR_* on
 * failure. The 'ln' variants append a '\n'. The 'f' variants format with
 * cd_fmt_vsnprintf. */
ssize cd_print_cstr(cd_print_stream_t stream, const char* cstr);
ssize cd_print_cstrln(cd_print_stream_t stream, const char* cstr);
ssize cd_print_str(cd_print_stream_t stream, cd_string8_t str);
ssize cd_print_strln(cd_print_stream_t stream, cd_string8_t str);
ssize cd_print_vf(cd_print_stream_t stream, const char* fmt, va_list ap);
ssize cd_print_vfln(cd_print_stream_t stream, const char* fmt, va_list ap);
ssize cd_print_f(cd_print_stream_t stream, const char* fmt, ...);
ssize cd_print_fln(cd_print_stream_t stream, const char* fmt, ...);

/* Both return 0 on success (also when the stream isn't a console and there's
 * nothing to color), or a negative CD_ERR_* */
ssize cd_print_set_color(cd_print_stream_t stream, cd_print_color_t color);
ssize cd_print_reset_color(cd_print_stream_t stream);

#endif /* CD_PRINT_H_ */
