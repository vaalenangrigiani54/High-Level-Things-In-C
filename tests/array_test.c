#include <collections/array.h>
#include <comparators.h>
#include "test.h"


static T_ARRAY* permutation(int64_t amount) {
    T_ARRAY* array = Array_new(TYPE_INT64, 0);
    if (array == NULL) return NULL;

    Array_enableDeepCopyMode(array, true);
    for (int64_t i = 0; i < amount; i++) {
        int64_t value = (i * 7919) % amount;    // 7919 is prime: every value appears once
        Array_addLast(array, &value);
    }

    return array;
}


static int64_t sumAll(const T_ARRAY* array) {
    int64_t sum = 0;
    for (size_t i = 0; i < Array_size(array); i++)
        sum += Array_get_(array, i, int64_t);

    return sum;
}


static int32_t descending(const __ptr_t n1, const __ptr_t n2) {
    return compare_int64(n2, n1);
}


static void test_sort(void) {
    T_ARRAY* array = permutation(50000);
    REQUIRE(array != NULL);
    CHECK(Array_sort(array, false) == array);

    for (size_t i = 0; i < 50000; i++)
        CHECK(Array_get_(array, i, int64_t) == (int64_t) i);

    T_ARRAY* desc = Array_sortByKey(array, descending, true);
    REQUIRE(desc != NULL);
    CHECK(Array_getFirst_(desc, int64_t) == 49999 && Array_getLast_(desc, int64_t) == 0);
    CHECK(Array_getFirst_(array, int64_t) == 0);    // The original wasn't modified

    Array_delete(array);
    Array_delete(desc);
}


static void test_reverseAndShuffle(void) {
    T_ARRAY* array = permutation(1000);
    REQUIRE(array != NULL);
    Array_sort(array, false);

    Array_reverse(array, false);
    CHECK(Array_getFirst_(array, int64_t) == 999 && Array_getLast_(array, int64_t) == 0);

    T_ARRAY* shuffled = Array_shuffle(array, true);
    REQUIRE(shuffled != NULL);
    CHECK(Array_size(shuffled) == 1000);
    CHECK(sumAll(shuffled) == 999 * 1000 / 2);      // Same elements, no duplicates lost

    Array_sort(shuffled, false);
    for (size_t i = 0; i < 1000; i++)
        CHECK(Array_get_(shuffled, i, int64_t) == (int64_t) i);

    Array_delete(array);
    Array_delete(shuffled);
}


static void test_addRemove(void) {
    T_ARRAY* array = permutation(5);    // [0, 1, 2, 3, 4] in some order
    REQUIRE(array != NULL);
    Array_sort(array, false);

    int64_t value = 10;
    CHECK(Array_add(array, &value, 2));                 // [0, 1, 10, 2, 3, 4]
    CHECK(Array_get_(array, 2, int64_t) == 10);

    int64_t* removed = Array_remove(array, 2);
    CHECK(removed != NULL && *removed == 10);
    free(removed);

    CHECK(Array_size(array) == 5 && Array_get(array, 5) == NULL);

    size_t pos;
    int64_t three = 3;
    CHECK(Array_find(array, NULL, &three, &pos) == NULL);    // compare_pointer: other address
    CHECK(Array_find_(array, compare_int64, &three, &pos, int64_t) == 3 && pos == 3);

    Array_delete(array);
}


static void test_emptyAndNull(void) {
    T_ARRAY* array = Array_new(TYPE_INT64, 0);
    REQUIRE(array != NULL);

    CHECK(Array_getFirst(array) == NULL && Array_getLast(array) == NULL);
    CHECK(Array_getRandom(array) == NULL && Array_removeLast(array) == NULL);
    CHECK(Array_sort(array, false) == array);
    CHECK(Array_extend(NULL, array, false) == NULL);
    CHECK(!Array_addLast(NULL, NULL));
    CHECK(Array_sort(NULL, false) == NULL);

    Array_delete(array);
}


static void test_extendAndClone(void) {
    T_ARRAY* a = permutation(100);
    T_ARRAY* b = permutation(50);
    REQUIRE(a != NULL && b != NULL);

    T_ARRAY* extended = Array_extend(a, b, true);
    REQUIRE(extended != NULL);
    CHECK(Array_size(extended) == 150 && Array_size(a) == 100);

    T_ARRAY* cloned = Array_clone(extended);
    REQUIRE(cloned != NULL);
    CHECK(Array_compare(cloned, extended) == 0 && Array_compare(a, extended) != 0);

    Array_delete(a);
    Array_delete(b);
    Array_delete(extended);
    Array_delete(cloned);
}


int main(void) {
    RUN_TEST(test_sort);
    RUN_TEST(test_reverseAndShuffle);
    RUN_TEST(test_addRemove);
    RUN_TEST(test_emptyAndNull);
    RUN_TEST(test_extendAndClone);
    return TEST_RESULT();
}
