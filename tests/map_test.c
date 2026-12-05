#include <collections/map.h>
#include <collections/set.h>
#include <collections/string.h>
#include "test.h"


static T_MAP* squares(int64_t amount) {
    T_MAP* map = new_map(TYPE_INT64, 0);
    if (map == NULL) return NULL;

    map_enableValueDeepCopyMode(map, true);
    for (int64_t key = 0; key < amount; key++) {
        int64_t value = key * key;
        map_add(map, &key, &value, TYPE_INT64, NULL);
    }

    return map;
}


static void test_addGetRemove(void) {
    T_MAP* map = squares(3000);
    REQUIRE(map != NULL);
    CHECK(map_size(map) == 3000);

    for (int64_t key = 0; key < 3000; key++) {
        CHECK(map_get_(map, &key, int64_t) == key * key);
        CHECK(map_valueType(map, &key) == TYPE_INT64);
    }

    for (int64_t key = 0; key < 3000; key += 2)
        CHECK(map_remove(map, &key, NULL));

    int64_t key = 1;
    __ptr_t removed = NULL;
    CHECK(map_remove(map, &key, &removed) && *(int64_t*) removed == 1);
    free(removed);

    CHECK(!map_remove(map, &key, NULL) && !map_contains(map, &key));
    CHECK(map_size(map) == 1499);
    CHECK(map_get(map, &key) == NULL && map_valueType(map, &key) == TYPE_ARBITRARY);

    delete_map(map);
}


static void test_replaceValue(void) {
    T_MAP* map = squares(10);
    REQUIRE(map != NULL);

    // The old value is returned (caller owns it)
    int64_t key = 8, value = -1;
    __ptr_t old = NULL;
    CHECK(map_add(map, &key, &value, TYPE_INT64, &old));
    CHECK(old != NULL && *(int64_t*) old == 64);
    free(old);
    CHECK(map_get_(map, &key, int64_t) == -1 && map_size(map) == 10);

    // Another value type (deep copied set)
    T_SET* set = new_set(TYPE_INT64, 0);
    REQUIRE(set != NULL);
    set_enableDeepCopyMode(set, true);
    int64_t element = 42;
    set_add(set, &element);

    key = 7;
    CHECK(map_add(map, &key, set, TYPE_SET, NULL));
    CHECK(map_valueType(map, &key) == TYPE_SET);
    CHECK(map_get(map, &key) != set && set_contains(map_get(map, &key), &element));

    delete_set(set);
    delete_map(map);
}


static void test_iteration(void) {
    T_MAP* map = squares(500);
    REQUIRE(map != NULL);

    size_t count = 0;
    for (mapIter_t i = mapIter_begin(map); mapIter_hasNext(i); mapIter_next(i)) {
        int64_t key = mapIter_getKey_(i, int64_t);
        CHECK(mapIter_getValue_(i, int64_t) == key * key);
        CHECK(mapIter_getValueType(i) == TYPE_INT64);
        count++;
    }

    CHECK(count == 500);
    delete_map(map);
}


static void test_cloneCompareClear(void) {
    T_MAP* map = squares(100);
    T_MAP* cloned = clone_map(map);
    REQUIRE(map != NULL && cloned != NULL);
    CHECK(compare_map(map, cloned) == 0);

    int64_t key = 5, value = 0;
    map_add(cloned, &key, &value, TYPE_INT64, NULL);
    CHECK(compare_map(map, cloned) != 0);
    CHECK(compare_map(NULL, NULL) == 0);

    map_clear(cloned);
    CHECK(map_size(cloned) == 0 && !mapIter_hasNext(mapIter_begin(cloned)));

    delete_map(map);
    delete_map(cloned);
}


static void test_stringKeys(void) {
    T_MAP* map = new_map(TYPE_STRING, 0);
    REQUIRE(map != NULL);

    T_STRING* name = new_str("Ada");
    int64_t age = 36;
    CHECK(map_add(map, name, &age, TYPE_INT64, NULL));

    // Keys are deep copied by default: the original can be deleted
    delete_str(name);

    T_STRING* search = new_str("Ada");
    CHECK(map_get(map, search) == &age);    // Values are not deep copied by default

    delete_str(search);
    delete_map(map);
}


int main(void) {
    RUN_TEST(test_addGetRemove);
    RUN_TEST(test_replaceValue);
    RUN_TEST(test_iteration);
    RUN_TEST(test_cloneCompareClear);
    RUN_TEST(test_stringKeys);
    return TEST_RESULT();
}
