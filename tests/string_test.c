#include <collections/string.h>
#include <collections/hashSet.h>
#include <string.h>
#include "test.h"


static bool equals(const T_STRING* str, const char* expected) {
    return str != NULL && strcmp(String_bytes(str), expected) == 0;
}


static void test_basics(void) {
    T_STRING* str = String_new("Hola");
    REQUIRE(str != NULL);

    CHECK(String_size(str) == 4);
    CHECK(String_charAt(str, 0) == 'H');
    CHECK(String_charAt(str, 4) == END_STRING && String_charAt(str, 1000) == END_STRING);
    CHECK(String_new(NULL) == NULL);

    T_STRING* cloned = String_clone(str);
    CHECK(String_compare(str, cloned) == 0 && String_hash(str) == String_hash(cloned));

    String_delete(str);
    String_delete(cloned);
}


static void test_concatAndCase(void) {
    T_STRING* hello = String_new("Hola ");
    T_STRING* world = String_new("Mundo");
    REQUIRE(hello != NULL && world != NULL);

    T_STRING* joined = String_concat(hello, world);
    CHECK(equals(joined, "Hola Mundo") && String_size(joined) == 10);

    // Cloning: the original is not modified
    T_STRING* upper = String_toUpper(joined, true);
    CHECK(equals(upper, "HOLA MUNDO") && equals(joined, "Hola Mundo"));

    // In place
    CHECK(String_toLower(joined, false) == joined && equals(joined, "hola mundo"));

    String_delete(hello); String_delete(world); String_delete(joined); String_delete(upper);
}


static void test_split(void) {
    T_STRING* str = String_new("a,,b, c");
    REQUIRE(str != NULL);

    // Like Python: empty substrings are kept
    T_ARRAY* parts = String_split(str, ",");
    REQUIRE(parts != NULL);
    CHECK(Array_size(parts) == 4);
    CHECK(equals(Array_get(parts, 0), "a") && equals(Array_get(parts, 1), ""));
    CHECK(equals(Array_get(parts, 2), "b") && equals(Array_get(parts, 3), " c"));

    // The delimiter is a whole substring
    T_ARRAY* byComma = String_split(str, ", ");
    REQUIRE(byComma != NULL);
    CHECK(Array_size(byComma) == 2 && equals(Array_get(byComma, 1), "c"));

    T_ARRAY* notFound = String_split(str, "xyz");
    REQUIRE(notFound != NULL);
    CHECK(Array_size(notFound) == 1 && equals(Array_get(notFound, 0), "a,,b, c"));

    CHECK(String_split(str, "") == NULL && String_split(NULL, ",") == NULL);

    Array_delete(parts); Array_delete(byComma); Array_delete(notFound);
    String_delete(str);
}


static void test_iterate(void) {
    T_STRING* str = String_new("a,b,c");
    REQUIRE(str != NULL);

    size_t commas = 0, lastComma = 0;
    ITERATE_STRING(str, c) {
        if (*c == ',') {
            commas++;
            lastComma = (size_t) (c - String_bytes(str));
        }
    }

    CHECK(commas == 2 && lastComma == 3);
    String_delete(str);
}


static void test_stringsInSet(void) {
    T_HASH_SET* set = HashSet_new(TYPE_STRING, 0);
    T_STRING* a = String_new("uno");
    T_STRING* b = String_new("uno");
    T_STRING* c = String_new("dos");
    REQUIRE(set != NULL && a != NULL && b != NULL && c != NULL);

    HashSet_enableDeepCopyMode(set, true);
    CHECK(HashSet_add(set, a) && HashSet_add(set, b) && HashSet_add(set, c));
    CHECK(HashSet_size(set) == 2 && HashSet_contains(set, b));

    HashSet_delete(set);
    String_delete(a); String_delete(b); String_delete(c);
}


int main(void) {
    RUN_TEST(test_basics);
    RUN_TEST(test_concatAndCase);
    RUN_TEST(test_split);
    RUN_TEST(test_iterate);
    RUN_TEST(test_stringsInSet);
    return TEST_RESULT();
}
