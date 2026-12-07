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
T_BIT_ARRAY* new_bitArray(size_t initialCapacity);

// Creates an array with 'size' bits, all of them set to 'bit'.
T_BIT_ARRAY* new_bitArray_filled(size_t size, bool bit);

// clone_bitArray(), delete_bitArray() and compare_bitArray() declared in <collections/types.h>

void bitArray_clear(T_BIT_ARRAY* bArray);

size_t bitArray_size(const T_BIT_ARRAY* bArray);

bool bitArray_get(const T_BIT_ARRAY* bArray, size_t pos);

bool bitArray_set(T_BIT_ARRAY* bArray, size_t pos, bool bit);

bool bitArray_flip(T_BIT_ARRAY* bArray, size_t pos);

bool bitArray_setAll(T_BIT_ARRAY* bArray, bool bit);

bool bitArray_add(T_BIT_ARRAY* bArray, bool bit, size_t pos);

bool bitArray_addFirst(T_BIT_ARRAY* bArray, bool bit);

bool bitArray_addLast(T_BIT_ARRAY* bArray, bool bit);

// Returns the removed bit.
bool bitArray_remove(T_BIT_ARRAY* bArray, size_t pos);

bool bitArray_removeFirst(T_BIT_ARRAY* bArray);

bool bitArray_removeLast(T_BIT_ARRAY* bArray);


/*===================================================================================================*/
/*----------------------------------------- EXTRA UTILITIES -----------------------------------------*/
/*===================================================================================================*/

// Amount of bits equal to 'bit'.
size_t bitArray_count(const T_BIT_ARRAY* bArray, bool bit);

T_BIT_ARRAY* bitArray_not(T_BIT_ARRAY* bArray, bool cloneArray);

// Both arrays must have the same size. The result is stored in 'bArray' (or in its clone).
T_BIT_ARRAY* bitArray_and(T_BIT_ARRAY* bArray, const T_BIT_ARRAY* other, bool cloneArray);

T_BIT_ARRAY* bitArray_or(T_BIT_ARRAY* bArray, const T_BIT_ARRAY* other, bool cloneArray);

T_BIT_ARRAY* bitArray_xor(T_BIT_ARRAY* bArray, const T_BIT_ARRAY* other, bool cloneArray);


#endif // BIT_ARRAY_COLLECTION_H