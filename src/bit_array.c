#include <collections/bitArray.h>
#include <comparators.h>
#include <stdlib.h>
#include <string.h>

/**
 * Bits are stored in 64-bit words: bit 'pos' is bit 'pos % 64' of word 'pos / 64'.
 * Invariant: every bit at a position >= size is 0 (even in the unused words of the buffer).
 * Thanks to it, count, compare and the bitwise operations can work with whole words.
 */
struct __bitarray__ {
    uint64_t* words;
    size_t size;        // Bits in use
    size_t capacity;    // Allocated words
};

#define WORD_BITS           64
#define WORD_INDEX(pos)     ((pos) >> 6)                    // pos / 64
#define BIT_OFFSET(pos)     ((pos) & 63)                    // pos % 64
#define WORDS_FOR(bits)     (((bits) + 63) >> 6)            // ceil(bits / 64)
#define LOW_MASK(n)         ((UINT64_C(1) << (n)) - 1)      // Bits [0, n) set. 'n' must be < 64


/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


static bool aux_bitArray_reallocate(T_BIT_ARRAY* bArray, size_t newCapacity) {
    if (!reallocate((__ptr_t*) &bArray->words, newCapacity * sizeof(uint64_t)))
        return false;

    // New words must be 0 to keep the invariant
    if (newCapacity > bArray->capacity)
        memset(bArray->words + bArray->capacity, 0, (newCapacity - bArray->capacity) * sizeof(uint64_t));

    bArray->capacity = newCapacity;
    return true;
}


// Sets to 0 the bits of the last word that are beyond 'size'.
static void aux_bitArray_clearTail(T_BIT_ARRAY* bArray) {
    size_t offset = BIT_OFFSET(bArray->size);
    if (offset != 0)
        bArray->words[WORD_INDEX(bArray->size)] &= LOW_MASK(offset);
}


// Amount of bits set to 1 (SWAR algorithm: counts in parallel inside the word).
static size_t aux_bitArray_popcount(uint64_t x) {
    x = x - ((x >> 1) & UINT64_C(0x5555555555555555));                                 // Groups of 2 bits
    x = (x & UINT64_C(0x3333333333333333)) + ((x >> 2) & UINT64_C(0x3333333333333333)); // Groups of 4 bits
    x = (x + (x >> 4)) & UINT64_C(0x0F0F0F0F0F0F0F0F);                                 // Groups of 8 bits
    return (size_t) ((x * UINT64_C(0x0101010101010101)) >> 56);                         // Sum of the 8 bytes
}


typedef enum { OP_AND, OP_OR, OP_XOR } bitwiseOp_t;

static T_BIT_ARRAY* aux_bitArray_bitwise(T_BIT_ARRAY* bArray, const T_BIT_ARRAY* other, bool cloneArray, bitwiseOp_t op) {
    if (bArray == NULL || other == NULL || bArray->size != other->size) return NULL;

    bArray = cloneArray ? clone_bitArray(bArray) : bArray;
    if (bArray == NULL) return NULL;

    size_t usedWords = WORDS_FOR(bArray->size);

    // Tails are 0 in both arrays, so the result keeps the invariant
    for (size_t i = 0; i < usedWords; i++) {
        switch (op) {
            case OP_AND: bArray->words[i] &= other->words[i]; break;
            case OP_OR:  bArray->words[i] |= other->words[i]; break;
            case OP_XOR: bArray->words[i] ^= other->words[i]; break;
        }
    }

    return bArray;
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_BIT_ARRAY* new_bitArray(size_t initialCapacity) {
    size_t capacity = WORDS_FOR(initialCapacity);
    if (capacity == 0) capacity = 1;

    T_BIT_ARRAY* bArray = malloc(sizeof(T_BIT_ARRAY));
    if (bArray == NULL) return NULL;

    bArray->words = calloc(capacity, sizeof(uint64_t));
    if (bArray->words == NULL) {
        free(bArray);
        return NULL;
    }

    bArray->size = 0;
    bArray->capacity = capacity;
    return bArray;
}


T_BIT_ARRAY* new_bitArray_filled(size_t size, bool bit) {
    T_BIT_ARRAY* bArray = new_bitArray(size);
    if (bArray == NULL) return NULL;

    bArray->size = size;
    bitArray_setAll(bArray, bit);
    return bArray;
}


T_BIT_ARRAY* clone_bitArray(const T_BIT_ARRAY* bArray) {
    if (bArray == NULL) return NULL;

    T_BIT_ARRAY* cloned = new_bitArray(bArray->capacity * WORD_BITS);
    if (cloned == NULL) return NULL;

    memcpy(cloned->words, bArray->words, WORDS_FOR(bArray->size) * sizeof(uint64_t));
    cloned->size = bArray->size;
    return cloned;
}


void delete_bitArray(T_BIT_ARRAY* bArray) {
    if (bArray == NULL) return;

    free(bArray->words);
    free(bArray);
}


int32_t compare_bitArray(const T_BIT_ARRAY* bArray1, const T_BIT_ARRAY* bArray2) {
    if (bArray1 == NULL || bArray2 == NULL)
        return compare_pointer(bArray1, bArray2);

    if (bArray1->size != bArray2->size)
        return (bArray1->size > bArray2->size) ? 1 : -1;

    size_t usedWords = WORDS_FOR(bArray1->size);

    for (size_t i = 0; i < usedWords; i++) {
        uint64_t diff = bArray1->words[i] ^ bArray2->words[i];   // 1 where they differ
        if (diff == 0) continue;

        uint64_t firstDiff = diff & (~diff + 1);    // Lowest bit set (= first different position)
        return (bArray1->words[i] & firstDiff) ? 1 : -1;
    }

    return 0;
}


void bitArray_clear(T_BIT_ARRAY* bArray) {
    if (bArray == NULL) return;

    memset(bArray->words, 0, WORDS_FOR(bArray->size) * sizeof(uint64_t));
    bArray->size = 0;
}


size_t bitArray_size(const T_BIT_ARRAY* bArray) {
    return (bArray == NULL) ? 0 : bArray->size;
}


bool bitArray_get(const T_BIT_ARRAY* bArray, size_t pos) {
    if (bArray == NULL || pos >= bArray->size) return false;

    return ((bArray->words[WORD_INDEX(pos)] >> BIT_OFFSET(pos)) & 1) != 0;
}


bool bitArray_set(T_BIT_ARRAY* bArray, size_t pos, bool bit) {
    if (bArray == NULL || pos >= bArray->size) return false;

    uint64_t mask = UINT64_C(1) << BIT_OFFSET(pos);

    if (bit)
        bArray->words[WORD_INDEX(pos)] |= mask;
    else
        bArray->words[WORD_INDEX(pos)] &= ~mask;

    return true;
}


bool bitArray_flip(T_BIT_ARRAY* bArray, size_t pos) {
    if (bArray == NULL || pos >= bArray->size) return false;

    bArray->words[WORD_INDEX(pos)] ^= UINT64_C(1) << BIT_OFFSET(pos);
    return true;
}


bool bitArray_setAll(T_BIT_ARRAY* bArray, bool bit) {
    if (bArray == NULL) return false;

    memset(bArray->words, bit ? 0xFF : 0x00, WORDS_FOR(bArray->size) * sizeof(uint64_t));
    aux_bitArray_clearTail(bArray);
    return true;
}


bool bitArray_add(T_BIT_ARRAY* bArray, bool bit, size_t pos) {
    if (bArray == NULL || pos > bArray->size) return false;

    if (bArray->size == bArray->capacity * WORD_BITS) {
        if (!aux_bitArray_reallocate(bArray, bArray->capacity * 2))
            return false;
    }

    size_t wordPos = WORD_INDEX(pos);
    size_t offset = BIT_OFFSET(pos);

    // Words after 'wordPos' move 1 bit up: the highest bit of the previous word enters as the lowest
    for (size_t i = WORD_INDEX(bArray->size); i > wordPos; i--)
        bArray->words[i] = (bArray->words[i] << 1) | (bArray->words[i - 1] >> 63);

    // In 'wordPos' only the bits from 'offset' move up, leaving a hole for the new bit
    uint64_t word = bArray->words[wordPos];
    uint64_t low = word & LOW_MASK(offset);
    uint64_t high = (word & ~LOW_MASK(offset)) << 1;
    bArray->words[wordPos] = low | high | ((uint64_t) bit << offset);

    bArray->size++;
    return true;
}


bool bitArray_addFirst(T_BIT_ARRAY* bArray, bool bit) {
    return bitArray_add(bArray, bit, 0);
}


bool bitArray_addLast(T_BIT_ARRAY* bArray, bool bit) {
    return (bArray == NULL) ? false : bitArray_add(bArray, bit, bArray->size);
}


bool bitArray_remove(T_BIT_ARRAY* bArray, size_t pos) {
    if (bArray == NULL || pos >= bArray->size) return false;

    bool removed = bitArray_get(bArray, pos);
    size_t wordPos = WORD_INDEX(pos);
    size_t offset = BIT_OFFSET(pos);
    size_t lastWord = WORD_INDEX(bArray->size - 1);

    // In 'wordPos' the bits after 'offset' move 1 bit down, covering the removed one
    uint64_t word = bArray->words[wordPos];
    uint64_t low = word & LOW_MASK(offset);
    uint64_t high = (word >> 1) & ~LOW_MASK(offset);
    bArray->words[wordPos] = low | high;

    // Next words move 1 bit down: their lowest bit goes to the highest bit of the previous word
    for (size_t i = wordPos; i < lastWord; i++) {
        bArray->words[i] |= bArray->words[i + 1] << 63;
        bArray->words[i + 1] >>= 1;
    }

    bArray->size--;
    return removed;
}


bool bitArray_removeFirst(T_BIT_ARRAY* bArray) {
    return bitArray_remove(bArray, 0);
}


bool bitArray_removeLast(T_BIT_ARRAY* bArray) {
    return (bArray == NULL || bArray->size == 0) ? false : bitArray_remove(bArray, bArray->size - 1);
}



/*===================================================================================================*/
/*----------------------------------------- EXTRA UTILITIES -----------------------------------------*/
/*===================================================================================================*/


size_t bitArray_count(const T_BIT_ARRAY* bArray, bool bit) {
    if (bArray == NULL) return 0;

    size_t ones = 0;
    size_t usedWords = WORDS_FOR(bArray->size);

    for (size_t i = 0; i < usedWords; i++)
        ones += aux_bitArray_popcount(bArray->words[i]);

    return bit ? ones : bArray->size - ones;
}


T_BIT_ARRAY* bitArray_not(T_BIT_ARRAY* bArray, bool cloneArray) {
    bArray = cloneArray ? clone_bitArray(bArray) : bArray;
    if (bArray == NULL) return NULL;

    size_t usedWords = WORDS_FOR(bArray->size);

    for (size_t i = 0; i < usedWords; i++)
        bArray->words[i] = ~bArray->words[i];

    aux_bitArray_clearTail(bArray);
    return bArray;
}


T_BIT_ARRAY* bitArray_and(T_BIT_ARRAY* bArray, const T_BIT_ARRAY* other, bool cloneArray) {
    return aux_bitArray_bitwise(bArray, other, cloneArray, OP_AND);
}


T_BIT_ARRAY* bitArray_or(T_BIT_ARRAY* bArray, const T_BIT_ARRAY* other, bool cloneArray) {
    return aux_bitArray_bitwise(bArray, other, cloneArray, OP_OR);
}


T_BIT_ARRAY* bitArray_xor(T_BIT_ARRAY* bArray, const T_BIT_ARRAY* other, bool cloneArray) {
    return aux_bitArray_bitwise(bArray, other, cloneArray, OP_XOR);
}
