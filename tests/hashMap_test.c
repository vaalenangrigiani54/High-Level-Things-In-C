#include <collections/hashMap.h>
#include <collections/hashSet.h>
#include <collections/string.h>
#include "test.h"


static T_HASH_MAP* squares(int64_t amount) {
    T_HASH_MAP* map = HashMap_new(TYPE_INT64, 0);
    if (map == NULL) return NULL;

    HashMap_enableValueDeepCopyMode(map, true);
    for (int64_t key = 0; key < amount; key++) {
        int64_t value = key * key;
        HashMap_add(map, &key, &value, TYPE_INT64, NULL);
    }

    return map;
}


static void test_addGetRemove(void) {
    T_HASH_MAP* map = squares(3000);
    REQUIRE(map != NULL);
    CHECK(HashMap_size(map) == 3000);

    for (int64_t key = 0; key < 3000; key++) {
        CHECK(HashMap_get_(map, &key, int64_t) == key * key);
        CHECK(HashMap_valueType(map, &key) == TYPE_INT64);
    }

    for (int64_t key = 0; key < 3000; key += 2)
        CHECK(HashMap_remove(map, &key, NULL));

    int64_t key = 1;
    __ptr_t removed = NULL;
    CHECK(HashMap_remove(map, &key, &removed) && *(int64_t*) removed == 1);
    free(removed);

    CHECK(!HashMap_remove(map, &key, NULL) && !HashMap_contains(map, &key));
    CHECK(HashMap_size(map) == 1499);
    CHECK(HashMap_get(map, &key) == NULL && HashMap_valueType(map, &key) == TYPE_ARBITRARY);

    HashMap_delete(map);
}


static void test_replaceValue(void) {
    T_HASH_MAP* map = squares(10);
    REQUIRE(map != NULL);

    // The old value is returned (caller owns it)
    int64_t key = 8, value = -1;
    __ptr_t old = NULL;
    CHECK(HashMap_add(map, &key, &value, TYPE_INT64, &old));
    CHECK(old != NULL && *(int64_t*) old == 64);
    free(old);
    CHECK(HashMap_get_(map, &key, int64_t) == -1 && HashMap_size(map) == 10);

    // Another value type (deep copied set)
    T_HASH_SET* set = HashSet_new(TYPE_INT64, 0);
    REQUIRE(set != NULL);
    HashSet_enableDeepCopyMode(set, true);
    int64_t element = 42;
    HashSet_add(set, &element);

    key = 7;
    CHECK(HashMap_add(map, &key, set, TYPE_HASH_SET, NULL));
    CHECK(HashMap_valueType(map, &key) == TYPE_HASH_SET);
    CHECK(HashMap_get(map, &key) != set && HashSet_contains(HashMap_get(map, &key), &element));

    HashSet_delete(set);
    HashMap_delete(map);
}


static void test_iteration(void) {
    T_HASH_MAP* map = squares(500);
    REQUIRE(map != NULL);

    size_t count = 0;
    for (HashMapIter* i = HashMapIter_begin(map); HashMapIter_hasNext(i); HashMapIter_next(i)) {
        int64_t key = HashMapIter_getKey_(i, int64_t);
        CHECK(HashMapIter_getValue_(i, int64_t) == key * key);
        CHECK(HashMapIter_getValueType(i) == TYPE_INT64);
        count++;
    }

    CHECK(count == 500);
    HashMap_delete(map);
}


static void test_cloneCompareClear(void) {
    T_HASH_MAP* map = squares(100);
    T_HASH_MAP* cloned = HashMap_clone(map);
    REQUIRE(map != NULL && cloned != NULL);
    CHECK(HashMap_compare(map, cloned) == 0);

    int64_t key = 5, value = 0;
    HashMap_add(cloned, &key, &value, TYPE_INT64, NULL);
    CHECK(HashMap_compare(map, cloned) != 0);
    CHECK(HashMap_compare(NULL, NULL) == 0);

    HashMap_clear(cloned);
    CHECK(HashMap_size(cloned) == 0 && !HashMapIter_hasNext(HashMapIter_begin(cloned)));

    HashMap_delete(map);
    HashMap_delete(cloned);
}


static void test_stringKeys(void) {
    T_HASH_MAP* map = HashMap_new(TYPE_STRING, 0);
    REQUIRE(map != NULL);

    T_STRING* name = String_new("Ada");
    int64_t age = 36;
    CHECK(HashMap_add(map, name, &age, TYPE_INT64, NULL));

    // Keys are deep copied by default: the original can be deleted
    String_delete(name);

    T_STRING* search = String_new("Ada");
    CHECK(HashMap_get(map, search) == &age);    // Values are not deep copied by default

    String_delete(search);
    HashMap_delete(map);
}


int main(void) {
    RUN_TEST(test_addGetRemove);
    RUN_TEST(test_replaceValue);
    RUN_TEST(test_iteration);
    RUN_TEST(test_cloneCompareClear);
    RUN_TEST(test_stringKeys);
    return TEST_RESULT();
}
