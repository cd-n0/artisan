#include "../base/cdstd.h"

usize total_test_count = 0;
usize passed_test_count = 0;
usize failed_test_count = 0;
#define CD_TEST(test_func) do { \
    total_test_count++; \
    if (test_func()) { \
        passed_test_count++; \
        CD_LOGT("Test "#test_func" passed"); \
    } else { \
        failed_test_count++; \
        CD_LOGE("Test "#test_func" failed"); \
    } } while (0)

#include "test_memory.c"

int main(void) {
    cd_log_set_level(CD_LOG_LEVEL_DEBUG);
    cd_memory_tests();
    CD_LOGI("All tests finished %usize failed %usize/%usize passed", failed_test_count, passed_test_count, total_test_count);
    return 0;
}
