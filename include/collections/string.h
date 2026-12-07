#ifndef STRING_COLLECTION_H
#define STRING_COLLECTION_H

#include <collections/array.h>


T_STRING* String_new(const char* charSequence);

// String_clone(), String_delete(), String_compare() and String_hash() declared in <collections/types.h>

size_t String_size(const T_STRING* self);

T_STRING* String_input(const char* inputText, int32_t bufferSize);

char String_charAt(const T_STRING* self, size_t pos);

const char* String_bytes(const T_STRING* self);

T_STRING* String_concat(const T_STRING* self, const T_STRING* other);

T_STRING* String_toUpper(T_STRING* self, bool cloneStr);

T_STRING* String_toLower(T_STRING* self, bool cloneStr);

T_ARRAY* String_split(const T_STRING* self, const char* delim);

// 'c' is a `const char*` to the current character. Its position is `c - String_bytes(str)`.
#define ITERATE_STRING(str, c) \
    for (const char* c = String_bytes(str); c != NULL && *c != END_STRING; c++)


#endif // STRING_COLLECTION_H