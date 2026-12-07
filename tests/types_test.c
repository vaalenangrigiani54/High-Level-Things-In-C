#include <moreTypes_advanced.h>
#include <collections/hashSet.h>
#include <cloners.h>
#include <comparators.h>
#include <hash.h>
#include <stdint.h>
#include "test.h"


/*----------------------------------------- Registered type -----------------------------------------*/

typedef struct {
    int32_t x;
    int32_t y;
} point_t;

type_t TYPE_POINT;


static point_t* clone_point(const point_t* p) {
    point_t* cloned = malloc(sizeof(point_t));
    if (cloned != NULL) *cloned = *p;
    return cloned;
}


static int32_t compare_point(const point_t* p1, const point_t* p2) {
    int32_t diff = compare_int32(&p1->x, &p2->x);
    return (diff != 0) ? diff : compare_int32(&p1->y, &p2->y);
}


static uint64_t hash_point(const point_t* p) {
    return hash_int32(&p->x) * 31 + hash_int32(&p->y);
}

REGISTER_NEW_TYPE(point, &TYPE_POINT, clone_point, free, compare_point, hash_point)

/*---------------------------------------------------------------------------------------------------*/


static void test_builtInFunctions(void) {
    type_t types[] = { TYPE_INT8, TYPE_INT16, TYPE_INT32, TYPE_INT64, TYPE_FLOAT, TYPE_DOUBLE64,
                       TYPE_DOUBLE80, TYPE_CHARACTER, TYPE_CHAR_SEQUENCE, TYPE_STRING, TYPE_TUPLE };

    // Every hashable built-in type has all its functions
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
        CHECK(type_getCloneFunction(types[i]) != NULL);
        CHECK(type_getDeleteFunction(types[i]) != NULL);
        CHECK(type_getCompareFunction(types[i]) != NULL);
        CHECK(type_getHashFunction(types[i]) != NULL);
    }

    // Arbitrary pointers: compared and hashed by address, never cloned
    CHECK(type_getCloneFunction(TYPE_ARBITRARY) == NULL);
    CHECK(type_getHashFunction(TYPE_ARBITRARY) != NULL);
}


static void test_comparators(void) {
    int32_t min = INT32_MIN, one = 1;
    CHECK(compare_int32(&min, &one) < 0 && compare_int32(&one, &min) > 0);

    int64_t big = INT64_MAX, small = INT64_MIN;
    CHECK(compare_int64(&big, &small) > 0);

    CHECK(compare_charSequence("abc", "abd") < 0);
    CHECK(compare_int32(NULL, NULL) == 0);
}


static void test_hashAndClone(void) {
    char c = 'a';
    CHECK(hash_character(&c) == hash_character(&c));

    // Pointers: same address -> same hash (content is not read)
    int64_t n1 = 5, n2 = 5;
    CHECK(hash_pointer(&n1) == hash_pointer(&n1) && hash_pointer(&n1) != hash_pointer(&n2));

    char* str = clone_charSequence("texto");
    CHECK(str != NULL && compare_charSequence(str, "texto") == 0);
    free(str);

    CHECK(clone_charSequence(NULL) == NULL && hash_charSequence(NULL) == 0);
}


static void test_registeredType(void) {
    CHECK(TYPE_POINT > TYPE_ARBITRARY);

    T_HASH_SET* set = HashSet_new(TYPE_POINT, 0);
    REQUIRE(set != NULL);
    HashSet_enableDeepCopyMode(set, true);

    point_t a = { 1, 2 }, b = { 1, 2 }, c = { 3, 4 };
    CHECK(HashSet_add(set, &a) && HashSet_add(set, &b) && HashSet_add(set, &c));
    CHECK(HashSet_size(set) == 2 && HashSet_contains(set, &b));

    HashSet_delete(set);
}


static void test_arbitraryPointersInSet(void) {
    T_HASH_SET* set = HashSet_new(TYPE_ARBITRARY, 0);
    REQUIRE(set != NULL);

    int64_t x = 1, y = 1;
    CHECK(HashSet_add(set, &x) && HashSet_add(set, &y) && HashSet_add(set, &x));
    CHECK(HashSet_size(set) == 2);      // Different addresses, even with the same content

    HashSet_delete(set);
}


int main(void) {
    RUN_TEST(test_builtInFunctions);
    RUN_TEST(test_comparators);
    RUN_TEST(test_hashAndClone);
    RUN_TEST(test_registeredType);
    RUN_TEST(test_arbitraryPointersInSet);
    return TEST_RESULT();
}
