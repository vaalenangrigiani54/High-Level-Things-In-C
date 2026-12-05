#include <collections/tuple.h>
#include <collections/list.h>
#include <collections/array.h>
#include <collections/set.h>
#include "test.h"


static void test_newAndClone(void) {
    int64_t x = 1, y = 2, z = 3;
    T_TUPLE* tuple = new_tuple(3, true, TYPE_INT64, &x, &y, &z);
    REQUIRE(tuple != NULL);
    CHECK(tuple_size(tuple) == 3);
    CHECK(*(int64_t*) tuple_get(tuple, 1) == 2 && tuple_get(tuple, 1) != &y);

    T_TUPLE* cloned = clone_tuple(tuple);
    REQUIRE(cloned != NULL);
    CHECK(compare_tuple(tuple, cloned) == 0);
    CHECK(hash_tuple(tuple) == hash_tuple(cloned));

    delete_tuple(tuple);
    delete_tuple(cloned);
}


static void test_shallowClone(void) {
    int64_t x = 1, y = 2;
    T_TUPLE* tuple = new_tuple(2, false, TYPE_INT64, &x, &y);
    REQUIRE(tuple != NULL);

    T_TUPLE* cloned = clone_tuple(tuple);
    REQUIRE(cloned != NULL);
    CHECK(tuple_get(cloned, 0) == &x && tuple_get(cloned, 1) == &y);

    delete_tuple(tuple);
    delete_tuple(cloned);
}


static void test_conversions(void) {
    T_LIST* list = new_list(TYPE_INT64);
    REQUIRE(list != NULL);
    list_enableDeepCopyMode(list, true);

    for (int64_t i = 0; i < 100; i++)
        list_addLast(list, &i);

    T_TUPLE* fromList = new_tuple_fromLinkedList(list);
    REQUIRE(fromList != NULL);
    CHECK(tuple_size(fromList) == 100 && *(int64_t*) tuple_get(fromList, 42) == 42);

    T_ARRAY* array = new_array_fromTuple(fromList);
    REQUIRE(array != NULL);
    CHECK(array_size(array) == 100 && array_getLast_(array, int64_t) == 99);

    T_TUPLE* fromArray = new_tuple_fromArray(array);
    REQUIRE(fromArray != NULL);
    CHECK(compare_tuple(fromList, fromArray) == 0);

    T_LIST* listFromTuple = new_list_fromTuple(fromArray);
    REQUIRE(listFromTuple != NULL);
    CHECK(compare_list(list, listFromTuple) == 0);
    delete_list(listFromTuple);

    delete_list(list);
    delete_array(array);
    delete_tuple(fromList);
    delete_tuple(fromArray);
}


static void test_tuplesInSet(void) {
    int64_t a = 1, b = 2;
    T_TUPLE* t1 = new_tuple(2, true, TYPE_INT64, &a, &b);
    T_TUPLE* t2 = new_tuple(2, true, TYPE_INT64, &a, &b);
    T_SET* set = new_set(TYPE_TUPLE, 0);
    REQUIRE(t1 != NULL && t2 != NULL && set != NULL);

    // Equal tuples are the same element
    CHECK(set_add(set, t1) && set_add(set, t2));
    CHECK(set_size(set) == 1);

    delete_set(set);
    delete_tuple(t1);
    delete_tuple(t2);
}


int main(void) {
    RUN_TEST(test_newAndClone);
    RUN_TEST(test_shallowClone);
    RUN_TEST(test_conversions);
    RUN_TEST(test_tuplesInSet);
    return TEST_RESULT();
}
