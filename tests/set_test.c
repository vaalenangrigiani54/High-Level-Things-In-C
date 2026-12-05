#include <collections/set.h>
#include <collections/array.h>
#include "test.h"


static int64_t identity(__ptr_t element, __ptr_t arg) {
    (void) arg;
    return *(int64_t*) element;
}


static T_SET* range(int64_t* storage, int64_t from, int64_t to, bool deepCopyMode) {
    T_SET* set = new_set(TYPE_INT64, 0);
    if (set == NULL) return NULL;

    set_enableDeepCopyMode(set, deepCopyMode);
    for (int64_t i = from; i < to; i++)
        set_add(set, storage + i);

    return set;
}


static void operations(bool deepCopyMode) {
    int64_t storage[1500];
    for (int64_t i = 0; i < 1500; i++)
        storage[i] = i;

    T_SET* a = range(storage, 0, 1000, deepCopyMode);       // [0, 1000)
    T_SET* b = range(storage, 500, 1500, deepCopyMode);     // [500, 1500)
    REQUIRE(a != NULL && b != NULL);
    CHECK(set_size(a) == 1000 && set_size(b) == 1000);

    T_SET* u = set_union(a, b, true);
    REQUIRE(u != NULL);
    CHECK(u != a && set_size(u) == 1500 && set_size(a) == 1000);
    CHECK(set_isSubSet(u, a) && set_isSubSet(u, b) && !set_isSubSet(a, u));

    T_ARRAY* excluded = NULL;
    T_SET* in = set_intersect(a, b, true, &excluded);
    REQUIRE(in != NULL && excluded != NULL);
    CHECK(set_size(in) == 500 && array_size(excluded) == 500);
    CHECK(set_sum(in, identity, NULL) == (500 + 999) * 500 / 2);

    for (size_t i = 0; i < array_size(excluded); i++)
        CHECK(array_get_(excluded, i, int64_t) < 500);

    T_SET* d = set_difference(a, b, true);
    REQUIRE(d != NULL);
    CHECK(set_size(d) == 500 && set_sum(d, identity, NULL) == 499 * 500 / 2);

    // In place, and operations with itself
    CHECK(set_intersect(a, a, false, NULL) == a && set_size(a) == 1000);
    CHECK(set_union(a, b, false) == a && set_size(a) == 1500);
    CHECK(set_difference(a, a, false) == a && set_size(a) == 0);

    T_SET* c = clone_set(u);
    REQUIRE(c != NULL);
    CHECK(compare_set(c, u) == 0 && compare_set(d, u) != 0);
    CHECK(set_isDeepCopyModeEnabled(c) == deepCopyMode);

    delete_array(excluded);
    delete_set(a); delete_set(b); delete_set(u); delete_set(in); delete_set(d); delete_set(c);
}


static void test_operationsShallow(void) {
    operations(false);
}


static void test_operationsDeepCopy(void) {
    operations(true);
}


static void test_removeAndClear(void) {
    int64_t storage[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    T_SET* set = range(storage, 0, 10, true);
    REQUIRE(set != NULL);

    int64_t five = 5;
    CHECK(set_remove(set, &five, true) == NULL);
    CHECK(!set_contains(set, &five) && set_size(set) == 9);

    int64_t* removed = set_remove(set, storage + 3, false);
    CHECK(removed != NULL && removed != storage + 3 && *removed == 3);
    free(removed);

    CHECK(set_getRandom(set) != NULL);
    set_clear(set);
    CHECK(set_size(set) == 0 && set_getRandom(set) == NULL);
    delete_set(set);
}


static void test_invalidArguments(void) {
    T_SET* ints = new_set(TYPE_INT64, 0);
    T_SET* chars = new_set(TYPE_CHARACTER, 0);
    REQUIRE(ints != NULL && chars != NULL);

    CHECK(set_union(ints, NULL, true) == NULL);
    CHECK(set_union(ints, chars, false) == NULL);
    CHECK(set_intersect(NULL, ints, false, NULL) == NULL);
    CHECK(compare_set(NULL, NULL) == 0);
    CHECK(set_size(NULL) == 0);

    delete_set(ints);
    delete_set(chars);
}


int main(void) {
    RUN_TEST(test_operationsShallow);
    RUN_TEST(test_operationsDeepCopy);
    RUN_TEST(test_removeAndClear);
    RUN_TEST(test_invalidArguments);
    return TEST_RESULT();
}
