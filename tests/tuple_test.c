#include <collections/tuple.h>
#include <collections/list.h>
#include <collections/array.h>
#include <collections/hashSet.h>
#include "test.h"


static void test_newAndClone(void) {
    int64_t x = 1, y = 2, z = 3;
    T_TUPLE* tuple = Tuple_new(3, true, TYPE_INT64, &x, &y, &z);
    REQUIRE(tuple != NULL);
    CHECK(Tuple_size(tuple) == 3);
    CHECK(*(int64_t*) Tuple_get(tuple, 1) == 2 && Tuple_get(tuple, 1) != &y);

    T_TUPLE* cloned = Tuple_clone(tuple);
    REQUIRE(cloned != NULL);
    CHECK(Tuple_compare(tuple, cloned) == 0);
    CHECK(Tuple_hash(tuple) == Tuple_hash(cloned));

    Tuple_delete(tuple);
    Tuple_delete(cloned);
}


static void test_shallowClone(void) {
    int64_t x = 1, y = 2;
    T_TUPLE* tuple = Tuple_new(2, false, TYPE_INT64, &x, &y);
    REQUIRE(tuple != NULL);

    T_TUPLE* cloned = Tuple_clone(tuple);
    REQUIRE(cloned != NULL);
    CHECK(Tuple_get(cloned, 0) == &x && Tuple_get(cloned, 1) == &y);

    Tuple_delete(tuple);
    Tuple_delete(cloned);
}


static void test_conversions(void) {
    T_LIST* list = List_new(TYPE_INT64);
    REQUIRE(list != NULL);
    List_enableDeepCopyMode(list, true);

    for (int64_t i = 0; i < 100; i++)
        List_addLast(list, &i);

    T_TUPLE* fromList = Tuple_newFromLinkedList(list);
    REQUIRE(fromList != NULL);
    CHECK(Tuple_size(fromList) == 100 && *(int64_t*) Tuple_get(fromList, 42) == 42);

    T_ARRAY* array = Array_newFromTuple(fromList);
    REQUIRE(array != NULL);
    CHECK(Array_size(array) == 100 && Array_getLast_(array, int64_t) == 99);

    T_TUPLE* fromArray = Tuple_newFromArray(array);
    REQUIRE(fromArray != NULL);
    CHECK(Tuple_compare(fromList, fromArray) == 0);

    T_LIST* listFromTuple = List_newFromTuple(fromArray);
    REQUIRE(listFromTuple != NULL);
    CHECK(List_compare(list, listFromTuple) == 0);
    List_delete(listFromTuple);

    List_delete(list);
    Array_delete(array);
    Tuple_delete(fromList);
    Tuple_delete(fromArray);
}


static void test_tuplesInSet(void) {
    int64_t a = 1, b = 2;
    T_TUPLE* t1 = Tuple_new(2, true, TYPE_INT64, &a, &b);
    T_TUPLE* t2 = Tuple_new(2, true, TYPE_INT64, &a, &b);
    T_HASH_SET* set = HashSet_new(TYPE_TUPLE, 0);
    REQUIRE(t1 != NULL && t2 != NULL && set != NULL);

    // Equal tuples are the same element
    CHECK(HashSet_add(set, t1) && HashSet_add(set, t2));
    CHECK(HashSet_size(set) == 1);

    HashSet_delete(set);
    Tuple_delete(t1);
    Tuple_delete(t2);
}


int main(void) {
    RUN_TEST(test_newAndClone);
    RUN_TEST(test_shallowClone);
    RUN_TEST(test_conversions);
    RUN_TEST(test_tuplesInSet);
    return TEST_RESULT();
}
