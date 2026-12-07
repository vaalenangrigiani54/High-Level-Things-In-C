#ifndef BIT_ARRAY_COLLECTION_H
#define BIT_ARRAY_COLLECTION_H

#include <collections/types.h>
#include <moreTypes_advanced.h>

/**
 * Dynamic array of bits: every element uses 1 bit instead of the 8 bits of a `bool`.
 * Functions that return a bit return `false` when the array is NULL or the position is invalid.
 */


/*===================================================================================================*/
/*----------------------------------------- BASIC FUNCTIONS -----------------------------------------*/
/*===================================================================================================*/

// 'initialCapacity' is in bits.
T_BIT_ARRAY* BitArray_new(size_t initialCapacity);

// Creates an array with 'size' bits, all of them set to 'bit'.
T_BIT_ARRAY* BitArray_newFilled(size_t size, bool bit);

// BitArray_clone(), BitArray_delete() and BitArray_compare() declared in <collections/types.h>

void BitArray_clear(T_BIT_ARRAY* self);

size_t BitArray_size(const T_BIT_ARRAY* self);

bool BitArray_get(const T_BIT_ARRAY* self, size_t pos);

bool BitArray_set(T_BIT_ARRAY* self, size_t pos, bool bit);

bool BitArray_flip(T_BIT_ARRAY* self, size_t pos);

bool BitArray_setAll(T_BIT_ARRAY* self, bool bit);

bool BitArray_add(T_BIT_ARRAY* self, bool bit, size_t pos);

bool BitArray_addFirst(T_BIT_ARRAY* self, bool bit);

bool BitArray_addLast(T_BIT_ARRAY* self, bool bit);

// Returns the removed bit.
bool BitArray_remove(T_BIT_ARRAY* self, size_t pos);

bool BitArray_removeFirst(T_BIT_ARRAY* self);

bool BitArray_removeLast(T_BIT_ARRAY* self);


/*===================================================================================================*/
/*----------------------------------------- EXTRA UTILITIES -----------------------------------------*/
/*===================================================================================================*/

// Amount of bits equal to 'bit'.
size_t BitArray_count(const T_BIT_ARRAY* self, bool bit);

T_BIT_ARRAY* BitArray_not(T_BIT_ARRAY* self, bool cloneArray);

// Both arrays must have the same size. The result is stored in 'self' (or in its clone).
T_BIT_ARRAY* BitArray_and(T_BIT_ARRAY* self, const T_BIT_ARRAY* other, bool cloneArray);

T_BIT_ARRAY* BitArray_or(T_BIT_ARRAY* self, const T_BIT_ARRAY* other, bool cloneArray);

T_BIT_ARRAY* BitArray_xor(T_BIT_ARRAY* self, const T_BIT_ARRAY* other, bool cloneArray);


#endif // BIT_ARRAY_COLLECTION_H