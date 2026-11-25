#ifndef CD_FMT_H_
#define CD_FMT_H_

/* both have snprintf semantics with non standard format strings:
 * writes at most size - 1 chars plus a \0 (when size > 0),
 * returns the length the full output would have (excluding the \0).
 * buf may be 0 when size is 0 (length query). */
usize cd_fmt_vsnprintf(char* buf, usize size, const char* fmt, va_list ap);
usize cd_fmt_snprintf(char* buf, usize size, const char* fmt, ...);

#endif /* CD_FMT_H_ */
