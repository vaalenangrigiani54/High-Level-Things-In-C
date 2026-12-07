#include <collections/string.h>
#include <comparators.h>
#include <hash.h>
#include <ioExtras.h>
#include <string.h>

struct __str__ {
    char* seq;
    size_t size;
};


/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


// Copies 'length' characters from 'begin' ('begin' doesn't need to end with END_STRING)
static T_STRING* strAux_newFromRange(const char* begin, size_t length) {
    T_STRING* str = malloc(sizeof(T_STRING));
    if (str == NULL) return NULL;

    str->seq = malloc((length + 1) * sizeof(char));
    if (str->seq == NULL) {
        free(str);
        return NULL;
    }

    memcpy(str->seq, begin, length);
    str->seq[length] = END_STRING;
    str->size = length;
    return str;
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_STRING* String_new(const char* charSequence) {
    return (charSequence == NULL) ? NULL : strAux_newFromRange(charSequence, strlen(charSequence));
}


T_STRING* String_clone(const T_STRING* self) {
    if (self == NULL) return NULL;
    return String_new(self->seq);
}


void String_delete(T_STRING* self) {
    if (self != NULL) {
        free(self->seq);
        free(self);
    }
}


int32_t String_compare(const T_STRING* self, const T_STRING* other) {
    if (self == NULL || other == NULL)
        return compare_pointer(self, other);
    return strcmp(self->seq, other->seq);
}


uint64_t String_hash(const T_STRING* self) {
    return (self == NULL) ? 0 : hash_charSequence(self->seq);
}


size_t String_size(const T_STRING* self) {
    return (self == NULL) ? 0 : self->size;
}


T_STRING* String_input(const char* inputText, int32_t bufferSize) {
    if (bufferSize <= 0) return NULL;

    char buffer[bufferSize];
    if (!read_string(inputText, buffer, bufferSize, stdin))
        return NULL;

    return String_new(buffer);
}


char String_charAt(const T_STRING* self, size_t pos) {
    return (self == NULL || pos >= self->size) ? END_STRING : self->seq[pos];
}


const char* String_bytes(const T_STRING* self) {
    return (self == NULL) ? NULL : self->seq;
}


T_STRING* String_concat(const T_STRING* self, const T_STRING* other) {
    if (self == NULL || other == NULL) return NULL;

    size_t length = self->size + other->size;
    T_STRING* concatenated = malloc(sizeof(T_STRING));
    if (concatenated == NULL) return NULL;

    concatenated->size = length;
    concatenated->seq = malloc((length + 1) * sizeof(char));
    if (concatenated->seq == NULL) {
        free(concatenated);
        return NULL;
    }

    memcpy(concatenated->seq, self->seq, self->size + 1);
    memcpy(concatenated->seq + self->size, other->seq, other->size + 1);
    return concatenated;
}


T_STRING* String_toUpper(T_STRING* self, bool cloneStr) {
    T_STRING* strAux = cloneStr ? String_clone(self) : self;
    if (strAux == NULL) return NULL;

    for (size_t i = 0; i < strAux->size; i++) {
        char c = strAux->seq[i];

        if (c >= 'a' && c <= 'z')
            strAux->seq[i] = c + ('A' - 'a');
    }

    return strAux;
}


T_STRING* String_toLower(T_STRING* self, bool cloneStr) {
    T_STRING* strAux = cloneStr ? String_clone(self) : self;
    if (strAux == NULL) return NULL;

    for (size_t i = 0; i < strAux->size; i++) {
        char c = strAux->seq[i];

        if (c >= 'A' && c <= 'Z')
            strAux->seq[i] = c + ('a' - 'A');
    }

    return strAux;
}


// Like Python: 'delim' is a whole substring and empty substrings are kept ("a,,b" -> ["a", "", "b"])
T_ARRAY* String_split(const T_STRING* self, const char* delim) {
    if (self == NULL || delim == NULL) return NULL;

    size_t delimSize = strlen(delim), amount = 1;
    if (delimSize == 0) return NULL;

    for (const char* found = strstr(self->seq, delim); found != NULL; found = strstr(found + delimSize, delim))
        amount++;

    T_ARRAY* substrings = Array_new(TYPE_STRING, amount);
    if (substrings == NULL) return NULL;

    const char* begin = self->seq;

    for (size_t i = 0; i < amount; i++) {
        const char* end = strstr(begin, delim);
        if (end == NULL) end = self->seq + self->size;

        T_STRING* substring = strAux_newFromRange(begin, (size_t) (end - begin));
        if (substring == NULL || !Array_addLast(substrings, substring)) {
            String_delete(substring);
            Array_delete(substrings);
            return NULL;
        }

        Array_markElementAsDeepCopied(substrings, i, true);
        begin = end + delimSize;
    }

    return substrings;
}