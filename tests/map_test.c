#include <collections/map.h>
#include <collections/set.h>
#include <collections/string.h>
#include "test.h"


static T_MAP* squares(int64_t amount) {
    T_MAP* map = Map_new(TYPE_INT64, 0);
    if (map == NULL) return NULL;

    Map_enableValueDeepCopyMode(map, true);
    for (int64_t key = 0; key < amount; key++) {
        int64_t value = key * key;
        Map_add(map, &key, &value, TYPE_INT64, NULL);
    }

    return map;
}


static void test_addGetRemove(void) {
    T_MAP* map = squares(3000);
    REQUIRE(map != NULL);
    CHECK(Map_size(map) == 3000);

    for (int64_t key = 0; key < 3000; key++) {
        CHECK(Map_get_(map, &key, int64_t) == key * key);
        CHECK(Map_valueType(map, &key) == TYPE_INT64);
    }

    for (int64_t key = 0; key < 3000; key += 2)
        CHECK(Map_remove(map, &key, NULL));

    int64_t key = 1;
    __ptr_t removed = NULL;
    CHECK(Map_remove(map, &key, &removed) && *(int64_t*) removed == 1);
    free(removed);

    CHECK(!Map_remove(map, &key, NULL) && !Map_contains(map, &key));
    CHECK(Map_size(map) == 1499);
    CHECK(Map_get(map, &key) == NULL && Map_valueType(map, &key) == TYPE_ARBITRARY);

    Map_delete(map);
}


static void test_replaceValue(void) {
    T_MAP* map = squares(10);
    REQUIRE(map != NULL);

    // The old value is returned (caller owns it)
    int64_t key = 8, value = -1;
    __ptr_t old = NULL;
    CHECK(Map_add(map, &key, &value, TYPE_INT64, &old));
    CHECK(old != NULL && *(int64_t*) old == 64);
    free(old);
    CHECK(Map_get_(map, &key, int64_t) == -1 && Map_size(map) == 10);

    // Another value type (deep copied set)
    T_SET* set = Set_new(TYPE_INT64, 0);
    REQUIRE(set != NULL);
    Set_enableDeepCopyMode(set, true);
    int64_t element = 42;
    Set_add(set, &element);

    key = 7;
    CHECK(Map_add(map, &key, set, TYPE_SET, NULL));
    CHECK(Map_valueType(map, &key) == TYPE_SET);
    CHECK(Map_get(map, &key) != set && Set_contains(Map_get(map, &key), &element));

    Set_delete(set);
    Map_delete(map);
}


static void test_iteration(void) {
    T_MAP* map = squares(500);
    REQUIRE(map != NULL);

    size_t count = 0;
    for (mapIter_t i = MapIter_begin(map); MapIter_hasNext(i); MapIter_next(i)) {
        int64_t key = MapIter_getKey_(i, int64_t);
        CHECK(MapIter_getValue_(i, int64_t) == key * key);
        CHECK(MapIter_getValueType(i) == TYPE_INT64);
        count++;
    }

    CHECK(count == 500);
    Map_delete(map);
}


static void test_cloneCompareClear(void) {
    T_MAP* map = squares(100);
    T_MAP* cloned = Map_clone(map);
    REQUIRE(map != NULL && cloned != NULL);
    CHECK(Map_compare(map, cloned) == 0);

    int64_t key = 5, value = 0;
    Map_add(cloned, &key, &value, TYPE_INT64, NULL);
    CHECK(Map_compare(map, cloned) != 0);
    CHECK(Map_compare(NULL, NULL) == 0);

    Map_clear(cloned);
    CHECK(Map_size(cloned) == 0 && !MapIter_hasNext(MapIter_begin(cloned)));

    Map_delete(map);
    Map_delete(cloned);
}


static void test_stringKeys(void) {
    T_MAP* map = Map_new(TYPE_STRING, 0);
    REQUIRE(map != NULL);

    T_STRING* name = String_new("Ada");
    int64_t age = 36;
    CHECK(Map_add(map, name, &age, TYPE_INT64, NULL));

    // Keys are deep copied by default: the original can be deleted
    String_delete(name);

    T_STRING* search = String_new("Ada");
    CHECK(Map_get(map, search) == &age);    // Values are not deep copied by default

    String_delete(search);
    Map_delete(map);
}


int main(void) {
    RUN_TEST(test_addGetRemove);
    RUN_TEST(test_replaceValue);
    RUN_TEST(test_iteration);
    RUN_TEST(test_cloneCompareClear);
    RUN_TEST(test_stringKeys);
    return TEST_RESULT();
}
