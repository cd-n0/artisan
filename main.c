#include "base/cdstd.h"

i32 main(i32 argc, char **argv) {
    cd_initialize();

    CD_UNUSED(argc);
    CD_UNUSED(argv);
    CD_LOGF("It's over :(");
    CD_LOGE("E");
    CD_LOGW("Warning, help me");
    CD_LOGI("This is an info, Pagesize: %usize", g_platform_info.page_size);
    CD_LOGD("Debuuhg");
    CD_LOGT("I'm already tracer");

    return 0;
}
