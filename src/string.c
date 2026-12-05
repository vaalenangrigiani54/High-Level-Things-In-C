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


T_STRING* new_str(const char* charSequence) {
    return (charSequence == NULL) ? NULL : strAux_newFromRange(charSequence, strlen(charSequence));
}


T_STRING* clone_str(const T_STRING* str) {
    if (str == NULL) return NULL;
    return new_str(str->seq);
}


void delete_str(T_STRING* str) {
    if (str != NULL) {
        free(str->seq);
        free(str);
    }
}


int32_t compare_str(const T_STRING* str1, const T_STRING* str2) {
    if (str1 == NULL || str2 == NULL)
        return compare_pointer(str1, str2);
    return strcmp(str1->seq, str2->seq);
}


uint64_t hash_str(const T_STRING* str) {
    return (str == NULL) ? 0 : hash_charSequence(str->seq);
}


size_t str_size(const T_STRING* str) {
    return (str == NULL) ? 0 : str->size;
}


T_STRING* str_input(const char* inputText, int32_t bufferSize) {
    if (bufferSize <= 0) return NULL;

    char buffer[bufferSize];
    if (!read_string(inputText, buffer, bufferSize, stdin))
        return NULL;

    return new_str(buffer);
}


char str_charAt(const T_STRING* str, size_t pos) {
    return (str == NULL || pos >= str->size) ? END_STRING : str->seq[pos];
}


const char* str_bytes(const T_STRING* str) {
    return (str == NULL) ? NULL : str->seq;
}


T_STRING* str_concat(const T_STRING* str1, const T_STRING* str2) {
    if (str1 == NULL || str2 == NULL) return NULL;

    size_t length = str1->size + str2->size;
    T_STRING* concatenated = malloc(sizeof(T_STRING));
    if (concatenated == NULL) return NULL;

    concatenated->size = length;
    concatenated->seq = malloc((length + 1) * sizeof(char));
    if (concatenated->seq == NULL) {
        free(concatenated);
        return NULL;
    }

    memcpy(concatenated->seq, str1->seq, str1->size + 1);
    memcpy(concatenated->seq + str1->size, str2->seq, str2->size + 1);
    return concatenated;
}


T_STRING* str_toUpper(T_STRING* str, bool cloneStr) {
    T_STRING* strAux = cloneStr ? clone_str(str) : str;
    if (strAux == NULL) return NULL;

    for (size_t i = 0; i < strAux->size; i++) {
        char c = strAux->seq[i];

        if (c >= 'a' && c <= 'z')
            strAux->seq[i] = c + ('A' - 'a');
    }

    return strAux;
}


T_STRING* str_toLower(T_STRING* str, bool cloneStr) {
    T_STRING* strAux = cloneStr ? clone_str(str) : str;
    if (strAux == NULL) return NULL;

    for (size_t i = 0; i < strAux->size; i++) {
        char c = strAux->seq[i];

        if (c >= 'A' && c <= 'Z')
            strAux->seq[i] = c + ('a' - 'A');
    }

    return strAux;
}


// Like Python: 'delim' is a whole substring and empty substrings are kept ("a,,b" -> ["a", "", "b"])
T_ARRAY* str_split(const T_STRING* str, const char* delim) {
    if (str == NULL || delim == NULL) return NULL;

    size_t delimSize = strlen(delim), amount = 1;
    if (delimSize == 0) return NULL;

    for (const char* found = strstr(str->seq, delim); found != NULL; found = strstr(found + delimSize, delim))
        amount++;

    T_ARRAY* substrings = new_array(TYPE_STRING, amount);
    if (substrings == NULL) return NULL;

    const char* begin = str->seq;

    for (size_t i = 0; i < amount; i++) {
        const char* end = strstr(begin, delim);
        if (end == NULL) end = str->seq + str->size;

        T_STRING* substring = strAux_newFromRange(begin, (size_t) (end - begin));
        if (substring == NULL || !array_addLast(substrings, substring)) {
            delete_str(substring);
            delete_array(substrings);
            return NULL;
        }

        array_markElementAsDeepCopied(substrings, i, true);
        begin = end + delimSize;
    }

    return substrings;
}