#include <collections/hashSet.h>
#include <collections/array.h>
#include "test.h"


static int64_t identity(__ptr_t element, __ptr_t arg) {
    (void) arg;
    return *(int64_t*) element;
}


static T_HASH_SET* range(int64_t* storage, int64_t from, int64_t to, bool deepCopyMode) {
    T_HASH_SET* set = HashSet_new(TYPE_INT64, 0);
    if (set == NULL) return NULL;

    HashSet_enableDeepCopyMode(set, deepCopyMode);
    for (int64_t i = from; i < to; i++)
        HashSet_add(set, storage + i);

    return set;
}


static void operations(bool deepCopyMode) {
    int64_t storage[1500];
    for (int64_t i = 0; i < 1500; i++)
        storage[i] = i;

    T_HASH_SET* a = range(storage, 0, 1000, deepCopyMode);       // [0, 1000)
    T_HASH_SET* b = range(storage, 500, 1500, deepCopyMode);     // [500, 1500)
    REQUIRE(a != NULL && b != NULL);
    CHECK(HashSet_size(a) == 1000 && HashSet_size(b) == 1000);

    T_HASH_SET* u = HashSet_union(a, b, true);
    REQUIRE(u != NULL);
    CHECK(u != a && HashSet_size(u) == 1500 && HashSet_size(a) == 1000);
    CHECK(HashSet_isSubSet(u, a) && HashSet_isSubSet(u, b) && !HashSet_isSubSet(a, u));

    T_ARRAY* excluded = NULL;
    T_HASH_SET* in = HashSet_intersect(a, b, true, &excluded);
    REQUIRE(in != NULL && excluded != NULL);
    CHECK(HashSet_size(in) == 500 && Array_size(excluded) == 500);
    CHECK(HashSet_sum(in, identity, NULL) == (500 + 999) * 500 / 2);

    for (size_t i = 0; i < Array_size(excluded); i++)
        CHECK(Array_get_(excluded, i, int64_t) < 500);

    T_HASH_SET* d = HashSet_difference(a, b, true);
    REQUIRE(d != NULL);
    CHECK(HashSet_size(d) == 500 && HashSet_sum(d, identity, NULL) == 499 * 500 / 2);

    // In place, and operations with itself
    CHECK(HashSet_intersect(a, a, false, NULL) == a && HashSet_size(a) == 1000);
    CHECK(HashSet_union(a, b, false) == a && HashSet_size(a) == 1500);
    CHECK(HashSet_difference(a, a, false) == a && HashSet_size(a) == 0);

    T_HASH_SET* c = HashSet_clone(u);
    REQUIRE(c != NULL);
    CHECK(HashSet_compare(c, u) == 0 && HashSet_compare(d, u) != 0);
    CHECK(HashSet_isDeepCopyModeEnabled(c) == deepCopyMode);

    Array_delete(excluded);
    HashSet_delete(a); HashSet_delete(b); HashSet_delete(u); HashSet_delete(in); HashSet_delete(d); HashSet_delete(c);
}


static void test_operationsShallow(void) {
    operations(false);
}


static void test_operationsDeepCopy(void) {
    operations(true);
}


static void test_removeAndClear(void) {
    int64_t storage[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    T_HASH_SET* set = range(storage, 0, 10, true);
    REQUIRE(set != NULL);

    int64_t five = 5;
    CHECK(HashSet_remove(set, &five, true) == NULL);
    CHECK(!HashSet_contains(set, &five) && HashSet_size(set) == 9);

    int64_t* removed = HashSet_remove(set, storage + 3, false);
    CHECK(removed != NULL && removed != storage + 3 && *removed == 3);
    free(removed);

    CHECK(HashSet_getRandom(set) != NULL);
    HashSet_clear(set);
    CHECK(HashSet_size(set) == 0 && HashSet_getRandom(set) == NULL);
    HashSet_delete(set);
}


static void test_invalidArguments(void) {
    T_HASH_SET* ints = HashSet_new(TYPE_INT64, 0);
    T_HASH_SET* chars = HashSet_new(TYPE_CHARACTER, 0);
    REQUIRE(ints != NULL && chars != NULL);

    CHECK(HashSet_union(ints, NULL, true) == NULL);
    CHECK(HashSet_union(ints, chars, false) == NULL);
    CHECK(HashSet_intersect(NULL, ints, false, NULL) == NULL);
    CHECK(HashSet_compare(NULL, NULL) == 0);
    CHECK(HashSet_size(NULL) == 0);

    HashSet_delete(ints);
    HashSet_delete(chars);
}


int main(void) {
    RUN_TEST(test_operationsShallow);
    RUN_TEST(test_operationsDeepCopy);
    RUN_TEST(test_removeAndClear);
    RUN_TEST(test_invalidArguments);
    return TEST_RESULT();
}
