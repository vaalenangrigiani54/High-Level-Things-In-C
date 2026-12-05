#include <collections/string.h>
#include <collections/set.h>
#include <string.h>
#include "test.h"


static bool equals(const T_STRING* str, const char* expected) {
    return str != NULL && strcmp(str_bytes(str), expected) == 0;
}


static void test_basics(void) {
    T_STRING* str = new_str("Hola");
    REQUIRE(str != NULL);

    CHECK(str_size(str) == 4);
    CHECK(str_charAt(str, 0) == 'H');
    CHECK(str_charAt(str, 4) == END_STRING && str_charAt(str, 1000) == END_STRING);
    CHECK(new_str(NULL) == NULL);

    T_STRING* cloned = clone_str(str);
    CHECK(compare_str(str, cloned) == 0 && hash_str(str) == hash_str(cloned));

    delete_str(str);
    delete_str(cloned);
}


static void test_concatAndCase(void) {
    T_STRING* hello = new_str("Hola ");
    T_STRING* world = new_str("Mundo");
    REQUIRE(hello != NULL && world != NULL);

    T_STRING* joined = str_concat(hello, world);
    CHECK(equals(joined, "Hola Mundo") && str_size(joined) == 10);

    // Cloning: the original is not modified
    T_STRING* upper = str_toUpper(joined, true);
    CHECK(equals(upper, "HOLA MUNDO") && equals(joined, "Hola Mundo"));

    // In place
    CHECK(str_toLower(joined, false) == joined && equals(joined, "hola mundo"));

    delete_str(hello); delete_str(world); delete_str(joined); delete_str(upper);
}


static void test_split(void) {
    T_STRING* str = new_str("a,,b, c");
    REQUIRE(str != NULL);

    // Like Python: empty substrings are kept
    T_ARRAY* parts = str_split(str, ",");
    REQUIRE(parts != NULL);
    CHECK(array_size(parts) == 4);
    CHECK(equals(array_get(parts, 0), "a") && equals(array_get(parts, 1), ""));
    CHECK(equals(array_get(parts, 2), "b") && equals(array_get(parts, 3), " c"));

    // The delimiter is a whole substring
    T_ARRAY* byComma = str_split(str, ", ");
    REQUIRE(byComma != NULL);
    CHECK(array_size(byComma) == 2 && equals(array_get(byComma, 1), "c"));

    T_ARRAY* notFound = str_split(str, "xyz");
    REQUIRE(notFound != NULL);
    CHECK(array_size(notFound) == 1 && equals(array_get(notFound, 0), "a,,b, c"));

    CHECK(str_split(str, "") == NULL && str_split(NULL, ",") == NULL);

    delete_array(parts); delete_array(byComma); delete_array(notFound);
    delete_str(str);
}


static void test_iterate(void) {
    T_STRING* str = new_str("a,b,c");
    REQUIRE(str != NULL);

    size_t commas = 0, lastComma = 0;
    ITERATE_STRING(str, c) {
        if (*c == ',') {
            commas++;
            lastComma = (size_t) (c - str_bytes(str));
        }
    }

    CHECK(commas == 2 && lastComma == 3);
    delete_str(str);
}


static void test_stringsInSet(void) {
    T_SET* set = new_set(TYPE_STRING, 0);
    T_STRING* a = new_str("uno");
    T_STRING* b = new_str("uno");
    T_STRING* c = new_str("dos");
    REQUIRE(set != NULL && a != NULL && b != NULL && c != NULL);

    set_enableDeepCopyMode(set, true);
    CHECK(set_add(set, a) && set_add(set, b) && set_add(set, c));
    CHECK(set_size(set) == 2 && set_contains(set, b));

    delete_set(set);
    delete_str(a); delete_str(b); delete_str(c);
}


int main(void) {
    RUN_TEST(test_basics);
    RUN_TEST(test_concatAndCase);
    RUN_TEST(test_split);
    RUN_TEST(test_iterate);
    RUN_TEST(test_stringsInSet);
    return TEST_RESULT();
}
