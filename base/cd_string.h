#ifndef CD_STRING_H_
#define CD_STRING_H_

typedef struct cd_string8_s {
    u8* data;
    usize size;
} cd_string8_t;

typedef struct cd_string16_s {
    u16* data;
    usize size;
} cd_string16_t;

typedef struct cd_string32_s {
    u32* data;
    usize size;
} cd_string32_t;

/* sizeof - 1: the null terminator is not part of the string */
#define CD_STRING8_LITERAL(cstr)                                               \
    ((cd_string8_t){.data = (u8*)(cstr), .size = sizeof(cstr) - 1})
#define CD_STRING8_LITERAL_CSTR(cstr)                                          \
    ((cd_string8_t){.data = (u8*)(cstr), .size = sizeof(cstr)})

#endif /* CD_STRING_H_ */
