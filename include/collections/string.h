#ifndef STRING_COLLECTION_H
#define STRING_COLLECTION_H

#include <collections/array.h>


T_STRING* new_str(const char* charSequence);

// clone_str(), delete_str(), compare_str() and hash_str() declared in <collections/types.h>

size_t str_size(const T_STRING* str);

T_STRING* str_input(const char* inputText, int32_t bufferSize);

char str_charAt(const T_STRING* str, size_t pos);

const char* str_bytes(const T_STRING* str);

T_STRING* str_concat(const T_STRING* str1, const T_STRING* str2);

T_STRING* str_toUpper(T_STRING* str, bool cloneStr);

T_STRING* str_toLower(T_STRING* str, bool cloneStr);

T_ARRAY* str_split(const T_STRING* str, const char* delim);

// 'c' is a `const char*` to the current character. Its position is `c - str_bytes(str)`.
#define ITERATE_STRING(str, c) \
    for (const char* c = str_bytes(str); c != NULL && *c != END_STRING; c++)


#endif // STRING_COLLECTION_H