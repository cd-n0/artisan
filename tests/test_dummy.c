b8 return_true(void) { return CD_TRUE; }
b8 return_false(void) { return CD_FALSE; }

b8 test_dummy(void) {
    CD_TEST(return_true);
    CD_TEST(return_false);
    CD_LOGI("All dummy tests finished");
    return CD_TRUE;
}
