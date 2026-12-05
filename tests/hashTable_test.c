#include <collections/hashTable.h>
#include <cloners.h>
#include "test.h"


static int32_t cmp_int64(const __ptr_t n1, const __ptr_t n2) {
    return compare_int64(n1, n2);
}


static uint64_t hash_spread(const __ptr_t n) {
    return (uint64_t) *(const int64_t*) n * 2654435761u;
}


// Every element collides: forces the probing to wrap around the table
static uint64_t hash_constant(const __ptr_t n) {
    (void) n;
    return 7;
}


static __ptr_t clone_int64_generic(const __ptr_t n) {
    return clone_int64(n);
}


static void stress(T_FUNC_HASH hash, int64_t amount) {
    T_HASH_TABLE* table = new_hashTable(0, free, cmp_int64, hash);
    REQUIRE(table != NULL);

    for (int64_t i = 0; i < amount; i++)
        CHECK(hashTable_addCopy(table, &i, clone_int64_generic));

    // Duplicates are ignored
    for (int64_t i = 0; i < amount; i++)
        CHECK(hashTable_addCopy(table, &i, clone_int64_generic));

    CHECK(hashTable_size(table) == (size_t) amount);

    for (int64_t i = 0; i < amount; i++)
        CHECK(hashTable_get_(table, &i, int64_t) == i);

    for (int64_t i = 0; i < amount; i += 2)
        CHECK(hashTable_remove(table, &i, true) == NULL);

    CHECK(hashTable_size(table) == (size_t) (amount / 2));

    for (int64_t i = 0; i < amount; i++)
        CHECK(hashTable_contains(table, &i) == (i % 2 == 1));

    // Add/remove cycles: lots of removed marks
    for (int round = 0; round < 5; round++) {
        for (int64_t i = 0; i < amount; i += 2)
            CHECK(hashTable_addCopy(table, &i, clone_int64_generic));

        for (int64_t i = 0; i < amount; i += 2) {
            int64_t* removed = hashTable_remove(table, &i, false);
            CHECK(removed != NULL && *removed == i);
            free(removed);
        }
    }

    int64_t sum = 0, count = 0, expected = 0;
    for (hashIter_t i = hashIter_begin(table); hashIter_hasNext(i); hashIter_next(i)) {
        sum += hashIter_get_(i, int64_t);
        count++;
    }

    for (int64_t i = 1; i < amount; i += 2)
        expected += i;

    CHECK(count == amount / 2);
    CHECK(sum == expected);
    CHECK(hashTable_getRandom(table) != NULL);

    delete_hashTable(table);
}


static void test_stressSpreadHash(void) {
    stress(hash_spread, 20000);
}


static void test_stressCollisions(void) {
    stress(hash_constant, 600);
}


static void test_clearAndShallowElements(void) {
    T_HASH_TABLE* table = new_hashTable(5000, free, cmp_int64, hash_spread);
    REQUIRE(table != NULL);

    int64_t values[3] = { 1, 2, 3 };
    for (size_t i = 0; i < 3; i++)
        CHECK(hashTable_add(table, values + i));

    CHECK(!hashTable_isDeepCopied(table, values));
    CHECK(hashTable_get(table, values + 1) == values + 1);

    hashTable_clear(table);
    CHECK(hashTable_size(table) == 0);
    CHECK(hashTable_getRandom(table) == NULL);
    CHECK(!hashIter_hasNext(hashIter_begin(table)));

    // Shallow elements are not freed
    CHECK(values[0] == 1 && values[2] == 3);
    delete_hashTable(table);
}


static void test_nullArguments(void) {
    int64_t n = 1;
    CHECK(new_hashTable(0, NULL, NULL, hash_spread) == NULL);
    CHECK(!hashTable_add(NULL, &n));
    CHECK(hashTable_get(NULL, &n) == NULL);
    CHECK(hashTable_size(NULL) == 0);
    CHECK(hashIter_begin(NULL) == NULL);
}


int main(void) {
    RUN_TEST(test_stressSpreadHash);
    RUN_TEST(test_stressCollisions);
    RUN_TEST(test_clearAndShallowElements);
    RUN_TEST(test_nullArguments);
    return TEST_RESULT();
}
