typedef struct cd_fmt_out_s {
    char* buf;
    usize size;
    usize length; /* chars that would have been written */
} cd_fmt_out_t;

typedef enum cd_fmt_spec_e {
    CD_FMT_SPEC_NONE = 0,
    CD_FMT_SPEC_I8,
    CD_FMT_SPEC_U8,
    CD_FMT_SPEC_I16,
    CD_FMT_SPEC_U16,
    CD_FMT_SPEC_I32,
    CD_FMT_SPEC_U32,
    CD_FMT_SPEC_I64,
    CD_FMT_SPEC_U64,
    CD_FMT_SPEC_F32,
    CD_FMT_SPEC_F64,
    CD_FMT_SPEC_B32,
    CD_FMT_SPEC_B8,
    CD_FMT_SPEC_UPTR,
    CD_FMT_SPEC_SPTR,
    CD_FMT_SPEC_USIZE,
    CD_FMT_SPEC_SSIZE,
    CD_FMT_SPEC_STR8,
    CD_FMT_SPEC_STR
} cd_fmt_spec_t;

typedef struct cd_fmt_spec_entry_s {
    const char* name;
    cd_fmt_spec_t spec;
} cd_fmt_spec_entry_t;

/* Maybe a bitflag format spec or a modifier to the existing ones to print them
 * in binary would be nice. Wouldn't really want the second one since it can
 * get out of hand quick. Currently using b32 seems like a good candidate. */
/* s8 and ssize should be before s, first full match wins */
static const cd_fmt_spec_entry_t g_cd_fmt_specs[] = {
    {"i8", CD_FMT_SPEC_I8},       {"u8", CD_FMT_SPEC_U8},
    {"i16", CD_FMT_SPEC_I16},     {"u16", CD_FMT_SPEC_U16},
    {"i32", CD_FMT_SPEC_I32},     {"u32", CD_FMT_SPEC_U32},
    {"i64", CD_FMT_SPEC_I64},     {"u64", CD_FMT_SPEC_U64},

    {"b32", CD_FMT_SPEC_B32},     {"b8", CD_FMT_SPEC_B8},

    {"usize", CD_FMT_SPEC_USIZE}, {"ssize", CD_FMT_SPEC_SSIZE},

    {"uptr", CD_FMT_SPEC_UPTR},   {"sptr", CD_FMT_SPEC_SPTR},

    {"f32", CD_FMT_SPEC_F32},     {"f64", CD_FMT_SPEC_F64},

    {"s8", CD_FMT_SPEC_STR8},     {"s", CD_FMT_SPEC_STR},
};

/* On a match advances *fmt past the specifier, otherwise leaves it untouched.
 */
static cd_fmt_spec_t cd_fmt_parse_spec(const char** fmt) {
    /* Can be faster but good enough for now */
    for (usize i = 0; i < CD_ARRAY_LENGTH(g_cd_fmt_specs); ++i) {
        const char* name = g_cd_fmt_specs[i].name;
        const char* p = *fmt;
        while (*name && *name == *p) {
            ++name;
            ++p;
        }
        if (!*name) {
            *fmt = p;
            return g_cd_fmt_specs[i].spec;
        }
    }
    return CD_FMT_SPEC_NONE;
}

static void cd_fmt_put_char(cd_fmt_out_t* out, char c) {
    if (out->buf && out->size != 0 && out->length < out->size - 1)
        out->buf[out->length] = c;
    out->length++;
}

static void cd_fmt_put_cstr(cd_fmt_out_t* out, const char* s) {
    if (!s)
        s = "(null)";
    while (*s)
        cd_fmt_put_char(out, *s++);
}

static void cd_fmt_put_str8(cd_fmt_out_t* out, cd_string8_t s) {
    if (!s.data) {
        cd_fmt_put_cstr(out, "(null)");
        return;
    }
    for (u64 i = 0; i < s.size; ++i)
        cd_fmt_put_char(out, (char)s.data[i]);
}

/* 42 <3 */
static void cd_fmt_put_u64(cd_fmt_out_t* out, u64 v) {
    char tmp[20]; /* u64 max has 20 digits (18446744073709551615) */
    usize n = 0;
    do {
        tmp[n++] = (char)('0' + (v % 10));
        v /= 10;
    } while (v);
    while (n)
        cd_fmt_put_char(out, tmp[--n]);
}

static void cd_fmt_put_i64(cd_fmt_out_t* out, i64 v) {
    u64 magnitude = (u64)v;
    if (v < 0) {
        cd_fmt_put_char(out, '-');
        magnitude = (u64)0 - magnitude; /* safe for INT64_MIN */
    }
    cd_fmt_put_u64(out, magnitude);
}

static void cd_fmt_put_f64(cd_fmt_out_t* out, f64 v) {
    u64 whole;
    u64 frac;
    u64 div;

    if (v != v) { /* NaN */
        cd_fmt_put_cstr(out, "nan");
        return;
    }
    if (v < 0) {
        cd_fmt_put_char(out, '-');
        v = -v;
    }
    if (v > F64_MAX) { /* inf */
        cd_fmt_put_cstr(out, "inf");
        return;
    }
    if (v >= (f64)U64_MAX) { /* whole part doesn't fit in u64 */
        cd_fmt_put_cstr(out, "ovf");
        return;
    }

    whole = (u64)v;
    frac = (u64)((v - (f64)whole) * 1000000.0 + 0.5);
    if (frac >= 1000000) { /* rounding carried into the whole part */
        frac -= 1000000;
        whole += 1;
    }

    cd_fmt_put_u64(out, whole);
    cd_fmt_put_char(out, '.');
    for (div = 100000; div; div /= 10)
        cd_fmt_put_char(out, (char)('0' + ((frac / div) % 10)));
}

usize cd_fmt_vsnprintf(char* buf, usize size, const char* fmt, va_list ap) {
    cd_fmt_out_t out;
    out.buf = buf;
    out.size = size;
    out.length = 0;

    while (fmt && *fmt) {
        cd_fmt_spec_t spec;

        if (*fmt != '%') {
            cd_fmt_put_char(&out, *fmt++);
            continue;
        }
        ++fmt; /* skip '%' */

        if (*fmt == '%') {
            cd_fmt_put_char(&out, '%');
            ++fmt;
            continue;
        }

        spec = cd_fmt_parse_spec(&fmt);
        switch (spec) {
        /* i8/u8/i16/u16 are promoted to int when passed through vaarg */
        case CD_FMT_SPEC_I8: {
            cd_fmt_put_i64(&out, (i8)va_arg(ap, int));
        } break;
        case CD_FMT_SPEC_U8: {
            cd_fmt_put_u64(&out, (u8)va_arg(ap, int));
        } break;
        case CD_FMT_SPEC_I16: {
            cd_fmt_put_i64(&out, (i16)va_arg(ap, int));
        } break;
        case CD_FMT_SPEC_U16: {
            cd_fmt_put_u64(&out, (u16)va_arg(ap, int));
        } break;
        case CD_FMT_SPEC_I32: {
            cd_fmt_put_i64(&out, va_arg(ap, i32));
        } break;
        case CD_FMT_SPEC_U32: {
            cd_fmt_put_u64(&out, va_arg(ap, u32));
        } break;
        case CD_FMT_SPEC_I64: {
            cd_fmt_put_i64(&out, va_arg(ap, i64));
        } break;
        case CD_FMT_SPEC_U64: {
            cd_fmt_put_u64(&out, va_arg(ap, u64));
        } break;

        case CD_FMT_SPEC_B32: {
            cd_fmt_put_cstr(&out, va_arg(ap, u32) ? "true" : "false");
        } break;
        case CD_FMT_SPEC_B8: {
            cd_fmt_put_cstr(&out, (u8)va_arg(ap, int) ? "true" : "false");
        } break;

        case CD_FMT_SPEC_USIZE: {
            cd_fmt_put_u64(&out, va_arg(ap, usize));
        } break;
        case CD_FMT_SPEC_SSIZE: {
            cd_fmt_put_i64(&out, va_arg(ap, ssize));
        } break;

        case CD_FMT_SPEC_UPTR: {
            cd_fmt_put_u64(&out, va_arg(ap, usize));
        } break;
        case CD_FMT_SPEC_SPTR: {
            cd_fmt_put_i64(&out, va_arg(ap, ssize));
        } break;

        /* f32 is promoted to double when passed through vaarg */
        case CD_FMT_SPEC_F32: {
            cd_fmt_put_f64(&out, va_arg(ap, f64));
        } break;
        case CD_FMT_SPEC_F64: {
            cd_fmt_put_f64(&out, va_arg(ap, f64));
        } break;

        case CD_FMT_SPEC_STR8: {
            cd_fmt_put_str8(&out, va_arg(ap, cd_string8_t));
        } break;
        case CD_FMT_SPEC_STR: {
            cd_fmt_put_cstr(&out, va_arg(ap, const char*));
        } break;

        case CD_FMT_SPEC_NONE: /* fallthrough */
        default: {
            cd_fmt_put_char(&out, '%');
        } break;
        }
    }

    if (buf && size != 0)
        buf[out.length < size ? out.length : size - 1] = '\0';

    return out.length;
}

usize cd_fmt_snprintf(char* buf, usize size, const char* fmt, ...) {
    va_list ap;
    usize length;

    va_start(ap, fmt);
    length = cd_fmt_vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    return length;
}
