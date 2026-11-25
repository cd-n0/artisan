#ifndef CD_CSTRING_H_
#define CD_CSTRING_H_

CD_API b8 cd_cstring_isalpha(char c);
CD_API b8 cd_cstring_isspace(char c);
CD_API b8 cd_cstring_isblank(char c);
CD_API b8 cd_cstring_isupper(char c);
CD_API b8 cd_cstring_islower(char c);
CD_API b8 cd_cstring_isdigit(char c);
CD_API b8 cd_cstring_isxdigit(char c);
CD_API u8 cd_cstring_isslash(u8 c);
CD_API u8 cd_correct_slash_from_char(u8 c);
CD_API char cd_cstring_tolower(char c);
CD_API char cd_cstring_toupper(char c);

CD_API usize cd_cstring_strlen(const char* str);
CD_API usize cd_cstring_strnlen(const char* str, usize n);

#endif /* CD_CSTRING_H_ */
