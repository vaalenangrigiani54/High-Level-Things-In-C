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
    T_HASH_TABLE* table = HashTable_new(0, free, cmp_int64, hash);
    REQUIRE(table != NULL);

    for (int64_t i = 0; i < amount; i++)
        CHECK(HashTable_addCopy(table, &i, clone_int64_generic));

    // Duplicates are ignored
    for (int64_t i = 0; i < amount; i++)
        CHECK(HashTable_addCopy(table, &i, clone_int64_generic));

    CHECK(HashTable_size(table) == (size_t) amount);

    for (int64_t i = 0; i < amount; i++)
        CHECK(HashTable_get_(table, &i, int64_t) == i);

    for (int64_t i = 0; i < amount; i += 2)
        CHECK(HashTable_remove(table, &i, true) == NULL);

    CHECK(HashTable_size(table) == (size_t) (amount / 2));

    for (int64_t i = 0; i < amount; i++)
        CHECK(HashTable_contains(table, &i) == (i % 2 == 1));

    // Add/remove cycles: lots of removed marks
    for (int round = 0; round < 5; round++) {
        for (int64_t i = 0; i < amount; i += 2)
            CHECK(HashTable_addCopy(table, &i, clone_int64_generic));

        for (int64_t i = 0; i < amount; i += 2) {
            int64_t* removed = HashTable_remove(table, &i, false);
            CHECK(removed != NULL && *removed == i);
            free(removed);
        }
    }

    int64_t sum = 0, count = 0, expected = 0;
    for (HashTableIter* i = HashTableIter_begin(table); HashTableIter_hasNext(i); HashTableIter_next(i)) {
        sum += HashTableIter_get_(i, int64_t);
        count++;
    }

    for (int64_t i = 1; i < amount; i += 2)
        expected += i;

    CHECK(count == amount / 2);
    CHECK(sum == expected);
    CHECK(HashTable_getRandom(table) != NULL);

    HashTable_delete(table);
}


static void test_stressSpreadHash(void) {
    stress(hash_spread, 20000);
}


static void test_stressCollisions(void) {
    stress(hash_constant, 600);
}


static void test_clearAndShallowElements(void) {
    T_HASH_TABLE* table = HashTable_new(5000, free, cmp_int64, hash_spread);
    REQUIRE(table != NULL);

    int64_t values[3] = { 1, 2, 3 };
    for (size_t i = 0; i < 3; i++)
        CHECK(HashTable_add(table, values + i));

    CHECK(!HashTable_isDeepCopied(table, values));
    CHECK(HashTable_get(table, values + 1) == values + 1);

    HashTable_clear(table);
    CHECK(HashTable_size(table) == 0);
    CHECK(HashTable_getRandom(table) == NULL);
    CHECK(!HashTableIter_hasNext(HashTableIter_begin(table)));

    // Shallow elements are not freed
    CHECK(values[0] == 1 && values[2] == 3);
    HashTable_delete(table);
}


static void test_nullArguments(void) {
    int64_t n = 1;
    CHECK(HashTable_new(0, NULL, NULL, hash_spread) == NULL);
    CHECK(!HashTable_add(NULL, &n));
    CHECK(HashTable_get(NULL, &n) == NULL);
    CHECK(HashTable_size(NULL) == 0);
    CHECK(HashTableIter_begin(NULL) == NULL);
}


int main(void) {
    RUN_TEST(test_stressSpreadHash);
    RUN_TEST(test_stressCollisions);
    RUN_TEST(test_clearAndShallowElements);
    RUN_TEST(test_nullArguments);
    return TEST_RESULT();
}
