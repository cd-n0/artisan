b8 cd_cstring_isalpha(char c) {
    return (cd_cstring_isupper(c) || cd_cstring_islower(c)) ? CD_TRUE
                                                            : CD_FALSE;
}

b8 cd_cstring_isspace(char c) {
    return (cd_cstring_isblank(c) || c == '\f' || c == '\n' || c == '\r' ||
            c == '\v')
               ? CD_TRUE
               : CD_FALSE;
}

b8 cd_cstring_isblank(char c) {
    return (c == '\t' || c == ' ') ? CD_TRUE : CD_FALSE;
}

b8 cd_cstring_isupper(char c) {
    return ('A' <= c && c <= 'Z') ? CD_TRUE : CD_FALSE;
}

b8 cd_cstring_islower(char c) {
    return ('a' <= c && c <= 'z') ? CD_TRUE : CD_FALSE;
}

b8 cd_cstring_isdigit(char c) {
    return ('0' <= c && c <= '9') ? CD_TRUE : CD_FALSE;
}

b8 cd_cstring_isxdigit(char c) {
    c = cd_cstring_tolower(c);
    return (cd_cstring_isdigit(c) || ('a' <= c && c <= 'f')) ? CD_TRUE
                                                             : CD_FALSE;
}

u8 cd_cstring_isslash(u8 c) {
    return ('/' == c || '\\' == c) ? CD_TRUE : CD_FALSE;
}

u8 cd_correct_slash_from_char(u8 c) {
    if (cd_cstring_isslash(c))
        c = '/';
    return c;
}

static const char TOUPPER_TOLOWER_CONST = 'a' - 'A';

char cd_cstring_tolower(char c) {
    return cd_cstring_isupper(c) ? c + TOUPPER_TOLOWER_CONST : c;
}

char cd_cstring_toupper(char c) {
    return cd_cstring_islower(c) ? c - TOUPPER_TOLOWER_CONST : c;
}

usize cd_cstring_strlen(const char* str) {
    /* TODO: SIMD */
    if (!str)
        return 0;

    const u8* s = (const u8*)str;
    const u8* start = s;

    while (*s != '\0') {
        s++;
    }

    return (usize)(s - start);
}

usize cd_cstring_strnlen(const char* str, usize n) {
    const char* p = cd_memory_memchr((u8*)str, '\0', n);
    if (NULL == p) {
        return n;
    }
    return (usize)(p - str);
}
