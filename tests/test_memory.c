b8 cd_memory_memchr_smoke_test() {
    const char test_cstr[] = "This is some test string";
    const char* i_pos = cd_memory_memchr((u8*)test_cstr, 'i', sizeof(test_cstr));
    if ((i_pos - test_cstr) != 2) return CD_FALSE;
    const char* g_pos = cd_memory_memchr((u8*)test_cstr, 'g', sizeof(test_cstr));
    if ((g_pos - test_cstr) != 23) return CD_FALSE;
    return CD_TRUE;
}

void cd_memory_tests() {
    /* cd_memory_memchr tests */
    CD_TEST(cd_memory_memchr_smoke_test);
}
