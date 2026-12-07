#include <collections/bitArray.h>
#include <stdlib.h>
#include "test.h"

#define MAX_BITS 600


static bool sameAs(const T_BIT_ARRAY* bArray, const bool* reference, size_t size) {
    if (BitArray_size(bArray) != size) return false;

    size_t ones = 0;
    for (size_t i = 0; i < size; i++) {
        if (BitArray_get(bArray, i) != reference[i]) return false;
        ones += reference[i];
    }

    return BitArray_count(bArray, true) == ones && BitArray_count(bArray, false) == size - ones;
}


static void test_getSetFlip(void) {
    T_BIT_ARRAY* bArray = BitArray_newFilled(130, false);     // 3 words, the last one partially used
    REQUIRE(bArray != NULL);
    CHECK(BitArray_size(bArray) == 130 && BitArray_count(bArray, true) == 0);

    size_t positions[] = { 0, 1, 63, 64, 65, 127, 128, 129 };
    for (size_t i = 0; i < 8; i++)
        CHECK(BitArray_set(bArray, positions[i], true));

    for (size_t i = 0; i < 8; i++)
        CHECK(BitArray_get(bArray, positions[i]));

    CHECK(!BitArray_get(bArray, 2) && !BitArray_get(bArray, 62) && !BitArray_get(bArray, 66));
    CHECK(BitArray_count(bArray, true) == 8);

    CHECK(BitArray_flip(bArray, 64) && !BitArray_get(bArray, 64));
    CHECK(BitArray_flip(bArray, 64) && BitArray_get(bArray, 64));
    CHECK(BitArray_set(bArray, 63, false) && !BitArray_get(bArray, 63));

    CHECK(BitArray_setAll(bArray, true) && BitArray_count(bArray, true) == 130);   // The tail isn't counted
    CHECK(BitArray_setAll(bArray, false) && BitArray_count(bArray, false) == 130);

    BitArray_delete(bArray);
}


static void test_randomAgainstBoolArray(void) {
    T_BIT_ARRAY* bArray = BitArray_new(0);
    REQUIRE(bArray != NULL);

    bool reference[MAX_BITS];
    size_t size = 0;
    srand(42);

    for (int step = 0; step < 5000; step++) {
        int action = rand() % 4;

        if (size < MAX_BITS && (action <= 1 || size == 0)) {
            size_t pos = (size_t) rand() % (size + 1);
            bool bit = rand() % 2;

            REQUIRE(BitArray_add(bArray, bit, pos));
            for (size_t i = size; i > pos; i--) reference[i] = reference[i - 1];
            reference[pos] = bit;
            size++;
        } else if (action == 2) {
            size_t pos = (size_t) rand() % size;

            REQUIRE(BitArray_remove(bArray, pos) == reference[pos]);
            for (size_t i = pos; i + 1 < size; i++) reference[i] = reference[i + 1];
            size--;
        } else {
            size_t pos = (size_t) rand() % size;
            REQUIRE(BitArray_flip(bArray, pos));
            reference[pos] = !reference[pos];
        }

        if (!CHECK(sameAs(bArray, reference, size))) break;
    }

    BitArray_delete(bArray);
}


static void test_firstAndLast(void) {
    T_BIT_ARRAY* bArray = BitArray_new(0);
    REQUIRE(bArray != NULL);

    CHECK(BitArray_addLast(bArray, true));      // [1]
    CHECK(BitArray_addFirst(bArray, false));    // [0, 1]
    CHECK(BitArray_addLast(bArray, false));     // [0, 1, 0]

    CHECK(BitArray_removeLast(bArray) == false);
    CHECK(BitArray_removeLast(bArray) == true);
    CHECK(BitArray_removeFirst(bArray) == false);
    CHECK(BitArray_size(bArray) == 0);
    CHECK(BitArray_removeLast(bArray) == false && BitArray_size(bArray) == 0);

    BitArray_delete(bArray);
}


static void test_cloneAndCompare(void) {
    T_BIT_ARRAY* a = BitArray_newFilled(100, false);
    REQUIRE(a != NULL);
    BitArray_set(a, 70, true);

    T_BIT_ARRAY* b = BitArray_clone(a);
    REQUIRE(b != NULL);
    CHECK(BitArray_compare(a, b) == 0);

    BitArray_set(b, 10, true);      // The first difference decides
    CHECK(BitArray_compare(a, b) < 0 && BitArray_compare(b, a) > 0);
    CHECK(!BitArray_get(a, 10));    // The original wasn't modified

    BitArray_removeLast(b);
    CHECK(BitArray_compare(a, b) > 0);  // Bigger size goes first

    BitArray_clear(a);
    CHECK(BitArray_size(a) == 0 && BitArray_count(a, true) == 0);
    CHECK(BitArray_addLast(a, false) && !BitArray_get(a, 0));   // Old bits don't reappear

    // Through the type system
    T_BIT_ARRAY* c = type_getCloneFunction(TYPE_BIT_ARRAY)(b);
    REQUIRE(c != NULL);
    CHECK(type_getCompareFunction(TYPE_BIT_ARRAY)(b, c) == 0);
    type_getDeleteFunction(TYPE_BIT_ARRAY)(c);

    BitArray_delete(a);
    BitArray_delete(b);
}


static void test_bitwise(void) {
    T_BIT_ARRAY* a = BitArray_newFilled(70, false);
    T_BIT_ARRAY* b = BitArray_newFilled(70, false);
    REQUIRE(a != NULL && b != NULL);

    for (size_t i = 0; i < 70; i += 2) BitArray_set(a, i, true);   // Even positions
    for (size_t i = 0; i < 70; i += 3) BitArray_set(b, i, true);   // Multiples of 3

    T_BIT_ARRAY* and = BitArray_and(a, b, true);
    T_BIT_ARRAY* or = BitArray_or(a, b, true);
    T_BIT_ARRAY* xor = BitArray_xor(a, b, true);
    T_BIT_ARRAY* not = BitArray_not(a, true);
    REQUIRE(and != NULL && or != NULL && xor != NULL && not != NULL);

    for (size_t i = 0; i < 70; i++) {
        bool even = i % 2 == 0, mult3 = i % 3 == 0;
        CHECK(BitArray_get(and, i) == (even && mult3));
        CHECK(BitArray_get(or, i) == (even || mult3));
        CHECK(BitArray_get(xor, i) == (even != mult3));
        CHECK(BitArray_get(not, i) == !even);
    }

    CHECK(BitArray_count(not, true) == 35);     // The tail stays at 0 after NOT
    CHECK(BitArray_not(not, false) == not && BitArray_compare(not, a) == 0);

    T_BIT_ARRAY* shorter = BitArray_newFilled(69, true);
    CHECK(BitArray_and(a, shorter, true) == NULL);     // Different sizes

    BitArray_delete(a);
    BitArray_delete(b);
    BitArray_delete(and);
    BitArray_delete(or);
    BitArray_delete(xor);
    BitArray_delete(not);
    BitArray_delete(shorter);
}


static void test_invalidArguments(void) {
    CHECK(BitArray_size(NULL) == 0);
    CHECK(!BitArray_get(NULL, 0) && !BitArray_set(NULL, 0, true) && !BitArray_addLast(NULL, true));
    CHECK(BitArray_clone(NULL) == NULL && BitArray_not(NULL, true) == NULL);

    T_BIT_ARRAY* bArray = BitArray_newFilled(5, true);
    REQUIRE(bArray != NULL);
    CHECK(!BitArray_get(bArray, 5) && !BitArray_set(bArray, 5, true) && !BitArray_flip(bArray, 5));
    CHECK(!BitArray_add(bArray, true, 6) && !BitArray_remove(bArray, 5));
    CHECK(BitArray_size(bArray) == 5);

    BitArray_delete(bArray);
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
