#include <collections/list.h>
#include <collections/array.h>
#include <comparators.h>
#include "test.h"


static T_LIST* range(int64_t from, int64_t to) {
    T_LIST* list = new_list(TYPE_INT64);
    if (list == NULL) return NULL;

    list_enableDeepCopyMode(list, true);
    for (int64_t i = from; i < to; i++)
        list_addLast(list, &i);

    return list;
}


static void test_addAndGet(void) {
    T_LIST* list = range(1, 4);     // [1, 2, 3]
    REQUIRE(list != NULL);

    int64_t zero = 0, middle = 99;
    CHECK(list_addFirst(list, &zero));          // [0, 1, 2, 3]
    CHECK(list_add(list, &middle, 2));          // [0, 1, 99, 2, 3]
    CHECK(!list_add(list, &middle, 100));

    CHECK(list_size(list) == 5);
    CHECK(list_getFirst_(list, int64_t) == 0);
    CHECK(list_get_(list, 2, int64_t) == 99);
    CHECK(list_getLast_(list, int64_t) == 3);
    CHECK(list_get(list, 5) == NULL);

    delete_list(list);
}


static void test_iterators(void) {
    T_LIST* list = range(0, 100);
    REQUIRE(list != NULL);

    int64_t sum = 0;
    size_t count = 0;
    for (listIterator_t i = listIter_begin(list); listIter_hasNext(i); listIter_next(i)) {
        CHECK(listIter_getPos(i) == count);
        sum += *(int64_t*) listIter_get(i);
        count++;
    }

    CHECK(count == 100 && sum == 4950);

    count = 0;
    for (listIterator_t i = listIter_end(list); listIter_hasNext(i); listIter_back(i))
        count++;

    CHECK(count == 100);
    delete_list(list);
}


static void test_emptyList(void) {
    T_LIST* list = new_list(TYPE_INT64);
    REQUIRE(list != NULL);

    CHECK(!listIter_hasNext(listIter_begin(list)));
    CHECK(!listIter_hasNext(listIter_end(list)));
    CHECK(list_getFirst(list) == NULL && list_getLast(list) == NULL);
    CHECK(!list_addLast(NULL, NULL) && list_getLast(NULL) == NULL);

    delete_list(list);
}


static void test_removeAndClone(void) {
    T_LIST* list = range(0, 10);
    REQUIRE(list != NULL);

    int64_t* removed = list_removeFirst(list);
    CHECK(removed != NULL && *removed == 0);
    free(removed);      // Deep copied elements are returned to the caller

    T_LIST* cloned = clone_list(list);
    REQUIRE(cloned != NULL);
    CHECK(compare_list(list, cloned) == 0 && list_size(cloned) == 9);

    list_clear(list);
    CHECK(list_size(list) == 0 && compare_list(list, cloned) != 0);

    delete_list(list);
    delete_list(cloned);
}


static void test_conversions(void) {
    T_LIST* list = range(0, 50);
    REQUIRE(list != NULL);

    T_ARRAY* array = new_array_fromLinkedList(list);
    REQUIRE(array != NULL);
    CHECK(array_size(array) == 50 && array_get_(array, 49, int64_t) == 49);

    T_LIST* back = new_list_fromArray(array);
    REQUIRE(back != NULL);
    CHECK(compare_list(list, back) == 0);

    delete_list(list);
    delete_list(back);
    delete_array(array);
}


static int32_t descending(const __ptr_t n1, const __ptr_t n2) {
    return compare_int64(n2, n1);
}


static bool isSortedAndLinked(const T_LIST* list, int64_t first, int64_t step) {
    int64_t expected = first;
    size_t count = 0;

    for (listIterator_t i = listIter_begin(list); listIter_hasNext(i); listIter_next(i)) {
        if (*(int64_t*) listIter_get(i) != expected) return false;
        expected += step;
        count++;
    }

    // Backwards too: 'prev' links must be right
    for (listIterator_t i = listIter_end(list); listIter_hasNext(i); listIter_back(i)) {
        expected -= step;
        if (*(int64_t*) listIter_get(i) != expected) return false;
    }

    return count == list_size(list);
}


static void test_sortReverseShuffle(void) {
    T_LIST* list = new_list(TYPE_INT64);
    REQUIRE(list != NULL);
    list_enableDeepCopyMode(list, true);

    for (int64_t i = 0; i < 10000; i++) {
        int64_t value = (i * 7919) % 10000;
        list_addLast(list, &value);
    }

    CHECK(list_sort(list, false) == list && isSortedAndLinked(list, 0, 1));
    CHECK(list_getLast_(list, int64_t) == 9999);

    T_LIST* desc = list_sortByKey(list, descending, true);
    REQUIRE(desc != NULL);
    CHECK(isSortedAndLinked(desc, 9999, -1) && isSortedAndLinked(list, 0, 1));

    CHECK(list_reverse(desc, false) == desc && isSortedAndLinked(desc, 0, 1));

    T_LIST* shuffled = list_shuffle(list, true);
    REQUIRE(shuffled != NULL);
    CHECK(list_size(shuffled) == 10000 && !isSortedAndLinked(shuffled, 0, 1));
    CHECK(list_sort(shuffled, false) == shuffled && isSortedAndLinked(shuffled, 0, 1));

    CHECK(list_sort(NULL, false) == NULL);

    delete_list(list);
    delete_list(desc);
    delete_list(shuffled);
}


int main(void) {
    RUN_TEST(test_addAndGet);
    RUN_TEST(test_iterators);
    RUN_TEST(test_emptyList);
    RUN_TEST(test_removeAndClone);
    RUN_TEST(test_conversions);
    RUN_TEST(test_sortReverseShuffle);
    return TEST_RESULT();
}
