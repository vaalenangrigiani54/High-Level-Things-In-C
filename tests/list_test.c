#include <collections/list.h>
#include <collections/array.h>
#include <comparators.h>
#include "test.h"


static T_LIST* range(int64_t from, int64_t to) {
    T_LIST* list = List_new(TYPE_INT64);
    if (list == NULL) return NULL;

    List_enableDeepCopyMode(list, true);
    for (int64_t i = from; i < to; i++)
        List_addLast(list, &i);

    return list;
}


static void test_addAndGet(void) {
    T_LIST* list = range(1, 4);     // [1, 2, 3]
    REQUIRE(list != NULL);

    int64_t zero = 0, middle = 99;
    CHECK(List_addFirst(list, &zero));          // [0, 1, 2, 3]
    CHECK(List_add(list, &middle, 2));          // [0, 1, 99, 2, 3]
    CHECK(!List_add(list, &middle, 100));

    CHECK(List_size(list) == 5);
    CHECK(List_getFirst_(list, int64_t) == 0);
    CHECK(List_get_(list, 2, int64_t) == 99);
    CHECK(List_getLast_(list, int64_t) == 3);
    CHECK(List_get(list, 5) == NULL);

    List_delete(list);
}


static void test_iterators(void) {
    T_LIST* list = range(0, 100);
    REQUIRE(list != NULL);

    int64_t sum = 0;
    size_t count = 0;
    for (listIterator_t i = ListIter_begin(list); ListIter_hasNext(i); ListIter_next(i)) {
        CHECK(ListIter_getPos(i) == count);
        sum += *(int64_t*) ListIter_get(i);
        count++;
    }

    CHECK(count == 100 && sum == 4950);

    count = 0;
    for (listIterator_t i = ListIter_end(list); ListIter_hasNext(i); ListIter_back(i))
        count++;

    CHECK(count == 100);
    List_delete(list);
}


static void test_emptyList(void) {
    T_LIST* list = List_new(TYPE_INT64);
    REQUIRE(list != NULL);

    CHECK(!ListIter_hasNext(ListIter_begin(list)));
    CHECK(!ListIter_hasNext(ListIter_end(list)));
    CHECK(List_getFirst(list) == NULL && List_getLast(list) == NULL);
    CHECK(!List_addLast(NULL, NULL) && List_getLast(NULL) == NULL);

    List_delete(list);
}


static void test_removeAndClone(void) {
    T_LIST* list = range(0, 10);
    REQUIRE(list != NULL);

    int64_t* removed = List_removeFirst(list);
    CHECK(removed != NULL && *removed == 0);
    free(removed);      // Deep copied elements are returned to the caller

    T_LIST* cloned = List_clone(list);
    REQUIRE(cloned != NULL);
    CHECK(List_compare(list, cloned) == 0 && List_size(cloned) == 9);

    List_clear(list);
    CHECK(List_size(list) == 0 && List_compare(list, cloned) != 0);

    List_delete(list);
    List_delete(cloned);
}


static void test_conversions(void) {
    T_LIST* list = range(0, 50);
    REQUIRE(list != NULL);

    T_ARRAY* array = Array_newFromLinkedList(list);
    REQUIRE(array != NULL);
    CHECK(Array_size(array) == 50 && Array_get_(array, 49, int64_t) == 49);

    T_LIST* back = List_newFromArray(array);
    REQUIRE(back != NULL);
    CHECK(List_compare(list, back) == 0);

    List_delete(list);
    List_delete(back);
    Array_delete(array);
}


static int32_t descending(const __ptr_t n1, const __ptr_t n2) {
    return compare_int64(n2, n1);
}


static bool isSortedAndLinked(const T_LIST* list, int64_t first, int64_t step) {
    int64_t expected = first;
    size_t count = 0;

    for (listIterator_t i = ListIter_begin(list); ListIter_hasNext(i); ListIter_next(i)) {
        if (*(int64_t*) ListIter_get(i) != expected) return false;
        expected += step;
        count++;
    }

    // Backwards too: 'prev' links must be right
    for (listIterator_t i = ListIter_end(list); ListIter_hasNext(i); ListIter_back(i)) {
        expected -= step;
        if (*(int64_t*) ListIter_get(i) != expected) return false;
    }

    return count == List_size(list);
}


static void test_sortReverseShuffle(void) {
    T_LIST* list = List_new(TYPE_INT64);
    REQUIRE(list != NULL);
    List_enableDeepCopyMode(list, true);

    for (int64_t i = 0; i < 10000; i++) {
        int64_t value = (i * 7919) % 10000;
        List_addLast(list, &value);
    }

    CHECK(List_sort(list, false) == list && isSortedAndLinked(list, 0, 1));
    CHECK(List_getLast_(list, int64_t) == 9999);

    T_LIST* desc = List_sortByKey(list, descending, true);
    REQUIRE(desc != NULL);
    CHECK(isSortedAndLinked(desc, 9999, -1) && isSortedAndLinked(list, 0, 1));

    CHECK(List_reverse(desc, false) == desc && isSortedAndLinked(desc, 0, 1));

    T_LIST* shuffled = List_shuffle(list, true);
    REQUIRE(shuffled != NULL);
    CHECK(List_size(shuffled) == 10000 && !isSortedAndLinked(shuffled, 0, 1));
    CHECK(List_sort(shuffled, false) == shuffled && isSortedAndLinked(shuffled, 0, 1));

    CHECK(List_sort(NULL, false) == NULL);

    List_delete(list);
    List_delete(desc);
    List_delete(shuffled);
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
