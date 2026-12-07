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


static bool aux_bitArray_reallocate(T_BIT_ARRAY* self, size_t newCapacity) {
    if (!reallocate((__ptr_t*) &self->words, newCapacity * sizeof(uint64_t)))
        return false;

    // New words must be 0 to keep the invariant
    if (newCapacity > self->capacity)
        memset(self->words + self->capacity, 0, (newCapacity - self->capacity) * sizeof(uint64_t));

    self->capacity = newCapacity;
    return true;
}


// Sets to 0 the bits of the last word that are beyond 'size'.
static void aux_bitArray_clearTail(T_BIT_ARRAY* self) {
    size_t offset = BIT_OFFSET(self->size);
    if (offset != 0)
        self->words[WORD_INDEX(self->size)] &= LOW_MASK(offset);
}


// Amount of bits set to 1 (SWAR algorithm: counts in parallel inside the word).
static size_t aux_bitArray_popcount(uint64_t x) {
    x = x - ((x >> 1) & UINT64_C(0x5555555555555555));                                 // Groups of 2 bits
    x = (x & UINT64_C(0x3333333333333333)) + ((x >> 2) & UINT64_C(0x3333333333333333)); // Groups of 4 bits
    x = (x + (x >> 4)) & UINT64_C(0x0F0F0F0F0F0F0F0F);                                 // Groups of 8 bits
    return (size_t) ((x * UINT64_C(0x0101010101010101)) >> 56);                         // Sum of the 8 bytes
}


typedef enum { OP_AND, OP_OR, OP_XOR } bitwiseOp_t;

static T_BIT_ARRAY* aux_bitArray_bitwise(T_BIT_ARRAY* self, const T_BIT_ARRAY* other, bool cloneArray, bitwiseOp_t op) {
    if (self == NULL || other == NULL || self->size != other->size) return NULL;

    self = cloneArray ? BitArray_clone(self) : self;
    if (self == NULL) return NULL;

    size_t usedWords = WORDS_FOR(self->size);

    // Tails are 0 in both arrays, so the result keeps the invariant
    for (size_t i = 0; i < usedWords; i++) {
        switch (op) {
            case OP_AND: self->words[i] &= other->words[i]; break;
            case OP_OR:  self->words[i] |= other->words[i]; break;
            case OP_XOR: self->words[i] ^= other->words[i]; break;
        }
    }

    return self;
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_BIT_ARRAY* BitArray_new(size_t initialCapacity) {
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


T_BIT_ARRAY* BitArray_newFilled(size_t size, bool bit) {
    T_BIT_ARRAY* bArray = BitArray_new(size);
    if (bArray == NULL) return NULL;

    bArray->size = size;
    BitArray_setAll(bArray, bit);
    return bArray;
}


T_BIT_ARRAY* BitArray_clone(const T_BIT_ARRAY* self) {
    if (self == NULL) return NULL;

    T_BIT_ARRAY* cloned = BitArray_new(self->capacity * WORD_BITS);
    if (cloned == NULL) return NULL;

    memcpy(cloned->words, self->words, WORDS_FOR(self->size) * sizeof(uint64_t));
    cloned->size = self->size;
    return cloned;
}


void BitArray_delete(T_BIT_ARRAY* self) {
    if (self == NULL) return;

    free(self->words);
    free(self);
}


int32_t BitArray_compare(const T_BIT_ARRAY* self, const T_BIT_ARRAY* other) {
    if (self == NULL || other == NULL)
        return compare_pointer(self, other);

    if (self->size != other->size)
        return (self->size > other->size) ? 1 : -1;

    size_t usedWords = WORDS_FOR(self->size);

    for (size_t i = 0; i < usedWords; i++) {
        uint64_t diff = self->words[i] ^ other->words[i];   // 1 where they differ
        if (diff == 0) continue;

        uint64_t firstDiff = diff & (~diff + 1);    // Lowest bit set (= first different position)
        return (self->words[i] & firstDiff) ? 1 : -1;
    }

    return 0;
}


void BitArray_clear(T_BIT_ARRAY* self) {
    if (self == NULL) return;

    memset(self->words, 0, WORDS_FOR(self->size) * sizeof(uint64_t));
    self->size = 0;
}


size_t BitArray_size(const T_BIT_ARRAY* self) {
    return (self == NULL) ? 0 : self->size;
}


bool BitArray_get(const T_BIT_ARRAY* self, size_t pos) {
    if (self == NULL || pos >= self->size) return false;

    return ((self->words[WORD_INDEX(pos)] >> BIT_OFFSET(pos)) & 1) != 0;
}


bool BitArray_set(T_BIT_ARRAY* self, size_t pos, bool bit) {
    if (self == NULL || pos >= self->size) return false;

    uint64_t mask = UINT64_C(1) << BIT_OFFSET(pos);

    if (bit)
        self->words[WORD_INDEX(pos)] |= mask;
    else
        self->words[WORD_INDEX(pos)] &= ~mask;

    return true;
}


bool BitArray_flip(T_BIT_ARRAY* self, size_t pos) {
    if (self == NULL || pos >= self->size) return false;

    self->words[WORD_INDEX(pos)] ^= UINT64_C(1) << BIT_OFFSET(pos);
    return true;
}


bool BitArray_setAll(T_BIT_ARRAY* self, bool bit) {
    if (self == NULL) return false;

    memset(self->words, bit ? 0xFF : 0x00, WORDS_FOR(self->size) * sizeof(uint64_t));
    aux_bitArray_clearTail(self);
    return true;
}


bool BitArray_add(T_BIT_ARRAY* self, bool bit, size_t pos) {
    if (self == NULL || pos > self->size) return false;

    if (self->size == self->capacity * WORD_BITS) {
        if (!aux_bitArray_reallocate(self, self->capacity * 2))
            return false;
    }

    size_t wordPos = WORD_INDEX(pos);
    size_t offset = BIT_OFFSET(pos);

    // Words after 'wordPos' move 1 bit up: the highest bit of the previous word enters as the lowest
    for (size_t i = WORD_INDEX(self->size); i > wordPos; i--)
        self->words[i] = (self->words[i] << 1) | (self->words[i - 1] >> 63);

    // In 'wordPos' only the bits from 'offset' move up, leaving a hole for the new bit
    uint64_t word = self->words[wordPos];
    uint64_t low = word & LOW_MASK(offset);
    uint64_t high = (word & ~LOW_MASK(offset)) << 1;
    self->words[wordPos] = low | high | ((uint64_t) bit << offset);

    self->size++;
    return true;
}


bool BitArray_addFirst(T_BIT_ARRAY* self, bool bit) {
    return BitArray_add(self, bit, 0);
}


bool BitArray_addLast(T_BIT_ARRAY* self, bool bit) {
    return (self == NULL) ? false : BitArray_add(self, bit, self->size);
}


bool BitArray_remove(T_BIT_ARRAY* self, size_t pos) {
    if (self == NULL || pos >= self->size) return false;

    bool removed = BitArray_get(self, pos);
    size_t wordPos = WORD_INDEX(pos);
    size_t offset = BIT_OFFSET(pos);
    size_t lastWord = WORD_INDEX(self->size - 1);

    // In 'wordPos' the bits after 'offset' move 1 bit down, covering the removed one
    uint64_t word = self->words[wordPos];
    uint64_t low = word & LOW_MASK(offset);
    uint64_t high = (word >> 1) & ~LOW_MASK(offset);
    self->words[wordPos] = low | high;

    // Next words move 1 bit down: their lowest bit goes to the highest bit of the previous word
    for (size_t i = wordPos; i < lastWord; i++) {
        self->words[i] |= self->words[i + 1] << 63;
        self->words[i + 1] >>= 1;
    }

    self->size--;
    return removed;
}


bool BitArray_removeFirst(T_BIT_ARRAY* self) {
    return BitArray_remove(self, 0);
}


bool BitArray_removeLast(T_BIT_ARRAY* self) {
    return (self == NULL || self->size == 0) ? false : BitArray_remove(self, self->size - 1);
}



/*===================================================================================================*/
/*----------------------------------------- EXTRA UTILITIES -----------------------------------------*/
/*===================================================================================================*/


size_t BitArray_count(const T_BIT_ARRAY* self, bool bit) {
    if (self == NULL) return 0;

    size_t ones = 0;
    size_t usedWords = WORDS_FOR(self->size);

    for (size_t i = 0; i < usedWords; i++)
        ones += aux_bitArray_popcount(self->words[i]);

    return bit ? ones : self->size - ones;
}


T_BIT_ARRAY* BitArray_not(T_BIT_ARRAY* self, bool cloneArray) {
    self = cloneArray ? BitArray_clone(self) : self;
    if (self == NULL) return NULL;

    size_t usedWords = WORDS_FOR(self->size);

    for (size_t i = 0; i < usedWords; i++)
        self->words[i] = ~self->words[i];

    aux_bitArray_clearTail(self);
    return self;
}


T_BIT_ARRAY* BitArray_and(T_BIT_ARRAY* self, const T_BIT_ARRAY* other, bool cloneArray) {
    return aux_bitArray_bitwise(self, other, cloneArray, OP_AND);
}


T_BIT_ARRAY* BitArray_or(T_BIT_ARRAY* self, const T_BIT_ARRAY* other, bool cloneArray) {
    return aux_bitArray_bitwise(self, other, cloneArray, OP_OR);
}


T_BIT_ARRAY* BitArray_xor(T_BIT_ARRAY* self, const T_BIT_ARRAY* other, bool cloneArray) {
    return aux_bitArray_bitwise(self, other, cloneArray, OP_XOR);
}
