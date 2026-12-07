#include <collections/set.h>
#include <collections/array.h>
#include "test.h"


static int64_t identity(__ptr_t element, __ptr_t arg) {
    (void) arg;
    return *(int64_t*) element;
}


static T_SET* range(int64_t* storage, int64_t from, int64_t to, bool deepCopyMode) {
    T_SET* set = Set_new(TYPE_INT64, 0);
    if (set == NULL) return NULL;

    Set_enableDeepCopyMode(set, deepCopyMode);
    for (int64_t i = from; i < to; i++)
        Set_add(set, storage + i);

    return set;
}


static void operations(bool deepCopyMode) {
    int64_t storage[1500];
    for (int64_t i = 0; i < 1500; i++)
        storage[i] = i;

    T_SET* a = range(storage, 0, 1000, deepCopyMode);       // [0, 1000)
    T_SET* b = range(storage, 500, 1500, deepCopyMode);     // [500, 1500)
    REQUIRE(a != NULL && b != NULL);
    CHECK(Set_size(a) == 1000 && Set_size(b) == 1000);

    T_SET* u = Set_union(a, b, true);
    REQUIRE(u != NULL);
    CHECK(u != a && Set_size(u) == 1500 && Set_size(a) == 1000);
    CHECK(Set_isSubSet(u, a) && Set_isSubSet(u, b) && !Set_isSubSet(a, u));

    T_ARRAY* excluded = NULL;
    T_SET* in = Set_intersect(a, b, true, &excluded);
    REQUIRE(in != NULL && excluded != NULL);
    CHECK(Set_size(in) == 500 && Array_size(excluded) == 500);
    CHECK(Set_sum(in, identity, NULL) == (500 + 999) * 500 / 2);

    for (size_t i = 0; i < Array_size(excluded); i++)
        CHECK(Array_get_(excluded, i, int64_t) < 500);

    T_SET* d = Set_difference(a, b, true);
    REQUIRE(d != NULL);
    CHECK(Set_size(d) == 500 && Set_sum(d, identity, NULL) == 499 * 500 / 2);

    // In place, and operations with itself
    CHECK(Set_intersect(a, a, false, NULL) == a && Set_size(a) == 1000);
    CHECK(Set_union(a, b, false) == a && Set_size(a) == 1500);
    CHECK(Set_difference(a, a, false) == a && Set_size(a) == 0);

    T_SET* c = Set_clone(u);
    REQUIRE(c != NULL);
    CHECK(Set_compare(c, u) == 0 && Set_compare(d, u) != 0);
    CHECK(Set_isDeepCopyModeEnabled(c) == deepCopyMode);

    Array_delete(excluded);
    Set_delete(a); Set_delete(b); Set_delete(u); Set_delete(in); Set_delete(d); Set_delete(c);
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
    CHECK(Set_remove(set, &five, true) == NULL);
    CHECK(!Set_contains(set, &five) && Set_size(set) == 9);

    int64_t* removed = Set_remove(set, storage + 3, false);
    CHECK(removed != NULL && removed != storage + 3 && *removed == 3);
    free(removed);

    CHECK(Set_getRandom(set) != NULL);
    Set_clear(set);
    CHECK(Set_size(set) == 0 && Set_getRandom(set) == NULL);
    Set_delete(set);
}


static void test_invalidArguments(void) {
    T_SET* ints = Set_new(TYPE_INT64, 0);
    T_SET* chars = Set_new(TYPE_CHARACTER, 0);
    REQUIRE(ints != NULL && chars != NULL);

    CHECK(Set_union(ints, NULL, true) == NULL);
    CHECK(Set_union(ints, chars, false) == NULL);
    CHECK(Set_intersect(NULL, ints, false, NULL) == NULL);
    CHECK(Set_compare(NULL, NULL) == 0);
    CHECK(Set_size(NULL) == 0);

    Set_delete(ints);
    Set_delete(chars);
}


int main(void) {
    RUN_TEST(test_operationsShallow);
    RUN_TEST(test_operationsDeepCopy);
    RUN_TEST(test_removeAndClear);
    RUN_TEST(test_invalidArguments);
    return TEST_RESULT();
}
