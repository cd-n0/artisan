#ifndef CD_LOG_H_
#define CD_LOG_H_

#include "cd_print.h"

typedef enum cd_log_level_e {
    CD_LOG_LEVEL_FATAL = 0,
    CD_LOG_LEVEL_ERROR,
    CD_LOG_LEVEL_WARNING,
    CD_LOG_LEVEL_INFO,
    CD_LOG_LEVEL_DEBUG,
    CD_LOG_LEVEL_TRACE,
    CD_LOG_LEVEL_COUNT
} cd_log_level_t;

void cd_log_set_level(cd_log_level_t log_level);

ssize cd_log(cd_log_level_t level, cd_string8_t message);
ssize cd_logln(cd_log_level_t level, cd_string8_t message);
ssize cd_vlogf(cd_log_level_t level, const char* fmt, va_list ap);
ssize cd_vlogfln(cd_log_level_t level, const char* fmt, va_list ap);
ssize cd_logf(cd_log_level_t level, const char* fmt, ...);
ssize cd_logfln(cd_log_level_t level, const char* fmt, ...);

#define CD_LOGF(...) cd_logfln(CD_LOG_LEVEL_FATAL, __VA_ARGS__)
#define CD_LOGE(...) cd_logfln(CD_LOG_LEVEL_ERROR, __VA_ARGS__)
#define CD_LOGW(...) cd_logfln(CD_LOG_LEVEL_WARNING, __VA_ARGS__)
#define CD_LOGI(...) cd_logfln(CD_LOG_LEVEL_INFO, __VA_ARGS__)
#define CD_LOGD(...) cd_logfln(CD_LOG_LEVEL_DEBUG, __VA_ARGS__)
#define CD_LOGT(...) cd_logfln(CD_LOG_LEVEL_TRACE, __VA_ARGS__)

#endif /* CD_LOG_H_ */
