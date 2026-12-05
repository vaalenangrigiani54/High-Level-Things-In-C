#include <collections/array.h>
#include <comparators.h>
#include "test.h"


static T_ARRAY* permutation(int64_t amount) {
    T_ARRAY* array = new_array(TYPE_INT64, 0);
    if (array == NULL) return NULL;

    array_enableDeepCopyMode(array, true);
    for (int64_t i = 0; i < amount; i++) {
        int64_t value = (i * 7919) % amount;    // 7919 is prime: every value appears once
        array_addLast(array, &value);
    }

    return array;
}


static int64_t sumAll(const T_ARRAY* array) {
    int64_t sum = 0;
    for (size_t i = 0; i < array_size(array); i++)
        sum += array_get_(array, i, int64_t);

    return sum;
}


static int32_t descending(const __ptr_t n1, const __ptr_t n2) {
    return compare_int64(n2, n1);
}


static void test_sort(void) {
    T_ARRAY* array = permutation(50000);
    REQUIRE(array != NULL);
    CHECK(array_sort(array, false) == array);

    for (size_t i = 0; i < 50000; i++)
        CHECK(array_get_(array, i, int64_t) == (int64_t) i);

    T_ARRAY* desc = array_sortByKey(array, descending, true);
    REQUIRE(desc != NULL);
    CHECK(array_getFirst_(desc, int64_t) == 49999 && array_getLast_(desc, int64_t) == 0);
    CHECK(array_getFirst_(array, int64_t) == 0);    // The original wasn't modified

    delete_array(array);
    delete_array(desc);
}


static void test_reverseAndShuffle(void) {
    T_ARRAY* array = permutation(1000);
    REQUIRE(array != NULL);
    array_sort(array, false);

    array_reverse(array, false);
    CHECK(array_getFirst_(array, int64_t) == 999 && array_getLast_(array, int64_t) == 0);

    T_ARRAY* shuffled = array_shuffle(array, true);
    REQUIRE(shuffled != NULL);
    CHECK(array_size(shuffled) == 1000);
    CHECK(sumAll(shuffled) == 999 * 1000 / 2);      // Same elements, no duplicates lost

    array_sort(shuffled, false);
    for (size_t i = 0; i < 1000; i++)
        CHECK(array_get_(shuffled, i, int64_t) == (int64_t) i);

    delete_array(array);
    delete_array(shuffled);
}


static void test_addRemove(void) {
    T_ARRAY* array = permutation(5);    // [0, 1, 2, 3, 4] in some order
    REQUIRE(array != NULL);
    array_sort(array, false);

    int64_t value = 10;
    CHECK(array_add(array, &value, 2));                 // [0, 1, 10, 2, 3, 4]
    CHECK(array_get_(array, 2, int64_t) == 10);

    int64_t* removed = array_remove(array, 2);
    CHECK(removed != NULL && *removed == 10);
    free(removed);

    CHECK(array_size(array) == 5 && array_get(array, 5) == NULL);

    size_t pos;
    int64_t three = 3;
    CHECK(array_find(array, NULL, &three, &pos) == NULL);    // compare_pointer: other address
    CHECK(array_find_(array, compare_int64, &three, &pos, int64_t) == 3 && pos == 3);

    delete_array(array);
}


static void test_emptyAndNull(void) {
    T_ARRAY* array = new_array(TYPE_INT64, 0);
    REQUIRE(array != NULL);

    CHECK(array_getFirst(array) == NULL && array_getLast(array) == NULL);
    CHECK(array_getRandom(array) == NULL && array_removeLast(array) == NULL);
    CHECK(array_sort(array, false) == array);
    CHECK(array_extend(NULL, array, false) == NULL);
    CHECK(!array_addLast(NULL, NULL));
    CHECK(array_sort(NULL, false) == NULL);

    delete_array(array);
}


static void test_extendAndClone(void) {
    T_ARRAY* a = permutation(100);
    T_ARRAY* b = permutation(50);
    REQUIRE(a != NULL && b != NULL);

    T_ARRAY* extended = array_extend(a, b, true);
    REQUIRE(extended != NULL);
    CHECK(array_size(extended) == 150 && array_size(a) == 100);

    T_ARRAY* cloned = clone_array(extended);
    REQUIRE(cloned != NULL);
    CHECK(compare_array(cloned, extended) == 0 && compare_array(a, extended) != 0);

    delete_array(a);
    delete_array(b);
    delete_array(extended);
    delete_array(cloned);
}


int main(void) {
    RUN_TEST(test_sort);
    RUN_TEST(test_reverseAndShuffle);
    RUN_TEST(test_addRemove);
    RUN_TEST(test_emptyAndNull);
    RUN_TEST(test_extendAndClone);
    return TEST_RESULT();
}
