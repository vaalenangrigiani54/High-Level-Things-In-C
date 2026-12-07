#include <collections/bitArray.h>
#include <stdlib.h>
#include "test.h"

#define MAX_BITS 600


static bool sameAs(const T_BIT_ARRAY* bArray, const bool* reference, size_t size) {
    if (bitArray_size(bArray) != size) return false;

    size_t ones = 0;
    for (size_t i = 0; i < size; i++) {
        if (bitArray_get(bArray, i) != reference[i]) return false;
        ones += reference[i];
    }

    return bitArray_count(bArray, true) == ones && bitArray_count(bArray, false) == size - ones;
}


static void test_getSetFlip(void) {
    T_BIT_ARRAY* bArray = new_bitArray_filled(130, false);     // 3 words, the last one partially used
    REQUIRE(bArray != NULL);
    CHECK(bitArray_size(bArray) == 130 && bitArray_count(bArray, true) == 0);

    size_t positions[] = { 0, 1, 63, 64, 65, 127, 128, 129 };
    for (size_t i = 0; i < 8; i++)
        CHECK(bitArray_set(bArray, positions[i], true));

    for (size_t i = 0; i < 8; i++)
        CHECK(bitArray_get(bArray, positions[i]));

    CHECK(!bitArray_get(bArray, 2) && !bitArray_get(bArray, 62) && !bitArray_get(bArray, 66));
    CHECK(bitArray_count(bArray, true) == 8);

    CHECK(bitArray_flip(bArray, 64) && !bitArray_get(bArray, 64));
    CHECK(bitArray_flip(bArray, 64) && bitArray_get(bArray, 64));
    CHECK(bitArray_set(bArray, 63, false) && !bitArray_get(bArray, 63));

    CHECK(bitArray_setAll(bArray, true) && bitArray_count(bArray, true) == 130);   // The tail isn't counted
    CHECK(bitArray_setAll(bArray, false) && bitArray_count(bArray, false) == 130);

    delete_bitArray(bArray);
}


static void test_randomAgainstBoolArray(void) {
    T_BIT_ARRAY* bArray = new_bitArray(0);
    REQUIRE(bArray != NULL);

    bool reference[MAX_BITS];
    size_t size = 0;
    srand(42);

    for (int step = 0; step < 5000; step++) {
        int action = rand() % 4;

        if (size < MAX_BITS && (action <= 1 || size == 0)) {
            size_t pos = (size_t) rand() % (size + 1);
            bool bit = rand() % 2;

            REQUIRE(bitArray_add(bArray, bit, pos));
            for (size_t i = size; i > pos; i--) reference[i] = reference[i - 1];
            reference[pos] = bit;
            size++;
        } else if (action == 2) {
            size_t pos = (size_t) rand() % size;

            REQUIRE(bitArray_remove(bArray, pos) == reference[pos]);
            for (size_t i = pos; i + 1 < size; i++) reference[i] = reference[i + 1];
            size--;
        } else {
            size_t pos = (size_t) rand() % size;
            REQUIRE(bitArray_flip(bArray, pos));
            reference[pos] = !reference[pos];
        }

        if (!CHECK(sameAs(bArray, reference, size))) break;
    }

    delete_bitArray(bArray);
}


static void test_firstAndLast(void) {
    T_BIT_ARRAY* bArray = new_bitArray(0);
    REQUIRE(bArray != NULL);

    CHECK(bitArray_addLast(bArray, true));      // [1]
    CHECK(bitArray_addFirst(bArray, false));    // [0, 1]
    CHECK(bitArray_addLast(bArray, false));     // [0, 1, 0]

    CHECK(bitArray_removeLast(bArray) == false);
    CHECK(bitArray_removeLast(bArray) == true);
    CHECK(bitArray_removeFirst(bArray) == false);
    CHECK(bitArray_size(bArray) == 0);
    CHECK(bitArray_removeLast(bArray) == false && bitArray_size(bArray) == 0);

    delete_bitArray(bArray);
}


static void test_cloneAndCompare(void) {
    T_BIT_ARRAY* a = new_bitArray_filled(100, false);
    REQUIRE(a != NULL);
    bitArray_set(a, 70, true);

    T_BIT_ARRAY* b = clone_bitArray(a);
    REQUIRE(b != NULL);
    CHECK(compare_bitArray(a, b) == 0);

    bitArray_set(b, 10, true);      // The first difference decides
    CHECK(compare_bitArray(a, b) < 0 && compare_bitArray(b, a) > 0);
    CHECK(!bitArray_get(a, 10));    // The original wasn't modified

    bitArray_removeLast(b);
    CHECK(compare_bitArray(a, b) > 0);  // Bigger size goes first

    bitArray_clear(a);
    CHECK(bitArray_size(a) == 0 && bitArray_count(a, true) == 0);
    CHECK(bitArray_addLast(a, false) && !bitArray_get(a, 0));   // Old bits don't reappear

    // Through the type system
    T_BIT_ARRAY* c = type_getCloneFunction(TYPE_BIT_ARRAY)(b);
    REQUIRE(c != NULL);
    CHECK(type_getCompareFunction(TYPE_BIT_ARRAY)(b, c) == 0);
    type_getDeleteFunction(TYPE_BIT_ARRAY)(c);

    delete_bitArray(a);
    delete_bitArray(b);
}


static void test_bitwise(void) {
    T_BIT_ARRAY* a = new_bitArray_filled(70, false);
    T_BIT_ARRAY* b = new_bitArray_filled(70, false);
    REQUIRE(a != NULL && b != NULL);

    for (size_t i = 0; i < 70; i += 2) bitArray_set(a, i, true);   // Even positions
    for (size_t i = 0; i < 70; i += 3) bitArray_set(b, i, true);   // Multiples of 3

    T_BIT_ARRAY* and = bitArray_and(a, b, true);
    T_BIT_ARRAY* or = bitArray_or(a, b, true);
    T_BIT_ARRAY* xor = bitArray_xor(a, b, true);
    T_BIT_ARRAY* not = bitArray_not(a, true);
    REQUIRE(and != NULL && or != NULL && xor != NULL && not != NULL);

    for (size_t i = 0; i < 70; i++) {
        bool even = i % 2 == 0, mult3 = i % 3 == 0;
        CHECK(bitArray_get(and, i) == (even && mult3));
        CHECK(bitArray_get(or, i) == (even || mult3));
        CHECK(bitArray_get(xor, i) == (even != mult3));
        CHECK(bitArray_get(not, i) == !even);
    }

    CHECK(bitArray_count(not, true) == 35);     // The tail stays at 0 after NOT
    CHECK(bitArray_not(not, false) == not && compare_bitArray(not, a) == 0);

    T_BIT_ARRAY* shorter = new_bitArray_filled(69, true);
    CHECK(bitArray_and(a, shorter, true) == NULL);     // Different sizes

    delete_bitArray(a);
    delete_bitArray(b);
    delete_bitArray(and);
    delete_bitArray(or);
    delete_bitArray(xor);
    delete_bitArray(not);
    delete_bitArray(shorter);
}


static void test_invalidArguments(void) {
    CHECK(bitArray_size(NULL) == 0);
    CHECK(!bitArray_get(NULL, 0) && !bitArray_set(NULL, 0, true) && !bitArray_addLast(NULL, true));
    CHECK(clone_bitArray(NULL) == NULL && bitArray_not(NULL, true) == NULL);

    T_BIT_ARRAY* bArray = new_bitArray_filled(5, true);
    REQUIRE(bArray != NULL);
    CHECK(!bitArray_get(bArray, 5) && !bitArray_set(bArray, 5, true) && !bitArray_flip(bArray, 5));
    CHECK(!bitArray_add(bArray, true, 6) && !bitArray_remove(bArray, 5));
    CHECK(bitArray_size(bArray) == 5);

    delete_bitArray(bArray);
}


int main(void) {
    RUN_TEST(test_getSetFlip);
    RUN_TEST(test_randomAgainstBoolArray);
    RUN_TEST(test_firstAndLast);
    RUN_TEST(test_cloneAndCompare);
    RUN_TEST(test_bitwise);
    RUN_TEST(test_invalidArguments);
    return TEST_RESULT();
}
